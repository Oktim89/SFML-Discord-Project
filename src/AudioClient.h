#pragma once

#include <SFML/Audio.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Network.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

#include "AudioStreamRecorder.h"
#include "PacketType.h"

class AudioClient
{
public:
    void connect();
    void run();
    void play(const std::vector<std::int16_t>& samples);
    void processScreenPacket(sf::Packet& packet);

    std::atomic<bool> running{ true };
    std::atomic<bool> connected{ false };

    std::unique_ptr<sf::UdpSocket> socket;
    sf::Image decodedImage;
    std::uint32_t latestFrameID = UINT32_MAX;
    std::mutex imageMutex;
private:
    static constexpr std::size_t MAX_CHUNK_SIZE = 1100;
    static constexpr std::size_t MAX_FRAME_CHUNKS = 10000;

    struct ReceivedFrame
    {
        std::vector<std::vector<std::uint8_t>> chunks;
        std::size_t receivedChunks = 0;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        std::chrono::steady_clock::time_point lastPacketAt;
    };

    void discardExpiredFrames();

    unsigned short senderPort{};
    std::optional<sf::IpAddress> sender;

    AudioStreamRecorder recorder;
    sf::SoundBuffer buffer;
    std::unique_ptr<sf::Sound> sound;

    std::unordered_map<std::uint32_t, ReceivedFrame> receivedFrames;

    // The receive thread writes this. If the render thread reads it later,
    // protect that access with this mutex too.
    
  
};
