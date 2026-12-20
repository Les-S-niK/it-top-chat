
#ifndef INCLUDE_UDP_BROADCASTER_HPP_
#define INCLUDE_UDP_BROADCASTER_HPP_

#include <chrono>
#include <expected>
#include <string_view>
#include <thread>

#include "it-top-chat/network/sockets/sockaddrs/sockaddr.hpp"
#include "it-top-chat/network/sockets/socket_errors.hpp"
#include "it-top-chat/network/sockets/udp/socket.hpp"
#include "it-top-chat/protocol/packet.hpp"

namespace ittopchat::udp {

using sockets::sockaddrs::SockAddr;
using sockets::sockaddrs::SocketData;
using sockets::udp::UdpSocket;

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
class UdpBroadcaster {
   private:
    SockT _sock;

   public:
    [[nodiscard]] static auto create() noexcept
        -> std::expected<UdpBroadcaster, SocketErrors>;

    [[nodiscard]] auto run(const std::atomic<bool>& running, u32 interval,
                           const protocol::Packet& packet, u16 port,
                           std::string_view host = "255.255.255.255")
        const noexcept -> std::expected<void, SocketErrors>;
    [[nodiscard]] auto sendOnce(const protocol::Packet& packet, u16 port,
                                std::string_view host = "255.255.255.255")
        const noexcept -> std::expected<void, SocketErrors>;

   private:
    explicit UdpBroadcaster(SockT&& sock);

    [[nodiscard]] auto sendToRemoteWithInterval(u32 interval, SockAddrT remote,
                                                const protocol::Packet& packet)
        const noexcept -> std::expected<void, SocketErrors>;
};

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto
UdpBroadcaster<SockAddrT, SockDataT, SockT>::create() noexcept
    -> std::expected<UdpBroadcaster, SocketErrors> {
    std::expected<SockT, SocketErrors> opt_sock = SockT::create();
    if (not opt_sock.has_value()) {
        return std::unexpected{SocketErrors::CanNotInit};
    }
    SockT sock = std::move(opt_sock.value());

    int enable_broadcast = 1;
    auto set_opt_result = sock.setSockOpt(SO_BROADCAST, enable_broadcast);
    if (not set_opt_result.has_value()) {
        return std::unexpected{SocketErrors::CanNotSetSockOpt};
    }

    return {UdpBroadcaster{std::move(sock)}};
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto UdpBroadcaster<SockAddrT, SockDataT, SockT>::run(
    const std::atomic<bool>& running, u32 interval,
    const protocol::Packet& packet, u16 port,
    std::string_view host) const noexcept -> std::expected<void, SocketErrors> {
    auto remote_opt = sockets::sockaddrs::createSockAddr<SockAddrT>(
        _sock.getAddrFamily(), host, port);
    if (not remote_opt.has_value()) {
        return std::unexpected{SocketErrors::CanNotParseHostAddr};
    }

    while (running.load()) {
        auto send_res =
            sendToRemoteWithInterval(interval, remote_opt.value(), packet);
        if (not send_res.has_value()) {
            return send_res;
        }
    }
    return {};
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto UdpBroadcaster<SockAddrT, SockDataT, SockT>::sendOnce(
    const protocol::Packet& packet, u16 port,
    std::string_view host) const noexcept -> std::expected<void, SocketErrors> {
    auto remote_opt = sockets::sockaddrs::createSockAddr<SockAddrT>(
        _sock.getAddrFamily(), host, port);
    if (not remote_opt.has_value()) {
        return std::unexpected{SocketErrors::CanNotParseHostAddr};
    }

    auto result = _sock.sendTo(remote_opt.value(), packet.toString());
    if (not result.has_value()) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    return {};
}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
inline UdpBroadcaster<SockAddrT, SockDataT, SockT>::UdpBroadcaster(SockT&& sock)
    : _sock{std::move(sock)} {}

template <SockAddr SockAddrT, SocketData<SockAddrT> SockDataT,
          UdpSocket<SockAddrT, SockDataT> SockT>
[[nodiscard]] inline auto
UdpBroadcaster<SockAddrT, SockDataT, SockT>::sendToRemoteWithInterval(
    u32 interval, SockAddrT remote,
    const protocol::Packet& packet) const noexcept
    -> std::expected<void, SocketErrors> {
    auto result = _sock.sendTo(remote, packet.toString());
    if (not result.has_value()) {
        return std::unexpected{SocketErrors::CanNotSend};
    }
    std::this_thread::sleep_for(std::chrono::seconds{interval});
    return {};
}

}  // namespace ittopchat::udp

#endif  // INCLUDE_UDP_BROADCASTER_HPP_
