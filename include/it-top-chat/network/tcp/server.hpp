
#ifndef INCLUDE_TCP_SERVER_HPP_
#define INCLUDE_TCP_SERVER_HPP_

#include <netinet/in.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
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
#include "it-top-chat/protocol/packet.hpp"

namespace ittopchat::tcp {

using sockets::sockaddrs::SockAddr;
using sockets::sockaddrs::SocketData;
using sockets::tcp::TcpSocket;

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          TcpSocket<SockAddrT, SockDataT> SockT>
class TcpServer {
   private:
    SockT _sock;

   public:
    [[nodiscard]] static auto create(std::string_view host, u16 port) noexcept
        -> std::expected<TcpServer, SocketErrors>;

    template <u8 PrAddrSize>
    auto run(const std::atomic<bool>& running, std::string&& user_id,
             std::string&& user_nickname) const noexcept -> void {
        using protocol::Header;
        using protocol::Packet;
        using protocol::Payload;
        using protocol::Sender;

        Sender sender{
            .id = std::move(user_id),
            .nickname = std::move(user_nickname),
        };
        Header header{
            .command_type = std::string{Packet::Types::ack},
        };
        Payload payload{std::move(sender), ""};
        Packet ack_validated_packet{std::move(header), std::move(payload)};
        if (not ack_validated_packet.validate()) {
            std::println("You've provided invalid id or nickname.");
            return;
        }

        while (running.load()) {
            std::expected<SockDataT, SocketErrors> accept_result =
                _sock.acceptSock();
            if (not accept_result.has_value()) {
                if (accept_result.error() == SocketErrors::WouldBlock) {
                    continue;
                }
                std::println("{}", accept_result.error());
                continue;
            }

            SockDataT accepted = std::move(accept_result.value());
            sockets::fd_t client_fd = accepted.getFd();
            constexpr u16 default_buffer_size = 8192;

            while (running.load()) {
                std::expected<std::string, SocketErrors> recieved =
                    _sock.recvBuffer(client_fd, default_buffer_size, 0);
                if (not recieved.has_value()) {
                    if (recieved.error() == SocketErrors::WouldBlock) {
                        continue;
                    }
                    // std::println("{}", recieved.error());
                    break;
                }
                if (recieved->empty()) {
                    break;
                }

                auto packet_opt = Packet::parse(recieved.value());
                if (not packet_opt.has_value()) {
                    std::println("Can not parse recieved packet");
                    break;
                }
                Packet packet = std::move(packet_opt.value());
                const std::string& command_type =
                    packet.getHeaderView().command_type;

                if (command_type == Packet::Types::msg) {
                    std::println(
                        "ID: <{}>, NICK: <{}> says:\n{}",
                        packet.getPayloadView().getSenderView().id,
                        packet.getPayloadView().getSenderView().nickname,
                        packet.getPayloadView().getMessageView());
                    _sock.sendBuffer(client_fd, ack_validated_packet.toString(),
                                     0);
                } else if (command_type == Packet::Types::ack) {
                    const protocol::Sender& sender_view =
                        packet.getPayloadView().getSenderView();
                    std::println("<ACK> from remote. ID: {}, NICK: {}",
                                 sender_view.id, sender_view.nickname);
                }
            }

            close(client_fd);
        }
    }

   private:
    explicit TcpServer(SockT&& sock);
};

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          TcpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto TcpServer<SockAddrT, SockDataT, SockT>::create(
    std::string_view host, u16 port) noexcept
    -> std::expected<TcpServer, SocketErrors> {
    std::expected<SockT, SocketErrors> opt_sock = SockT::create();
    if (not opt_sock.has_value()) {
        return std::unexpected{SocketErrors::CanNotInit};
    }
    SockT sock = std::move(opt_sock.value());

    auto bind_result = sock.bindSock(host, port);
    if (not bind_result.has_value()) {
        return std::unexpected{bind_result.error()};
    }

    constexpr i32 default_listen_size = 512;
    auto listen_result = sock.listenSock(default_listen_size);
    if (not listen_result.has_value()) {
        return std::unexpected{listen_result.error()};
    }

    return {TcpServer{std::move(sock)}};
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          TcpSocket<SockAddrT, SockDataT> SockT>
inline TcpServer<SockAddrT, SockDataT, SockT>::TcpServer(SockT&& sock)
    : _sock(std::move(sock)) {}

}  // namespace ittopchat::tcp

#endif  // INCLUDE_TCP_SERVER_HPP_
