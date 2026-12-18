

#ifndef INCLUDE_TCP_BASE_SOCKET_HPP_
#define INCLUDE_TCP_BASE_SOCKET_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include <expected>

#include "it-top-chat/network/sockets/base_socket.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/tcp/socket.hpp"

namespace ittopchat::sockets::tcp {

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
class BaseTcpSocket : public BaseSocket<SockAddrT, SockDataT> {
   public:
    BaseTcpSocket(const BaseTcpSocket&) = delete;
    BaseTcpSocket(BaseTcpSocket&&) = default;
    auto operator=(const BaseTcpSocket&) -> BaseTcpSocket& = delete;
    auto operator=(BaseTcpSocket&&) -> BaseTcpSocket& = delete;
    explicit BaseTcpSocket(u8 address_family, fd_t sock_fd)
        : BaseSocket<SockAddrT, SockDataT>(address_family, sock_fd) {}

    [[nodiscard]] auto listenSock(i32 backlog_size) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto acceptSock() const noexcept
        -> std::expected<SockDataT, SocketErrors>;
    [[nodiscard]] auto connectSock(const SockAddrT& sock_addr) const noexcept
        -> std::expected<void, SocketErrors>;
    [[nodiscard]] static auto recvBuffer(fd_t remote, u64 size,
                                         flags_t flags = 0) noexcept
        -> std::expected<std::string, SocketErrors>;
    [[nodiscard]] static auto sendBuffer(fd_t remote, const std::string& buffer,
                                         flags_t flags = 0) noexcept
        -> std::expected<u64, SocketErrors>;

   protected:
    ~BaseTcpSocket() = default;
};

static_assert(TcpSocket<BaseTcpSocket<sockaddr_in, sockaddrs::SocketData4>,
                        sockaddr_in, sockaddrs::SocketData4>);

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseTcpSocket<SockAddrT, SockDataT>::listenSock(
    i32 backlog_size) const noexcept -> std::expected<void, SocketErrors> {
    int listen_result = listen(this->getFd(), backlog_size);

    if (listen_result == -1) {
        return std::unexpected{SocketErrors::CanNotListen};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseTcpSocket<SockAddrT, SockDataT>::acceptSock()
    const noexcept -> std::expected<SockDataT, SocketErrors> {
    SockAddrT socket_addr{};
    u32 sock_addr_size = sizeof(SockAddrT);
    fd_t remote_fd =
        accept(this->getFd(), reinterpret_cast<sockaddr*>(&socket_addr),
               &sock_addr_size);

    if (remote_fd == -1) {
        return std::unexpected{SocketErrors::CanNotAccept};
    }
    return {SockDataT{remote_fd, socket_addr}};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseTcpSocket<SockAddrT, SockDataT>::connectSock(
    const SockAddrT& sock_addr) const noexcept
    -> std::expected<void, SocketErrors> {
    int connect_result =
        connect(this->getFd(), reinterpret_cast<const sockaddr*>(&sock_addr),
                sizeof(SockAddrT));
    if (connect_result == -1) {
        return std::unexpected{SocketErrors::CanNotConnect};
    }
    return {};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseTcpSocket<SockAddrT, SockDataT>::recvBuffer(
    fd_t remote, u64 size, flags_t flags) noexcept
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
[[nodiscard]] inline auto BaseTcpSocket<SockAddrT, SockDataT>::sendBuffer(
    fd_t remote, const std::string& buffer, flags_t flags) noexcept
    -> std::expected<u64, SocketErrors> {
    i64 sent = send(remote, buffer.data(), buffer.size(), flags);
    if (sent == -1) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {sent};
}

}  // namespace ittopchat::sockets::tcp

#endif  // INCLUDE_TCP_BASE_SOCKET_HPP_
