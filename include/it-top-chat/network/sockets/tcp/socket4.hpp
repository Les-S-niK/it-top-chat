
#ifndef INCLUDE_TCP_SOCKET4_HPP_
#define INCLUDE_TCP_SOCKET4_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/tcp/base_socket.hpp"
#include "it-top-chat/network/sockets/tcp/socket.hpp"

namespace ittopchat::sockets::tcp {

class TcpSocket4
    : public BaseTcpSocket<sockaddrs::SockAddr4, sockaddrs::SocketData4> {
   public:
    [[nodiscard]] static auto create() noexcept
        -> std::expected<TcpSocket4, SocketErrors> {
        int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_fd == -1) {
            return std::unexpected{SocketErrors::CanNotInit};
        }
        return TcpSocket4{sock_fd};
    }

    [[nodiscard]] static auto getAddrFamily() noexcept -> u8 {
        return AF_INET;
    };

   private:
    explicit TcpSocket4(fd_t sock_fd)
        : BaseTcpSocket<sockaddrs::SockAddr4, sockaddrs::SocketData4>(
              AF_INET, sock_fd) {}
};

static_assert(
    TcpSocket<TcpSocket4, sockaddrs::SockAddr4, sockaddrs::SocketData4>);

}  // namespace ittopchat::sockets::tcp
#endif  // INCLUDE_TCP_SOCKET4_HPP_
