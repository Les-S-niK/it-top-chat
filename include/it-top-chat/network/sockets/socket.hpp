
#ifndef INCLUDE_SOCKETS_SOCKET_HPP_
#define INCLUDE_SOCKETS_SOCKET_HPP_

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <concepts>
#include <expected>
#include <string>
#include <string_view>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"
#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets {

using flags_t = i32;
using sockaddrs::fd_t;

template <typename SocketT, typename SockAddrT, typename SocketDataT>
concept Socket =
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
    [[nodiscard]] auto listenSock(i32 backlog_size) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto acceptSock() const noexcept
        -> std::expected<SockDataT, SocketErrors>;
    [[nodiscard]] auto connectSock(const SockAddrT& sock_addr) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto recvBuffer(fd_t remote, u64 size,
                                  flags_t flags = 0) const noexcept
        -> std::expected<std::string, SocketErrors>;
    [[nodiscard]] auto sendBuffer(fd_t remote, const std::string& buffer,
                                  flags_t flags = 0) const noexcept
        -> std::expected<u64, SocketErrors>;
};

static_assert(Socket<BaseSocket<sockaddr_in, sockaddrs::SocketData4>,
                     sockaddr_in, sockaddrs::SocketData4>);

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

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::listenSock(
    i32 backlog_size) const noexcept -> std::expected<void, SocketErrors> {
    int listen_result = listen(_fd, backlog_size);

    if (listen_result == -1) {
        return std::unexpected{SocketErrors::CanNotListen};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::acceptSock()
    const noexcept -> std::expected<SockDataT, SocketErrors> {
    SockAddrT socket_addr{};
    u32 sock_addr_size = sizeof(SockAddrT);
    fd_t remote_fd =
        accept(_fd, reinterpret_cast<sockaddr*>(&socket_addr), &sock_addr_size);

    if (remote_fd == -1) {
        return std::unexpected{SocketErrors::CanNotAccept};
    }
    return {SockDataT{remote_fd, socket_addr}};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::connectSock(
    const SockAddrT& sock_addr) const noexcept
    -> std::expected<void, SocketErrors> {
    int connect_result = connect(
        _fd, reinterpret_cast<const sockaddr*>(&sock_addr), sizeof(SockAddrT));
    if (connect_result == -1) {
        return std::unexpected{SocketErrors::CanNotConnect};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::recvBuffer(
    fd_t remote, u64 size, flags_t flags) const noexcept
    -> std::expected<std::string, SocketErrors> {
    std::string buffer{};
    buffer.resize(size);

    i64 recieved = recv(remote, buffer.data(), buffer.size(), flags);
    if (recieved == -1) {
        return std::unexpected{SocketErrors::CanNotReceive};
    }
    buffer.resize(recieved);

    return {buffer};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::sendBuffer(
    fd_t remote, const std::string& buffer, flags_t flags) const noexcept
    -> std::expected<u64, SocketErrors> {
    i64 sent = send(remote, buffer.data(), buffer.size(), flags);
    if (sent == -1) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {sent};
}

}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_SOCKET_HPP_
