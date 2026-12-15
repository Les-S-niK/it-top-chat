#ifndef INCLUDE_SOCKETS_SOCKET_DATA_HPP_
#define INCLUDE_SOCKETS_SOCKET_DATA_HPP_

#include <concepts>

#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::sockets::sockaddrs {

using fd_t = i32;

template <typename SockAddrT>
concept SockAddr = requires(SockAddrT socket_addr) {
    socket_addr.sin_addr;
    socket_addr.sin_port;
    socket_addr.sin_family;
};

template <typename SocketDataT, typename SockAddrT>
concept SocketData = SockAddr<SockAddrT> and
                     requires(SocketDataT sock_data, SockAddrT socket_addr) {
                         { sock_data.getFd() } -> std::same_as<fd_t>;
                         { sock_data.getSockaddr() } -> std::same_as<SockAddrT>;
                     };
};  // namespace ittopchat::sockets::sockaddrs

#endif  // INCLUDE_SOCKETS_SOCKET_DATA_HPP_
