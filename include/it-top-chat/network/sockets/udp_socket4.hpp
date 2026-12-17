#ifndef INCLUDE_SOCKETS_UDP_SOCKET4_HPP_
#define INCLUDE_SOCKETS_UDP_SOCKET4_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include <expected>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/socket.hpp"

namespace ittopchat::sockets {

class UdpSocket4 : public BaseSocket<sockaddr_in, sockaddrs::SocketData4> {
   public:
    [[nodiscard]] static auto create() noexcept
        -> std::expected<UdpSocket4, SocketErrors> {
        int sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_fd == -1) {
            return std::unexpected{SocketErrors::CanNotInit};
        }
        return UdpSocket4{sock_fd};
    }
    [[nodiscard]] auto recvFrom(u64 size, flags_t flags = 0) const noexcept
        -> std::expected<std::pair<std::string, sockaddr_in>, SocketErrors>;
    [[nodiscard]] auto sendTo(const sockaddr_in& sock_addr,
                              std::string_view buffer,
                              flags_t flags = 0) const noexcept
        -> std::expected<u64, SocketErrors>;

   private:
    explicit UdpSocket4(fd_t sock_fd)
        : BaseSocket<sockaddr_in, sockaddrs::SocketData4>(AF_INET, sock_fd) {}
};

static_assert(UdpSocket<UdpSocket4, sockaddr_in, sockaddrs::SocketData4>);

[[nodiscard]] inline auto UdpSocket4::recvFrom(u64 size,
                                               flags_t flags) const noexcept
    -> std::expected<std::pair<std::string, sockaddr_in>, SocketErrors> {
    std::string buffer{};
    buffer.resize(size);

    sockaddr_in remote_addr{};
    u32 remote_addr_size = sizeof(sockaddr_in);

    i64 recieved =
        recvfrom(getFd(), buffer.data(), buffer.size(), flags,
                 reinterpret_cast<sockaddr*>(&remote_addr), &remote_addr_size);
    if (recieved == -1) {
        return std::unexpected{SocketErrors::CanNotReceive};
    }
    buffer.resize(recieved);

    return {std::pair{std::move(buffer), remote_addr}};
}

[[nodiscard]] inline auto UdpSocket4::sendTo(const sockaddr_in& sock_addr,
                                             std::string_view buffer,
                                             flags_t flags) const noexcept
    -> std::expected<u64, SocketErrors> {
    i64 sent = sendto(getFd(), buffer.data(), buffer.size(), flags,
                      reinterpret_cast<const sockaddr*>(&sock_addr),
                      sizeof(sockaddr_in));
    if (sent == -1) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {sent};
}
}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_UDP_SOCKET4_HPP_
