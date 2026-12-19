
#ifndef INCLUDE_TCP_CLIENT_HPP_
#define INCLUDE_TCP_CLIENT_HPP_

#include <netinet/in.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>
#include <expected>
#include <format>
#include <print>
#include <string>
#include <string_view>
#include <utility>

#include "it-top-chat/network/sockets/base_socket.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"
#include "it-top-chat/network/sockets/tcp/socket.hpp"
#include "it-top-chat/protocol/active_users.hpp"
#include "it-top-chat/protocol/packet.hpp"

namespace ittopchat::tcp {

using sockets::sockaddrs::SockAddr;
using sockets::sockaddrs::SocketData;
using sockets::tcp::TcpSocket;

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          TcpSocket<SockAddrT, SockDataT> SockT, u8 PrAddrSize>
class TcpClient {
   private:
    using ActiveUsers = active_users::ActiveUsers<PrAddrSize>;
    using active_users_t = ActiveUsers::active_users_t;
    SockT _sock;
    ActiveUsers& _active_users;

   public:
    [[nodiscard]] static auto create(ActiveUsers& active_users) noexcept
        -> std::expected<TcpClient, SocketErrors> {
        std::expected<SockT, SocketErrors> opt_sock = SockT::create();
        if (not opt_sock.has_value()) {
            return std::unexpected{SocketErrors::CanNotInit};
        }
        SockT sock = std::move(opt_sock.value());

        return TcpClient{std::move(sock), active_users};
    }

    auto connect(const std::string& remote_id, u16 port) const noexcept
        -> std::expected<void, SocketErrors> {
        SockAddrT sock_addr;
        sock_addr.getPort() = htons(port);
        sock_addr.getFamily() = _sock.getAddrFamily();

        auto users_guard = _active_users.data.lock();
        auto& users = users_guard.get();

        if (not users.contains(remote_id)) {
            std::println("Can not find user with the provided ID");
            return std::unexpected{SocketErrors::CanNotSend};
        }

        active_users::ActiveUser<PrAddrSize>& user = users.at(remote_id);
        std::memcpy(&sock_addr.getAddr(), user.praddr.data(), PrAddrSize);

        auto connect_result = _sock.connectSock(sock_addr);
        if (not connect_result.has_value()) {
            return std::unexpected{connect_result.error()};
        }

        return {};
    }

    auto send(protocol::Payload& payload) const noexcept
        -> std::expected<void, SocketErrors> {
        using Types = protocol::Packet::Types;

        protocol::Header header{.command_type = std::string{Types::msg}};
        protocol::Packet packet{header, payload};
        if (not packet.validate()) {
            std::println(
                "Can not send message to client. You've provided invalid "
                "data.");
            return std::unexpected{SocketErrors::CanNotSend};
        }

        auto send_result =
            _sock.sendBuffer(_sock.getFd(), packet.toString(), 0);
        if (not send_result.has_value()) {
            return std::unexpected{send_result.error()};
        }
        auto receive_result = _sock.recvBuffer(_sock.getFd(), 1024, 0);
        if (not receive_result.has_value()) {
            return std::unexpected{receive_result.error()};
        }
        std::println("{}", receive_result.value());
        return {};
    }

   private:
    explicit TcpClient(SockT&& sock, ActiveUsers& active_users)
        : _sock(std::move(sock)), _active_users(active_users) {};
};

}  // namespace ittopchat::tcp

#endif  // INCLUDE_TCP_CLIENT_HPP_
