#include "AudioClient.h"

#include <SFML/System/Sleep.hpp>

#include <algorithm>
#include <iostream>
#include <utility>

void AudioClient::connect()
{
    recorder.setChannelCount(2);

    if (!socket)
        socket = std::make_unique<sf::UdpSocket>();

    if (socket->bind(53001) != sf::Socket::Status::Done)
    {
        std::cout << "AudioClient: could not bind UDP port 53001\n";
        return;
    }

    // Blocking receive is appropriate here because run() is on its own thread.
    socket->setBlocking(true);

    std::cout << "AudioClient bound to UDP port "
              << socket->getLocalPort() << '\n';
}

void AudioClient::run()
{
    if (!socket)
    {
        std::cout << "AudioClient: connect() must be called before run()\n";
        return;
    }

    std::cout << "AudioClient receive loop started\n";

    while (running)
    {
        sf::Packet packet;
        const auto status = socket->receive(packet, sender, senderPort);

        if (status != sf::Socket::Status::Done)
        {
            if (running)
                std::cout << "AudioClient: UDP receive error\n";
            continue;
        }

        PacketType type{};
        if (!(packet >> type))
        {
            std::cout << "AudioClient: invalid packet type\n";
            continue;
        }

        switch (type)
        {
        case PacketType::AUDIO:
        {
            std::vector<std::int16_t> samples;
            std::int16_t sample{};

            while (packet >> sample)
                samples.push_back(sample);

            if (!samples.empty())
                play(samples);

            break;
        }

        case PacketType::END:
            recorder.stop();
            std::cout << "Audio transmission ended\n";
            break;

        case PacketType::SCREEN_SHARE:
            processScreenPacket(packet);
            break;

        default:
            std::cout << "AudioClient: unknown packet type\n";
            break;
        }

        discardExpiredFrames();
    }
}

void AudioClient::play(const std::vector<std::int16_t>& samples)
{
    if (!buffer.loadFromSamples(
            samples.data(),
            samples.size(),
            2,
            44100,
            recorder.getChannelMap()))
    {
        std::cout << "AudioClient: failed to load audio samples\n";
        return;
    }

    sound = std::make_unique<sf::Sound>(buffer);
    sound->play();
}

void AudioClient::processScreenPacket(sf::Packet& packet)
{
    std::uint32_t frameID{};
    std::uint32_t chunkIndex{};
    std::uint32_t totalChunks{};
    std::uint32_t width{};
    std::uint32_t height{};

    if (!(packet >> frameID >> chunkIndex >> totalChunks >> width >> height))
    {
        std::cout << "AudioClient: invalid screen packet header\n";
        return;
    }

    if (totalChunks == 0 ||
        totalChunks > MAX_FRAME_CHUNKS ||
        chunkIndex >= totalChunks ||
        width == 0 || height == 0)
    {
        std::cout << "AudioClient: invalid screen packet metadata\n";
        return;
    }

    const std::size_t dataOffset = packet.getReadPosition();
    const std::size_t packetSize = packet.getDataSize();

    if (dataOffset >= packetSize)
    {
        std::cout << "AudioClient: screen packet has no payload\n";
        return;
    }

    const auto* rawData =
        static_cast<const std::uint8_t*>(packet.getData());

    std::vector<std::uint8_t> payload(
        rawData + dataOffset,
        rawData + packetSize
    );

    if (payload.size() > MAX_CHUNK_SIZE)
    {
        std::cout << "AudioClient: screen chunk is larger than expected\n";
        return;
    }

    auto [it, inserted] = receivedFrames.try_emplace(frameID);
    ReceivedFrame& frame = it->second;

    if (inserted)
    {
        frame.chunks.resize(totalChunks);
        frame.width = width;
        frame.height = height;
    }
    else if (frame.chunks.size() != totalChunks ||
             frame.width != width ||
             frame.height != height)
    {
        receivedFrames.erase(it);
        std::cout << "AudioClient: inconsistent metadata for frame "
                  << frameID << '\n';
        return;
    }

    // Ignore duplicate UDP datagrams.
    if (!frame.chunks[chunkIndex].empty())
        return;

    frame.chunks[chunkIndex] = std::move(payload);
    ++frame.receivedChunks;
    frame.lastPacketAt = std::chrono::steady_clock::now();

    // A compressed image must be complete before it can be decoded.
    if (frame.receivedChunks != frame.chunks.size())
        return;

    std::vector<std::uint8_t> compressedImage;

    std::size_t compressedSize = 0;
    for (const auto& part : frame.chunks)
        compressedSize += part.size();

    compressedImage.reserve(compressedSize);

    for (const auto& part : frame.chunks)
        compressedImage.insert(
            compressedImage.end(),
            part.begin(),
            part.end()
        );

    // Fast fill with a color
    //auto* pixels = reinterpret_cast<sf::Color*>(
    //    const_cast<std::uint8_t*>(decodedImage.getPixelsPtr())
    //    );
    //std::fill(pixels, pixels + decodedImage.getSize().x * decodedImage.getSize().y, sf::Color::Black);

    if (!decodedImage.loadFromMemory(
            compressedImage.data(),
            compressedImage.size()))
    {
     /*   std::cout << "AudioClient: JPEG decompression failed for frame "
                  << frameID << '\n';*/
        receivedFrames.erase(frameID);
        return;
    }
   // decodedImage.saveToFile("recon.jpg");

    const sf::Vector2u decodedSize = decodedImage.getSize();

    if (decodedSize.x != frame.width || decodedSize.y != frame.height)
    {
        //std::cout << "AudioClient: decoded dimensions do not match metadata\n";
        receivedFrames.erase(frameID);
        return;
    }

    {
        std::lock_guard<std::mutex> lock(imageMutex);
        latestScreenImage = std::move(decodedImage);
    }

    //std::cout << "Successfully received and decompressed frame "
    //          << frameID << " (" << compressedSize
    //          << " compressed bytes, " << decodedSize.x
    //          << "x" << decodedSize.y << ")\n";

    receivedFrames.erase(frameID);
}

void AudioClient::discardExpiredFrames()
{
    const auto now = std::chrono::steady_clock::now();

    for (auto it = receivedFrames.begin(); it != receivedFrames.end();)
    {
        // If no packet has arrived for a frame for one second, it is incomplete.
        if (now - it->second.lastPacketAt > std::chrono::seconds(1))
        {
            std::cout << "Discarding incomplete screen frame "
                      << it->first << '\n';
            it = receivedFrames.erase(it);
        }
        else
        {
            ++it;
        }
    }
}
