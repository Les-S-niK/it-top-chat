#ifndef INCLUDE_UDP_SOCKET4_HPP_
#define INCLUDE_UDP_SOCKET4_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/udp/base_socket.hpp"

namespace ittopchat::sockets::udp {

class UdpSocket4
    : public BaseUdpSocket<sockaddrs::SockAddr4, sockaddrs::SocketData4> {
   public:
    [[nodiscard]] static auto create() noexcept
        -> std::expected<UdpSocket4, SocketErrors> {
        int sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_fd == -1) {
            return std::unexpected{SocketErrors::CanNotInit};
        }

        UdpSocket4 sock{sock_fd};
        constexpr u16 default_milliseconds = 250;

        auto timeout_result = sock.setRecvTimeout(
            std::chrono::milliseconds{default_milliseconds});
        if (not timeout_result.has_value()) {
            return std::unexpected{timeout_result.error()};
        }
        return sock;
    }

    [[nodiscard]] static auto getAddrFamily() noexcept -> u8 {
        return AF_INET;
    };

   private:
    explicit UdpSocket4(fd_t sock_fd)
        : BaseUdpSocket<sockaddrs::SockAddr4, sockaddrs::SocketData4>(
              AF_INET, sock_fd) {}
};

static_assert(
    UdpSocket<UdpSocket4, sockaddrs::SockAddr4, sockaddrs::SocketData4>);

}  // namespace ittopchat::sockets::udp

#endif  // INCLUDE_UDP_SOCKET4_HPP_
