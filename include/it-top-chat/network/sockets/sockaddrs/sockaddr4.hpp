
#ifndef INCLUDE_SOCKET_DATA_SOCKET_DATA4_HPP_
#define INCLUDE_SOCKET_DATA_SOCKET_DATA4_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"

namespace ittopchat::sockets::sockaddrs {

class SockAddr4 {
   private:
    sockaddr_in _sin{};

   public:
    [[nodiscard]] auto getAddr() noexcept -> in_addr& { return _sin.sin_addr; }
    [[nodiscard]] auto getAddr() const noexcept -> const in_addr& {
        return _sin.sin_addr;
    }
    [[nodiscard]] auto getPort() noexcept -> in_port_t& {
        return _sin.sin_port;
    }
    [[nodiscard]] auto getPort() const noexcept -> const in_port_t& {
        return _sin.sin_port;
    }
    [[nodiscard]] auto getFamily() noexcept -> sa_family_t& {
        return _sin.sin_family;
    }
    [[nodiscard]] auto getFamily() const noexcept -> const sa_family_t& {
        return _sin.sin_family;
    }
};

class SocketData4 {
   private:
    fd_t _fd;
    SockAddr4 _sockaddr;

   public:
    constexpr SocketData4(fd_t sock_fd, SockAddr4 sockaddr)
        : _fd(sock_fd), _sockaddr(sockaddr) {};

    [[nodiscard]] constexpr auto getFd() const noexcept -> fd_t { return _fd; }
    [[nodiscard]] constexpr auto getSockaddr() const noexcept -> SockAddr4 {
        return _sockaddr;
    }
};

static_assert(sockaddrs::SocketData<SocketData4, SockAddr4>);
}  // namespace ittopchat::sockets::sockaddrs

#endif  // INCLUDE_SOCKET_DATA_SOCKET_DATA4_HPP_
