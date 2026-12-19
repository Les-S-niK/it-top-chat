
#ifndef INCLUDE_PROTOCOL_PACKET_HPP_
#define INCLUDE_PROTOCOL_PACKET_HPP_

#include <format>
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <utility>

#include "it-top-chat/utils/numbers.hpp"

namespace ittopchat::protocol {

struct Header {
    constexpr static u32 version = 1;
    constexpr static u32 version_size = sizeof(version);
    std::string command_type;
};

struct Sender {
    std::string id;
    std::string nickname;
};

class Payload {
   private:
    Sender _sender;
    std::string _message;

   public:
    Payload(Sender sender, std::string message) noexcept
        : _sender(std::move(sender)), _message(std::move(message)) {}

    [[nodiscard]] auto getSize() const noexcept -> u32 {
        return _message.size() + _sender.id.size() + _sender.nickname.size();
    }
    [[nodiscard]] auto getSenderView() const noexcept -> const Sender& {
        return _sender;
    }
    [[nodiscard]] auto getMessageView() const noexcept -> std::string_view {
        return _message;
    }
};

class Packet {
   public:
    constexpr static std::string_view signature = "ITTOP";
    constexpr static char delimeter = '|';
    constexpr static std::string_view regex_template =
        R"(^(([A-Z]+)\|(\d+)\|([A-Za-z]+)\|([^|]+)\|([^|]+)\|((.+)?\n?))$)";
    struct Types {
        static constexpr std::string_view hello = "HELLO";
        static constexpr std::string_view bye = "BYE";
        static constexpr std::string_view ack = "ACK";
        static constexpr std::string_view msg = "MSG";
    };

   private:
    Header _header;
    Payload _payload;

   public:
    [[nodiscard]] static auto parse(const std::string& str) noexcept
        -> std::optional<Packet> {
        auto matches_opt = matchRegex(str);
        if (not matches_opt.has_value()) {
            return std::nullopt;
        }
        std::smatch matches = std::move(matches_opt.value());

        return fromRegexMatches(matches);
    }

    [[nodiscard]] auto validate() const noexcept -> bool {
        auto parse_res = parse(toString());
        return parse_res.has_value();
    }

    Packet(Header header, Payload payload) noexcept
        : _header(std::move(header)), _payload(std::move(payload)) {}

    [[nodiscard]] auto getSize() const noexcept -> u64 {
        return Header::version_size + _header.command_type.size() +
               _payload.getSize();
    }
    [[nodiscard]] auto getHeaderView() const noexcept -> const Header& {
        return _header;
    }
    [[nodiscard]] auto getPayloadView() const noexcept -> const Payload& {
        return _payload;
    }
    [[nodiscard]] auto toString() const noexcept -> std::string {
        std::string packet =
            std::format("{}{}{}{}{}{}{}{}{}{}", signature, delimeter,
                        Header::version, delimeter, _header.command_type,
                        delimeter, _payload.getSenderView().id, delimeter,
                        _payload.getSenderView().nickname, delimeter);
        if (isWithPayload(_header.command_type)) {
            return std::format("{}{}\n", packet, _payload.getMessageView());
        }
        return packet;
    }

   private:
    [[nodiscard]] static auto matchRegex(const std::string& str) noexcept
        -> std::optional<std::smatch> {
        std::regex regex{regex_template.data()};
        std::smatch matches{};

        if (not std::regex_match(str, matches, regex)) {
            return std::nullopt;
        }
        return {matches};
    }

    [[nodiscard]] static auto fromRegexMatches(
        const std::smatch& matches) noexcept -> std::optional<Packet> {
        // Интереса ради проверял безопасность выхода за границы через
        // operator[]. UB нет, возвращается подготовленный заранее объект, так
        // что всё безопасно.
        std::string version = matches[3];
        std::string type = matches[4];
        std::string sender_id = matches[5];
        std::string nickname = matches[6];
        std::string payload_str = matches[7];

        if (not validatePacket(version, type, payload_str)) {
            return std::nullopt;
        }

        if (not payload_str.empty() && payload_str.back() == '\n') {
            payload_str.pop_back();
        }

        Header header{.command_type = std::move(type)};
        Sender sender{
            .id = std::move(sender_id),
            .nickname = std::move(nickname),
        };
        Payload payload{sender, payload_str};
        Packet packet{header, payload};

        return {packet};
    }

    [[nodiscard]] static auto validatePacket(std::string_view version,
                                             std::string_view type,
                                             std::string_view payload) noexcept
        -> bool {
        if (version != std::to_string(Header::version)) {
            return false;
        }
        if (not isValidType(type)) {
            return false;
        }
        if (not isWithPayload(type) && not payload.empty()) {
            return false;
        }
        if (isTcpPacket(type)) {
            if (not isValidTcpPacket(type, payload)) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] static auto isValidType(std::string_view type) noexcept
        -> bool {
        return (type == Types::bye or type == Types::ack or
                type == Types::hello or type == Types::msg);
    }

    [[nodiscard]] static auto isWithPayload(std::string_view type) noexcept
        -> bool {
        return not(type == Types::bye or type == Types::hello);
    }

    [[nodiscard]] static auto isTcpPacket(std::string_view type) noexcept
        -> bool {
        return (type == Types::ack or type == Types::msg);
    }

    [[nodiscard]] static auto isValidTcpPacket(
        std::string_view type, std::string_view payload) noexcept -> bool {
        if (type == Types::ack && payload.size() > 1) {
            return false;
        }
        if (payload.empty()) {
            return false;
        }
        return payload.back() == '\n';
    }
};
}  // namespace ittopchat::protocol

#endif  // INCLUDE_PROTOCOL_PACKET_HPP_
