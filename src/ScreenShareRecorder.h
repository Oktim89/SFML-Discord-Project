#pragma once

#include <SFML/Graphics/Image.hpp>

#include <cstdint>
#include <mutex>
#include <queue>
#include <vector>

class ScreenShareRecorder
{
public:
    struct ScreenChunk
    {
        std::uint32_t frameID;
        std::uint32_t chunkIndex;
        std::uint32_t totalChunks;
        std::uint32_t width;
        std::uint32_t height;
        std::vector<std::uint8_t> data;
    };

    bool setScreen(const sf::Image& image);
    void onProcessSamples();
    bool getNextChunk(ScreenChunk& chunk);

private:
    struct QueuedFrame
    {
        std::uint32_t frameID = 0;
        std::uint32_t width = 0;
            std::uint32_t height = 0;
        std::vector<std::uint8_t> data;
    };

    static constexpr std::size_t MAX_CHUNK_SIZE = 1100;

    std::queue<QueuedFrame> m_frameQueue;
    std::mutex m_mutex;

    QueuedFrame m_currentFrame{};
    std::size_t m_currentChunkIndex = 0;


    sf::Image m_screen;
    std::queue<QueuedFrame> m_frames;
    std::uint32_t m_nextFrameID = 0;

  
    std::size_t m_currentOffset = 0;
    std::uint32_t m_currentFrameID = 0;
    bool m_hasCurrentFrame = false;
};
