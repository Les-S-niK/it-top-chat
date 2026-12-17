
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

    [[nodiscard]] auto listenSock(i32 backlog_size) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto acceptSock() const noexcept
        -> std::expected<sockaddrs::SocketData4, SocketErrors>;
    [[nodiscard]] auto connectSock(const sockaddr_in& sock_addr) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] static auto recvBuffer(fd_t remote, u64 size,
                                         flags_t flags = 0) noexcept
        -> std::expected<std::string, SocketErrors>;
    [[nodiscard]] static auto sendBuffer(fd_t remote, const std::string& buffer,
                                         flags_t flags = 0) noexcept
        -> std::expected<u64, SocketErrors>;

   private:
    explicit TcpSocket4(fd_t sock_fd)
        : BaseSocket<sockaddr_in, sockaddrs::SocketData4>(AF_INET, sock_fd) {}
};

static_assert(TcpSocket<TcpSocket4, sockaddr_in, sockaddrs::SocketData4>);

[[nodiscard]] inline auto TcpSocket4::listenSock(
    i32 backlog_size) const noexcept -> std::expected<void, SocketErrors> {
    int listen_result = listen(getFd(), backlog_size);

    if (listen_result == -1) {
        return std::unexpected{SocketErrors::CanNotListen};
    }
    return {};
}

[[nodiscard]] inline auto TcpSocket4::acceptSock() const noexcept
    -> std::expected<sockaddrs::SocketData4, SocketErrors> {
    sockaddr_in socket_addr{};
    u32 sock_addr_size = sizeof(sockaddr_in);
    fd_t remote_fd = accept(getFd(), reinterpret_cast<sockaddr*>(&socket_addr),
                            &sock_addr_size);

    if (remote_fd == -1) {
        return std::unexpected{SocketErrors::CanNotAccept};
    }
    return {sockaddrs::SocketData4{remote_fd, socket_addr}};
}

[[nodiscard]] inline auto TcpSocket4::connectSock(const sockaddr_in& sock_addr)
    const noexcept -> std::expected<void, SocketErrors> {
    int connect_result =
        connect(getFd(), reinterpret_cast<const sockaddr*>(&sock_addr),
                sizeof(sockaddr_in));
    if (connect_result == -1) {
        return std::unexpected{SocketErrors::CanNotConnect};
    }
    return {};
}

[[nodiscard]] inline auto TcpSocket4::recvBuffer(fd_t remote, u64 size,
                                                 flags_t flags) noexcept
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

[[nodiscard]] inline auto TcpSocket4::sendBuffer(fd_t remote,
                                                 const std::string& buffer,
                                                 flags_t flags) noexcept
    -> std::expected<u64, SocketErrors> {
    i64 sent = send(remote, buffer.data(), buffer.size(), flags);
    if (sent == -1) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {sent};
}

}  // namespace ittopchat::sockets

#endif  // INCLUDE_SOCKETS_TCP_SOCKET4_HPP_
