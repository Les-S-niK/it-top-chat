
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
#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets {

using flags_t = u32;
using sockaddrs::fd_t;

enum class SocketErrors : u8 {
    CanNotInit,
    CanNotBind,
    CanNotListen,
    CanNotAccept,
    CanNotConnect,
    CanNotReceive,
    CanNotSend,
    CanNotParseHostAddr,
};

template <typename SocketT, typename SockAddrT, typename SocketDataT>
concept Socket =
    sockaddrs::SocketData<SocketDataT, SockAddrT> and
    requires(SocketT sock, std::string&& host, u16 port, u32 backlog_size,
             const SocketDataT& remote, u64 size, flags_t flags,
             std::string&& buffer) {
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
    [[nodiscard]] auto connectSock(const SockDataT& remote) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto recvBuffer(u64 size, const SockDataT& remote,
                                  flags_t flags = 0) const noexcept
        -> std::expected<std::string, SocketErrors>;
    [[nodiscard]] auto sendBuffer(const SockDataT& remote,
                                  const std::string& buffer,
                                  flags_t flags = 0) const noexcept
        -> std::expected<u64, SocketErrors>;

   private:
    [[nodiscard]] static auto fillSockAddr(std::string_view host, u16 port)
        -> std::expected<SockAddrT, SocketErrors>;
};

static_assert(Socket<BaseSocket<sockaddr_in, sockaddrs::SocketData4>,
                     sockaddr_in, sockaddrs::SocketData4>);

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::bindSock(
    std::string_view host, u16 port) const noexcept
    -> std::expected<void, SocketErrors> {
    SockAddrT socket_addr = fillSockAddr(host, port);
    int bind_result =
        bind(_fd, reinterpret_cast<struct sockaddr*>(&socket_addr),
             sizeof(sockaddr));

    if (bind_result == -1) {
        return std::unexpected{SocketErrors::CanNotBind};
    }
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::listenSock(
    i32 backlog_size) const noexcept -> std::expected<void, SocketErrors> {
    int listen_result = listen(_fd, backlog_size);

    if (listen_result == -1) {
        return std::unexpected{SocketErrors::CanNotListen};
    }
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::acceptSock()
    const noexcept -> std::expected<SockDataT, SocketErrors> {
    SockAddrT socket_addr{};
    int result_accept = accept(_fd, &socket_addr, sizeof(SockAddrT));

    if (result_accept == -1) {
        return std::unexpected{SocketErrors::CanNotAccept};
    }
    return socket_addr;
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::connectSock(
    const SockDataT& remote) const noexcept
    -> std::expected<void, SocketErrors> {
    SockAddrT socket_addr = remote.getSockaddr();
    int connect_result = connect(_fd, &socket_addr(), sizeof(socket_addr));
    if (connect_result == -1) {
        return std::unexpected{SocketErrors::CanNotConnect};
    }
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::recvBuffer(
    u64 size, const SockDataT& remote, flags_t flags) const noexcept
    -> std::expected<std::string, SocketErrors> {
    std::string buffer{};
    buffer.resize(size);

    i64 recieved = recv(remote.getFd(), buffer.data(), buffer.size(), flags);
    if (recieved == -1) {
        return std::unexpected{SocketErrors::CanNotReceive};
    }
    buffer.resize(recieved);

    return {buffer};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::sendBuffer(
    const SockDataT& remote, const std::string& buffer,
    flags_t flags) const noexcept -> std::expected<u64, SocketErrors> {
    i64 sent = send(remote.getFd(), buffer.data(), buffer.size(), flags);
    if (sent == -1) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {sent};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::fillSockAddr(
    std::string_view host, u16 port) -> std::expected<SockAddrT, SocketErrors> {
    SockAddrT sin{};

    int pton_result = inet_pton(AF_INET, host.data(), &sin.sin_addr);
    if (pton_result == -1) {
        return std::unexpected{SocketErrors::CanNotParseHostAddr};
    }
    sin.sin_port = htons(port);

    return sin;
}

}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_SOCKET_HPP_
