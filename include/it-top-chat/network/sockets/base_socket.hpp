
#ifndef INCLUDE_SOCKETS_SOCKET_HPP_
#define INCLUDE_SOCKETS_SOCKET_HPP_

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <expected>
#include <string_view>
#include <utility>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"
#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets {

using flags_t = i32;
using sockaddrs::fd_t;

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
class BaseSocket {
   private:
    fd_t _fd;
    u8 _address_family;

   public:
    explicit BaseSocket(u8 address_family, fd_t sock_fd)
        : _fd{sock_fd}, _address_family{address_family} {}
    BaseSocket(const BaseSocket&) = delete;
    BaseSocket(BaseSocket&& other) noexcept;
    auto operator=(const BaseSocket&) -> BaseSocket& = delete;
    auto operator=(BaseSocket&&) -> BaseSocket& = delete;

    [[nodiscard]] auto getFd() const noexcept -> fd_t { return _fd; }
    [[nodiscard]] auto bindSock(std::string_view host, u16 port) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto setSockOpt(int opt_name, int opt_val)
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto setRecvTimeout(std::chrono::milliseconds timeout)
        const noexcept -> std::expected<void, SocketErrors>;
    auto shutdownSock() noexcept;
    auto closeSock() noexcept;

   protected:
    ~BaseSocket();
};

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
inline BaseSocket<SockAddrT, SockDataT>::BaseSocket(BaseSocket&& other) noexcept
    : _fd{std::exchange(other._fd, -1)},
      _address_family{std::exchange(other._address_family, 0)} {};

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
        bind(_fd, reinterpret_cast<struct sockaddr*>(&socket_addr.value()),
             sizeof(SockAddrT));

    if (bind_result == -1) {
        return std::unexpected{SocketErrors::CanNotBind};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::setSockOpt(
    int opt_name, int opt_val) -> std::expected<void, SocketErrors> {
    int result =
        setsockopt(_fd, SOL_SOCKET, opt_name, &opt_val, sizeof(opt_val));
    if (result == -1) {
        return std::unexpected{SocketErrors::CanNotSetSockOpt};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseSocket<SockAddrT, SockDataT>::setRecvTimeout(
    std::chrono::milliseconds timeout) const noexcept
    -> std::expected<void, SocketErrors> {
    timeval timev{};
    const u16 ms_in_sec = 1000;

    timev.tv_sec = static_cast<time_t>(timeout.count() / ms_in_sec);
    timev.tv_usec =
        static_cast<suseconds_t>((timeout.count() % ms_in_sec) * ms_in_sec);
    int result =
        setsockopt(_fd, SOL_SOCKET, SO_RCVTIMEO, &timev, sizeof(timev));
    if (result == -1) {
        return std::unexpected{SocketErrors::CanNotSetSockOpt};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
inline auto BaseSocket<SockAddrT, SockDataT>::shutdownSock() noexcept {
    if (_fd != -1) {
        shutdown(_fd, SHUT_RDWR);
    }
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
inline auto BaseSocket<SockAddrT, SockDataT>::closeSock() noexcept {
    if (_fd != -1) {
        close(_fd);
    }
}
template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
inline BaseSocket<SockAddrT, SockDataT>::~BaseSocket() {
    shutdownSock();
    closeSock();
    _fd = -1;
}

}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_SOCKET_HPP_
