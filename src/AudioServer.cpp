#include "AudioServer.h"

#include <SFML/System/Sleep.hpp>

AudioServer::AudioServer(AudioStreamRecorder& audioRecorderRef,
                         ScreenShareRecorder& screenRecorderRef)
    : audioRecorder(audioRecorderRef),
      screenRecorder(screenRecorderRef)
{
}

void AudioServer::init()
{
    if (socket.bind(53000) != sf::Socket::Status::Done)
        std::cout << "AudioServer: failed to bind UDP port 53000\n";
    else
        std::cout << "AudioServer bound to UDP port 53000\n";
}

void AudioServer::input()
{
    std::cout << "Audio and screen server running\n";

    bool audioEndSent = false;

    while (running)
    {
        bool sentSomething = false;

        // Send audio when a chunk is available.
        std::vector<std::int16_t> audioChunk;

        if (audioRecorder.getNextChunk(audioChunk))
        {
            sf::Packet packet;
            packet << PacketType::AUDIO;

            for (const std::int16_t sample : audioChunk)
                packet << sample;

            if (socket.send(packet, sf::IpAddress::Broadcast, 53001)
                != sf::Socket::Status::Done)
            {
                std::cout << "AudioServer: failed to send audio packet\n";
            }

            sentSomething = true;
        }
        else if (recordingFinished && !audioEndSent)
        {
            sf::Packet packet;
            packet << PacketType::END;

            if (socket.send(packet, sf::IpAddress::Broadcast, 53001)
                != sf::Socket::Status::Done)
            {
                std::cout << "AudioServer: failed to send audio END packet\n";
            }

            audioEndSent = true;
            sentSomething = true;
        }

        // Send one screen chunk per pass, sharing the same UDP socket.
      // Send a small batch of screen chunks

        constexpr int CHUNKS_PER_BATCH = 8;

        for (int i = 0; i < CHUNKS_PER_BATCH; ++i)
        {
            ScreenShareRecorder::ScreenChunk chunk;

            if (!screenRecorder.getNextChunk(chunk))
                break;

            sf::Packet packet;

            packet << PacketType::SCREEN_SHARE;
            packet << chunk.frameID;
            packet << chunk.chunkIndex;
            packet << chunk.totalChunks;
            packet << chunk.width;
            packet << chunk.height;

            packet.append(
                chunk.data.data(),
                chunk.data.size()
            );
            std::cout << "Sending frame: " << chunk.frameID << '\n';
            if (socket.send(
                packet,
                sf::IpAddress::LocalHost,
                53001
            ) != sf::Socket::Status::Done)
            {
                std::cout << "Failed to send screen packet\n";
                break;
            }
        }

        sf::sleep(sf::milliseconds(1));


    

        if (!sentSomething)
            sf::sleep(sf::milliseconds(1));
    }
}
