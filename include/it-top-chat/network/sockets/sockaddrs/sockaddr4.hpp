
#ifndef INCLUDE_SOCKET_DATA_SOCKET_DATA4_HPP_
#define INCLUDE_SOCKET_DATA_SOCKET_DATA4_HPP_

#include <netinet/in.h>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"

namespace ittopchat::sockets::sockaddrs {

class SocketData4 {
   private:
    fd_t _fd;
    sockaddr_in _sockaddr;

   public:
    constexpr SocketData4(fd_t sock_fd, sockaddr_in sockaddr)
        : _fd(sock_fd), _sockaddr(sockaddr) {};

    [[nodiscard]] constexpr auto getFd() const noexcept -> fd_t { return _fd; }
    [[nodiscard]] constexpr auto getSockaddr() const noexcept -> sockaddr_in {
        return _sockaddr;
    }
};

static_assert(sockaddrs::SocketData<SocketData4, sockaddr_in>);
}  // namespace ittopchat::sockets::sockaddrs

#endif  // INCLUDE_SOCKET_DATA_SOCKET_DATA4_HPP_
