#ifndef INCLUDE_UDP_SOCKET_HPP_
#define INCLUDE_UDP_SOCKET_HPP_

#include "it-top-chat/network/sockets/base_socket.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"

namespace ittopchat::sockets::udp {

template <typename SocketT, typename SockAddrT, typename SocketDataT>
concept UdpSocket =
    sockaddrs::SocketData<SocketDataT, SockAddrT> and
    requires(SocketT sock, fd_t remote, std::string&& host, u16 port,
             u32 backlog_size, const SockAddrT& sock_addr, u64 size,
             flags_t flags, std::string_view buffer) {
        { sock.getFd() } -> std::same_as<fd_t>;
        {
            sock.bindSock(host, port)
        } -> std::same_as<std::expected<void, SocketErrors>>;
        {
            sock.recvFrom(size, flags)
        } -> std::same_as<
            std::expected<std::pair<std::string, SockAddrT>, SocketErrors>>;
        {
            sock.sendTo(sock_addr, buffer, flags)
        } -> std::same_as<std::expected<u64, SocketErrors>>;
    };
}  // namespace ittopchat::sockets::udp
#endif  // INCLUDE_UDP_SOCKET_HPP_
