#ifndef INCLUDE_UDP_BASE_SOCKET_HPP_
#define INCLUDE_UDP_BASE_SOCKET_HPP_

#include <netinet/in.h>
#include <sys/socket.h>

#include <expected>

#include "it-top-chat/network/sockets/base_socket.hpp"
#include "it-top-chat/network/sockets/sockaddrs/sockaddr4.hpp"
#include "it-top-chat/network/sockets/udp/socket.hpp"

namespace ittopchat::sockets::udp {

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
class BaseUdpSocket : public BaseSocket<SockAddrT, SockDataT> {
   public:
    BaseUdpSocket(const BaseUdpSocket&) = delete;
    BaseUdpSocket(BaseUdpSocket&&) = default;
    auto operator=(const BaseUdpSocket&) -> BaseUdpSocket& = delete;
    auto operator=(BaseUdpSocket&&) -> BaseUdpSocket& = delete;

    explicit BaseUdpSocket(u8 address_family, fd_t sock_fd)
        : BaseSocket<SockAddrT, SockDataT>(address_family, sock_fd) {}

    [[nodiscard]] auto recvFrom(u64 size, flags_t flags = 0) const noexcept
        -> std::expected<std::pair<std::string, SockAddrT>, SocketErrors>;
    [[nodiscard]] auto sendTo(const SockAddrT& sock_addr,
                              std::string_view buffer,
                              flags_t flags = 0) const noexcept
        -> std::expected<u64, SocketErrors>;

   protected:
    ~BaseUdpSocket() = default;
};

static_assert(UdpSocket<BaseUdpSocket<sockaddr_in, sockaddrs::SocketData4>,
                        sockaddr_in, sockaddrs::SocketData4>);

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseUdpSocket<SockAddrT, SockDataT>::recvFrom(
    u64 size, flags_t flags) const noexcept
    -> std::expected<std::pair<std::string, SockAddrT>, SocketErrors> {
    std::string buffer{};
    buffer.resize(size);

    SockAddrT remote_addr{};
    u32 remote_addr_size = sizeof(SockAddrT);

    i64 recieved =
        recvfrom(this->getFd(), buffer.data(), buffer.size(), flags,
                 reinterpret_cast<sockaddr*>(&remote_addr), &remote_addr_size);
    if (recieved == -1) {
        return std::unexpected{SocketErrors::CanNotReceive};
    }
    buffer.resize(recieved);

    return {std::pair{std::move(buffer), remote_addr}};
}

template <sockaddrs::SockAddr SockAddrT,
          sockaddrs::SocketData<SockAddrT> SockDataT>
[[nodiscard]] inline auto BaseUdpSocket<SockAddrT, SockDataT>::sendTo(
    const SockAddrT& sock_addr, std::string_view buffer,
    flags_t flags) const noexcept -> std::expected<u64, SocketErrors> {
    i64 sent = sendto(this->getFd(), buffer.data(), buffer.size(), flags,
                      reinterpret_cast<const sockaddr*>(&sock_addr),
                      sizeof(SockAddrT));
    if (sent == -1) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {sent};
}
}  // namespace ittopchat::sockets::udp

#endif  // INCLUDE_UDP_BASE_SOCKET_HPP_
