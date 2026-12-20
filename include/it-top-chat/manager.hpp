#ifndef INCLUDE_IT_TOP_CHAT_MANAGER_HPP_
#define INCLUDE_IT_TOP_CHAT_MANAGER_HPP_

#include <atomic>
#include <expected>
#include <memory>
#include <print>
#include <string>
#include <thread>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/tcp/socket4.hpp"
#include "it-top-chat/network/sockets/udp/socket4.hpp"
#include "it-top-chat/network/tcp/server.hpp"
#include "it-top-chat/network/udp/broadcaster.hpp"
#include "it-top-chat/network/udp/listener.hpp"
#include "it-top-chat/protocol/active_users.hpp"
#include "it-top-chat/protocol/packet.hpp"

namespace ittopchat {

class ChatManager4 {
   public:
    using ServerT = tcp::TcpServer<sockets::sockaddrs::SockAddr4,
                                   sockets::sockaddrs::SocketData4,
                                   sockets::tcp::TcpSocket4>;
    using ListenerT = udp::UdpListener<sockets::sockaddrs::SockAddr4,
                                       sockets::sockaddrs::SocketData4,
                                       sockets::udp::UdpSocket4>;
    using BroadcasterT = udp::UdpBroadcaster<sockets::sockaddrs::SockAddr4,
                                             sockets::sockaddrs::SocketData4,
                                             sockets::udp::UdpSocket4>;

    static constexpr u16 default_port = 49500;
    static constexpr u8 pr_addr_size = 4;

    struct Config {
        std::string host;
        std::string broadcast_addr;
        std::string user_id;
        std::string nickname;
        u16 port = default_port;
    };

   private:
    Config _config;
    std::atomic<bool> _running{false};
    active_users::ActiveUsers<pr_addr_size> _users;

    std::unique_ptr<ServerT> _server;
    std::unique_ptr<ListenerT> _listener;
    std::unique_ptr<BroadcasterT> _broadcaster;

    std::jthread _server_thread;
    std::jthread _listener_thread;
    std::jthread _broadcaster_thread;

   public:
    static auto create(Config cfg) noexcept
        -> std::expected<std::unique_ptr<ChatManager4>, SocketErrors> {
        auto server_opt = ServerT::create(cfg.host, cfg.port);
        if (not server_opt.has_value()) {
            return std::unexpected{server_opt.error()};
        }
        auto listener_opt = ListenerT::create("0.0.0.0", cfg.port);
        if (not listener_opt.has_value()) {
            return std::unexpected{listener_opt.error()};
        }
        auto broadcaster_opt = BroadcasterT::create();
        if (not broadcaster_opt.has_value()) {
            return std::unexpected{broadcaster_opt.error()};
        }

        auto chat_manager =
            std::unique_ptr<ChatManager4>{new ChatManager4{std::move(cfg)}};

        chat_manager->_server =
            std::make_unique<ServerT>(std::move(server_opt.value()));
        chat_manager->_listener =
            std::make_unique<ListenerT>(std::move(listener_opt.value()));
        chat_manager->_broadcaster =
            std::make_unique<BroadcasterT>(std::move(broadcaster_opt.value()));
        return chat_manager;
    }

    auto start() -> void {
        if (_running.exchange(true)) {
            return;
        }

        _broadcaster_thread = std::jthread([this]() -> void {
            protocol::Sender sender{
                .id = _config.user_id,
                .nickname = _config.nickname,
            };
            protocol::Header header{
                .command_type = std::string{protocol::Packet::Types::hello},
            };
            protocol::Payload payload{std::move(sender), ""};
            protocol::Packet hello_packet{std::move(header),
                                          std::move(payload)};

            auto res = _broadcaster->run(_running, 3, hello_packet,
                                         _config.port, _config.broadcast_addr);
            if (not res.has_value()) {
                std::println("Broadcaster stopped: {}", res.error());
            }
        });

        _listener_thread = std::jthread([this]() -> void {
            _listener->run<pr_addr_size>(_running, _config.user_id, _users);
        });

        _server_thread = std::jthread([this]() -> void {
            _server->run<pr_addr_size>(_running, std::string{_config.user_id},
                                       std::string{_config.nickname});
        });
    }

    [[nodiscard]] auto getUsers() noexcept
        -> active_users::ActiveUsers<pr_addr_size>& {
        return _users;
    }
    [[nodiscard]] auto getPort() const noexcept -> u16 { return _config.port; }

    auto stop() noexcept -> void { _running.store(false); }
    ~ChatManager4() { stop(); }

   private:
    explicit ChatManager4(Config cfg) : _config{std::move(cfg)} {}
};

}  // namespace ittopchat

#endif  // INCLUDE_IT-TOP-CHAT_MANAGER_HPP_
