
#ifndef INCLUDE_PROTOCOL_ACTIVE_USERS_HPP_
#define INCLUDE_PROTOCOL_ACTIVE_USERS_HPP_

#include <array>
#include <chrono>
#include <unordered_map>

#include "it-top-chat/utils/mutex.hpp"
#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::active_users {

template <u8 PrAddrSize>
struct ActiveUser {
    using time_point = std::chrono::steady_clock::time_point;
    using praddr_t = std::array<u8, PrAddrSize>;

    std::string nickname;
    praddr_t praddr;
    time_point last_seen = std::chrono::steady_clock::now();
};

template <u8 PrAddrSize>
struct ActiveUsers {
    using active_users_t =
        std::unordered_map<std::string, ActiveUser<PrAddrSize>>;

    utils::Mutex<active_users_t> data;
};

}  // namespace ittopchat::active_users

template <u8 PrAddrSize>
struct std::formatter<ittopchat::active_users::ActiveUser<PrAddrSize>>
    : std::formatter<std::string> {
    auto format(const ittopchat::active_users::ActiveUser<PrAddrSize>& user,
                std::format_context& ctx) const {
        std::string result = std::format(
            "User:\n\tNickname: {},\n\tPraddr: {},\n\tLast Seen: {}",
            user.nickname, user.praddr,
            user.last_seen.time_since_epoch().count());

        return std::formatter<std::string>::format(result, ctx);
    }
};

#endif  // INCLUDE_PROTOCOL_ACTIVE_USERS_HPP_
