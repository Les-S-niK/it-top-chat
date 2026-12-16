
#ifndef INCLUDE_SOCKETS_TCP_SOCKET4_HPP_
#define INCLUDE_SOCKETS_TCP_SOCKET4_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include <expected>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/socket.hpp"

namespace ittopchat::sockets {

class TcpSocket4 : public BaseSocket<sockaddr_in, sockaddrs::SocketData4> {
   public:
    [[nodiscard]] static auto create() noexcept
        -> std::expected<TcpSocket4, SocketErrors> {
        int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_fd == -1) {
            return std::unexpected{SocketErrors::CanNotInit};
        }
        return TcpSocket4{sock_fd};
    }

   private:
    explicit TcpSocket4(fd_t sock_fd)
        : BaseSocket<sockaddr_in, sockaddrs::SocketData4>(AF_INET, sock_fd) {}
};

static_assert(Socket<TcpSocket4, sockaddr_in, sockaddrs::SocketData4>);
}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_TCP_SOCKET4_HPP_
