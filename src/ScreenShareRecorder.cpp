#include "ScreenShareRecorder.h"
#include<chrono>
#include <algorithm>
#include <iostream>
#include <utility>

bool ScreenShareRecorder::setScreen(const sf::Image& image)
{
    const sf::Vector2u size = image.getSize();

    if (size.x == 0 || size.y == 0)
    {
        std::cout << "ScreenShareRecorder: received an empty image\n";
        return false;
    }
    std::cout << "Capturing screen...\n";
    std::lock_guard<std::mutex> lock(m_mutex);
    m_screen = image;
    return true;
}

void ScreenShareRecorder::onProcessSamples()
{
    std::lock_guard<std::mutex> lock(m_mutex);
  
 
    const sf::Vector2u size = m_screen.getSize();
    if (size.x == 0 || size.y == 0)
        return;
    //auto start = std::chrono::steady_clock::now();

    const auto encoded = m_screen.saveToMemory("jpg");

    //auto end = std::chrono::steady_clock::now();
    //auto elapsed =
    //    std::chrono::duration_cast<std::chrono::milliseconds>(
    //        end - start
    //    ).count();

   /* std::cout << "JPEG compression took: "
        << elapsed << " ms\n";*/
    // Encode the whole image first. Do not compress individual UDP chunks.
    

    if (!encoded || encoded->empty())
    {
        std::cout << "ScreenShareRecorder: JPEG compression failed\n";
        return;
    }

    QueuedFrame frame;
    frame.frameID = m_nextFrameID++;
    frame.data = *encoded;
    frame.width = size.x;
    frame.height = size.y;
    

  /*  std::cout << "Queueing frame ID: " << frame.frameID
        << " | Size: " << frame.data.size() << '\n';
    std::cout << "Compressed size: "
        << encoded->size() / 1024
        << " KB\n";*/

   /* std::cout << "Screen frame compressed: "
              << (static_cast<std::size_t>(size.x) * size.y * 4)
              << " raw bytes -> "
              << frame.compressedData.size()
              << " JPEG bytes\n";*/

    // Avoid building up a queue of old screenshots if transmission falls behind.
    while (m_frameQueue.size() >= 2)
        m_frameQueue.pop();

    m_frameQueue.push(std::move(frame));
   // std::cout << "Queue size: " << m_frameQueue.size() << '\n';
}


bool ScreenShareRecorder::getNextChunk(ScreenChunk& chunk)
{
    // If we've finished the previous frame, get another one.
    if (m_currentFrame.data.empty())
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Nothing new to send.
        if (m_frameQueue.empty())
            return false;

        m_currentFrame = std::move(m_frameQueue.front());
        m_frameQueue.pop();
        m_currentChunkIndex = 0;
    }

    const std::size_t totalChunks =
        (m_currentFrame.data.size() + MAX_CHUNK_SIZE - 1)
        / MAX_CHUNK_SIZE;

    const std::size_t offset =
        m_currentChunkIndex * MAX_CHUNK_SIZE;

    const std::size_t chunkSize =
        std::min(
            MAX_CHUNK_SIZE,
            m_currentFrame.data.size() - offset
        );

    chunk.frameID = m_currentFrame.frameID;
   // std::cout << "Assigned chunk: " << chunk.frameID << '\n';
    chunk.chunkIndex = static_cast<std::uint32_t>(m_currentChunkIndex);
    chunk.totalChunks = static_cast<std::uint32_t>(totalChunks);

    chunk.width = m_currentFrame.width;
    chunk.height = m_currentFrame.height;

    chunk.data.assign(
        m_currentFrame.data.begin() + offset,
        m_currentFrame.data.begin() + offset + chunkSize
    );

    ++m_currentChunkIndex;

    // All chunks of this frame have now been handed to the sender.
    if (m_currentChunkIndex >= totalChunks)
    {
        m_currentFrame.data.clear();
        m_currentChunkIndex = 0;
    }

    return true;
}
