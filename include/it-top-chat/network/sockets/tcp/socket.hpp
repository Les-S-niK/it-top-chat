

#ifndef INCLUDE_TCP_SOCKET_HPP_
#define INCLUDE_TCP_SOCKET_HPP_

#include <string_view>

#include "it-top-chat/network/sockets/base_socket.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"

namespace ittopchat::sockets::tcp {

template <typename SocketT, typename SockAddrT, typename SocketDataT>
concept TcpSocket =
    sockaddrs::SocketData<SocketDataT, SockAddrT> and
    requires(SocketT sock, fd_t remote, std::string_view host, u16 port,
             u32 backlog_size, const SockAddrT& sock_addr, u64 size,
             flags_t flags, std::string_view buffer) {
        { sock.getFd() } -> std::same_as<fd_t>;
        { sock.getAddrFamily() } -> std::same_as<u8>;
        {
            sock.bindSock(host, port)
        } -> std::same_as<std::expected<void, SocketErrors>>;
        {
            sock.listenSock(backlog_size)
        } -> std::same_as<std::expected<void, SocketErrors>>;
        {
            sock.acceptSock()
        } -> std::same_as<std::expected<SocketDataT, SocketErrors>>;
        {
            sock.connectSock(sock_addr)
        } -> std::same_as<std::expected<void, SocketErrors>>;
        {
            sock.recvBuffer(remote, size, flags)
        } -> std::same_as<std::expected<std::string, SocketErrors>>;
        {
            sock.sendBuffer(remote, buffer, flags)
        } -> std::same_as<std::expected<u64, SocketErrors>>;
    };

}  // namespace ittopchat::sockets::tcp
#endif  // INCLUDE_TCP_SOCKET_HPP_
