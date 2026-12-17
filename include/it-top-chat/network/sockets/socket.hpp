
#ifndef INCLUDE_SOCKETS_SOCKET_HPP_
#define INCLUDE_SOCKETS_SOCKET_HPP_

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <concepts>
#include <expected>
#include <string>
#include <string_view>
#include <utility>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"
#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets {

using flags_t = i32;
using sockaddrs::fd_t;

template <typename SocketT, typename SockAddrT, typename SocketDataT>
concept TcpSocket =
    sockaddrs::SocketData<SocketDataT, SockAddrT> and
    requires(SocketT sock, fd_t remote, std::string&& host, u16 port,
             u32 backlog_size, const SockAddrT& sock_addr, u64 size,
             flags_t flags, std::string&& buffer) {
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
            sock.connectSock(sock_addr)
        } -> std::same_as<std::expected<void, SocketErrors>>;
        {
            sock.recvBuffer(size, remote, flags)
        } -> std::same_as<std::expected<std::string, SocketErrors>>;
        {
            sock.sendBuffer(remote, buffer, flags)
        } -> std::same_as<std::expected<u64, SocketErrors>>;
    };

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

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
class BaseSocket {
   private:
    fd_t _fd;
    u8 _address_family;

   public:
    explicit BaseSocket(u8 address_family, fd_t sock_fd)
        : _fd{sock_fd}, _address_family{address_family} {}

    [[nodiscard]] auto getFd() const noexcept -> fd_t { return _fd; }
    [[nodiscard]] auto bindSock(std::string_view host, u16 port) const noexcept
        -> std::expected<void, SocketErrors>;
};

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::bindSock(
    std::string_view host, u16 port) const noexcept
    -> std::expected<void, SocketErrors> {
    auto socket_addr =
        sockaddrs::createSockAddr<SockAddrT>(_address_family, host, port);
    if (not socket_addr.has_value()) {
        return std::unexpected{SocketErrors::CanNotParseHostAddr};
    }

    int bind_result =
        bind(_fd, reinterpret_cast<struct sockaddr*>(&socket_addr),
             sizeof(sockaddr));

    if (bind_result == -1) {
        return std::unexpected{SocketErrors::CanNotBind};
    }
    return {};
}

}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_SOCKET_HPP_
