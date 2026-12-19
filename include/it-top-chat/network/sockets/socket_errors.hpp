
#ifndef INCLUDE_SOCKETS_SOCKET_ERRORS_HPP_
#define INCLUDE_SOCKETS_SOCKET_ERRORS_HPP_

#include <format>
#include <string_view>

#include "it-top-chat/utils/numbers.hpp"

enum class SocketErrors : u8 {
    CanNotInit,
    CanNotBind,
    CanNotListen,
    CanNotAccept,
    CanNotConnect,
    CanNotReceive,
    CanNotSend,
    CanNotParseHostAddr,
    CanNotSetSockOpt,
    InvalidRecievedData,
    WouldBlock,
};

[[nodiscard]] constexpr auto socketErrorsToStringView(SocketErrors error)
    -> std::string_view {
    switch (error) {
        case SocketErrors::CanNotInit:
            return "Can not initialize socket";
        case SocketErrors::CanNotBind:
            return "Can not bind socket";
        case SocketErrors::CanNotListen:
            return "Can not set backlog size via <listen>";
        case SocketErrors::CanNotAccept:
            return "Can not accept a connection";
        case SocketErrors::CanNotConnect:
            return "Can not connect to the endpoint";
        case SocketErrors::CanNotReceive:
            return "Can not receive data from remote";
        case SocketErrors::CanNotSend:
            return "Can not send data to remote";
        case SocketErrors::CanNotParseHostAddr:
            return "Can not parse provided host address";
        case SocketErrors::CanNotSetSockOpt:
            return "Can not set socket option";
        case SocketErrors::InvalidRecievedData:
            return "Recieved invalid data from socket";
        case SocketErrors::WouldBlock:
            return "Operation would block (timeout)";
    }
}

template <>
struct std::formatter<SocketErrors> : std::formatter<std::string_view> {
    auto format(SocketErrors error, auto& ctx) const {
        std::string_view result = socketErrorsToStringView(error);
        return std::formatter<std::string_view>::format(result, ctx);
    }
};

#endif  // INCLUDE_SOCKETS_SOCKET_ERRORS_HPP_
