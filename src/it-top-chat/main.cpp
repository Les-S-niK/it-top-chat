#include <atomic>
#include <chrono>
#include <cstdlib>
#include <expected>
#include <iostream>
#include <print>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include "it-top-chat/manager.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/tcp/socket4.hpp"
#include "it-top-chat/network/tcp/client.hpp"
#include "it-top-chat/protocol/packet.hpp"

using ittopchat::ChatManager4;
using ittopchat::protocol::Header;
using ittopchat::protocol::Packet;
using ittopchat::protocol::Payload;
using ittopchat::protocol::Sender;
using ittopchat::sockets::sockaddrs::SockAddr4;
using ittopchat::sockets::sockaddrs::SocketData4;
using ittopchat::sockets::tcp::TcpSocket4;
using ittopchat::tcp::TcpClient;

namespace {

constexpr u8 pr_addr_size = 4;
constexpr auto delete_threshold = std::chrono::seconds{10};

auto isValidNickname(std::string_view nick) noexcept -> bool {
    return not nick.empty() and not nick.contains('|');
}

auto isValidMessage(std::string_view msg) noexcept -> bool {
    return not msg.contains('\n');
}

auto sendByeOnce(const ChatManager4::Config& cfg) noexcept -> void {
    using BroadcasterT = ChatManager4::BroadcasterT;

    auto bc_opt = BroadcasterT::create();
    if (not bc_opt.has_value()) {
        std::println("Failed to create broadcaster for BYE: {}",
                     bc_opt.error());
        return;
    }

    Sender sender{.id = cfg.user_id, .nickname = cfg.nickname};
    Header header{.command_type = std::string{Packet::Types::bye}};
    Payload payload{std::move(sender), ""};
    Packet bye_packet{std::move(header), std::move(payload)};

    auto res =
        bc_opt.value().sendOnce(bye_packet, cfg.port, cfg.broadcast_addr);
    if (not res.has_value()) {
        std::println("Failed to send BYE: {}", res.error());
    }
}

auto deleteInactiveUsers(ChatManager4& manager,
                         const std::atomic<bool>& running) noexcept -> void {
    while (running.load()) {
        constexpr u16 sleep_duration = 500;
        std::this_thread::sleep_for(std::chrono::milliseconds{sleep_duration});
        if (not running.load()) {
            return;
        }
        auto guard = manager.getUsers().data.lock();
        auto& users = guard.get();
        auto now = std::chrono::steady_clock::now();
        for (auto it = users.begin(); it != users.end();) {
            if (now - it->second.last_seen > delete_threshold) {
                it = users.erase(it);
            } else {
                ++it;
            }
        }
    }
}

}  // namespace

auto main(int argc, char** argv) -> int {
    ChatManager4::Config cfg{
        .host = "0.0.0.0",
        .broadcast_addr = "255.255.255.255",
        .user_id = "1205",
        .nickname = "Nikita",
        .port = ChatManager4::default_port,
    };

    if (argc > 1) {
        cfg.user_id = argv[1];
    }
    if (argc > 2) {
        cfg.nickname = argv[2];
    }
    if (argc > 3) {
        cfg.host = argv[3];
    }
    if (argc > 4) {
        cfg.broadcast_addr = argv[4];
    }
    if (argc > 5) {
        try {
            cfg.port = static_cast<u16>(std::stoi(argv[5]));
        } catch (...) {
            std::println("Invalid port: {}", argv[5]);
            return EXIT_FAILURE;
        }
    }

    if (not isValidNickname(cfg.nickname)) {
        std::println("Invalid nickname: empty or contains '|'");
        return EXIT_FAILURE;
    }

    auto manager_opt = ChatManager4::create(cfg);
    if (not manager_opt.has_value()) {
        std::println("Failed to create manager: {}", manager_opt.error());
        return EXIT_FAILURE;
    }
    auto& manager = *manager_opt.value();
    manager.start();

    std::println(
        "Chat started. Args: <user_id> <nickname> <host> <broadcast_addr> "
        "<port>");
    std::println("Commands: /list, /msg <ID> <text>, /exit");

    std::atomic<bool> inactive_users_deleter_running{true};
    std::jthread inactive_users_deleter(
        [&manager, &inactive_users_deleter_running]() -> void {
            deleteInactiveUsers(manager, inactive_users_deleter_running);
        });

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "/exit") {
            break;
        }
        if (line == "/list") {
            auto guard = manager.getUsers().data.lock();
            const auto& users = guard.get();
            if (users.empty()) {
                std::println("No active users");
            } else {
                std::println("Active users ({}):", users.size());
                for (const auto& [id, user] : users) {
                    std::println("  {} ({})", id, user.nickname);
                }
            }
        } else if (line.starts_with("/msg ")) {
            auto space_idx = line.find(' ', 5);
            if (space_idx == std::string::npos) {
                std::println("Usage: /msg <ID> <text>");
                continue;
            }
            std::string remote_id = line.substr(5, space_idx - 5);
            std::string message = line.substr(space_idx + 1);
            if (remote_id.empty()) {
                std::println("Usage: /msg <ID> <text>");
                continue;
            }
            if (not isValidMessage(message)) {
                std::println("Invalid message: '\\n' is forbidden");
                continue;
            }

            auto client_opt =
                TcpClient<SockAddr4, SocketData4, TcpSocket4,
                          pr_addr_size>::create(manager.getUsers());
            if (not client_opt.has_value()) {
                std::println("Failed to create client: {}", client_opt.error());
                continue;
            }
            auto& client = client_opt.value();

            auto conn = client.connect(remote_id, manager.getPort());
            if (not conn.has_value()) {
                std::println("Connect failed: {}", conn.error());
                continue;
            }

            Sender sender{.id = cfg.user_id, .nickname = cfg.nickname};
            Payload payload{std::move(sender), message};
            auto sent = client.send(payload);
            if (not sent.has_value()) {
                std::println("Send failed: {}", sent.error());
            }
        } else if (not line.empty()) {
            std::println("Unknown command: {}", line);
        }
    }

    std::println("Shutting down...");
    inactive_users_deleter_running.store(false);
    sendByeOnce(cfg);
    manager.stop();
    return EXIT_SUCCESS;
}
