
#ifndef INCLUDE_SOCKETS_SOCKET_HPP_
#define INCLUDE_SOCKETS_SOCKET_HPP_

#include <concepts>
#include <expected>
#include <string>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets {

using flags_t = u32;
using sockaddrs::fd_t;

enum class SocketErrors : u8 {

};

template <typename SocketT, typename SockAddrT, typename SocketDataT>
concept Socket =
    sockaddrs::SocketData<SocketDataT, SockAddrT> and
    requires(SocketT sock, std::string&& host, u16 port, u32 backlog_size,
             const SocketDataT& remote, flags_t flags, std::string&& buffer) {
        { sock.getFd() } -> std::same_as<fd_t>;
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
            sock.connectSock(remote)
        } -> std::same_as<std::expected<void, SocketErrors>>;
        {
            sock.recvBuffer(remote, flags)
        } -> std::same_as<std::expected<std::string, SocketErrors>>;
        {
            sock.sendBuffer(remote, buffer, flags)
        } -> std::same_as<std::expected<u64, SocketErrors>>;
    };

}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_SOCKET_HPP_
