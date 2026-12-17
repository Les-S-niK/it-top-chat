#ifndef INCLUDE_SOCKETS_SOCKET_DATA_HPP_
#define INCLUDE_SOCKETS_SOCKET_DATA_HPP_

#include <netinet/in.h>

#include <concepts>
#include <optional>
#include <string_view>

#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets::sockaddrs {

using fd_t = i32;

template <typename SockAddrT>
concept SockAddr = requires(SockAddrT socket_addr) {
    socket_addr.sin_addr;
    socket_addr.sin_port;
    socket_addr.sin_family;
};

template <sockaddrs::SockAddr SockAddrT>
[[nodiscard]] constexpr auto createSockAddr(u8 address_family,
                                            std::string_view host, u16 port)
    -> std::optional<SockAddrT> {
    SockAddrT sin{};

    int pton_result = inet_pton(address_family, host.data(), &sin.sin_addr);
    if (pton_result == -1) {
        return std::nullopt;
    }
    sin.sin_port = htons(port);
    sin.sin_family = address_family;

    return {sin};
}

template <typename SocketDataT, typename SockAddrT>
concept SocketData =
    SockAddr<SockAddrT> and
    requires(SocketDataT sock_data, fd_t sock_fd, SockAddrT socket_addr) {
        SocketDataT(sock_fd, socket_addr);
        { sock_data.getFd() } -> std::same_as<fd_t>;
        { sock_data.getSockaddr() } -> std::same_as<SockAddrT>;
    };
};  // namespace ittopchat::sockets::sockaddrs

#endif  // INCLUDE_SOCKETS_SOCKET_DATA_HPP_
