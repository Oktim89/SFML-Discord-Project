#pragma once

#include <SFML/Network/Packet.hpp>
#include <cstdint>

// Shared by the sender and receiver. Keep these values identical on both sides.
enum class PacketType : std::uint8_t
{
    AUDIO = 0,
    END = 1,
    SCREEN_SHARE = 2
};

inline sf::Packet& operator<<(sf::Packet& packet, PacketType type)
{
    return packet << static_cast<std::uint8_t>(type);
}

inline sf::Packet& operator>>(sf::Packet& packet, PacketType& type)
{
    std::uint8_t value{};
    if (packet >> value)
        type = static_cast<PacketType>(value);

    return packet;
}
