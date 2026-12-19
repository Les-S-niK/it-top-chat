
#ifndef INCLUDE_UDP_LISTENER_HPP_
#define INCLUDE_UDP_LISTENER_HPP_

#include <netinet/in.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <expected>
#include <print>
#include <string>
#include <string_view>
#include <utility>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"
#include "it-top-chat/network/sockets/udp/socket.hpp"
#include "it-top-chat/protocol/active_users.hpp"
#include "it-top-chat/protocol/packet.hpp"

namespace ittopchat::udp {

using sockets::sockaddrs::SockAddr;
using sockets::sockaddrs::SocketData;
using sockets::udp::UdpSocket;

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
class UdpListener {
   private:
    SockT _sock;

   public:
    [[nodiscard]] static auto create(std::string_view host, u16 port) noexcept
        -> std::expected<UdpListener, SocketErrors>;

    template <u8 PrAddrSize>
    auto run(const std::atomic<bool>& running, const std::string& local_user_id,
             active_users::ActiveUsers<PrAddrSize>& active_users) const noexcept
        -> void;

   private:
    explicit UdpListener(SockT&& sock);

    [[nodiscard]] auto recvUdpPacket() const noexcept
        -> std::expected<std::pair<std::string, SockAddrT>, SocketErrors>;

    template <u8 PrAddrSize>
    auto updateUsersTable(active_users::ActiveUsers<PrAddrSize>& active_users,
                          const SockAddrT& client_addr,
                          const protocol::Packet& packet) noexcept -> void;
};

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto UdpListener<SockAddrT, SockDataT, SockT>::create(
    std::string_view host, u16 port) noexcept
    -> std::expected<UdpListener, SocketErrors> {
    std::expected<SockT, SocketErrors> opt_sock = SockT::create();
    if (not opt_sock.has_value()) {
        return std::unexpected{SocketErrors::CanNotInit};
    }
    SockT sock = std::move(opt_sock.value());

    auto bind_result = sock.bindSock(host, port);
    if (not bind_result.has_value()) {
        return std::unexpected{bind_result.error()};
    }

    return {UdpListener{std::move(sock)}};
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
template <u8 PrAddrSize>
inline auto UdpListener<SockAddrT, SockDataT, SockT>::run(
    const std::atomic<bool>& running, const std::string& local_user_id,
    active_users::ActiveUsers<PrAddrSize>& active_users) const noexcept
    -> void {
    while (true) {
        auto recieved = recvUdpPacket();
        if (not recieved.has_value()) {
            if (recieved.error() == SocketErrors::WouldBlock) {
                continue;
            }
            std::println("{}", recieved.error());
            continue;
        }
        std::string packet_str = std::move(recieved->first);
        SockAddrT client_addr = recieved->second;

        auto packet = protocol::Packet::parse(packet_str);
        if (not packet.has_value()) {
            std::println("{}", SocketErrors::InvalidRecievedData);
            continue;
        }

        const std::string& user_id =
            packet->getPayloadView().getSenderView().id;
        if (user_id == local_user_id) {
            continue;
        }

        updateUsersTable(active_users, client_addr, packet.value());
    }
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
inline UdpListener<SockAddrT, SockDataT, SockT>::UdpListener(SockT&& sock)
    : _sock{std::move(sock)} {}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto
UdpListener<SockAddrT, SockDataT, SockT>::recvUdpPacket() const noexcept
    -> std::expected<std::pair<std::string, SockAddrT>, SocketErrors> {
    constexpr u16 max_packet_size = 512;
    using recived_t =
        std::expected<std::pair<std::string, SockAddrT>, SocketErrors>;

    recived_t recieved_expected = _sock.recvFrom(max_packet_size, 0);
    if (not recieved_expected.has_value()) {
        return recieved_expected.error();
    }
    return recieved_expected.value();
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
template <u8 PrAddrSize>
inline auto UdpListener<SockAddrT, SockDataT, SockT>::updateUsersTable(
    active_users::ActiveUsers<PrAddrSize>& active_users,
    const SockAddrT& client_addr, const protocol::Packet& packet) noexcept
    -> void {
    using active_users_t =
        active_users::ActiveUsers<PrAddrSize>::active_users_t;

    const std::string& user_id = packet.getPayloadView().getSenderView().id;
    const std::string& user_nickname =
        packet.getPayloadView().getSenderView().nickname;
    const std::string& command_type = packet.getHeaderView().command_type;

    std::array<u8, PrAddrSize> praddr{};
    std::memcpy(praddr.data(), &client_addr.getAddr(), PrAddrSize);

    auto users_guard = active_users.data.lock();
    active_users_t users = users_guard.get();

    using Types = protocol::Packet::Types;
    if (command_type == Types::hello) {
        if (users.contains(user_id)) {
            active_users::ActiveUser<PrAddrSize>& user = users.at(user_id);
            user.last_seen = std::chrono::steady_clock::now();
            user.praddr = praddr;
            user.nickname = user_nickname;
        } else {
            active_users::ActiveUser<PrAddrSize> user{
                .nickname = user_nickname,
                .praddr = praddr,
            };
            users[user_id] = user;
        }
    } else if (command_type == Types::bye) {
        if (users.contains(user_id)) {
            users.erase(user_id);
        }
    }
}

}  // namespace ittopchat::udp

#endif  // INCLUDE_UDP_LISTENER_HPP_
