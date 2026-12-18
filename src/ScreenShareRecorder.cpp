#include "ScreenShareRecorder.h"


bool ScreenShareRecorder::getNextChunk(ScreenChunk& chunk)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Get another frame if necessary
    if (!m_hasCurrentFrame)
    {
        if (m_samples.empty())
            return false;

        m_currentFrame = std::move(m_samples.front());
        m_samples.pop();

        m_currentOffset = 0;

        if (m_currentFrame.empty())
            return false;

        ++m_currentFrameID;
        m_hasCurrentFrame = true;
    }

    // Calculate total chunks for this frame
    std::size_t totalChunks =
        (m_currentFrame.size() + MAX_CHUNK_SIZE - 1)
        / MAX_CHUNK_SIZE;

    // Calculate current chunk size
    std::size_t remaining =
        m_currentFrame.size() - m_currentOffset;

    std::size_t chunkSize =
        std::min(remaining, MAX_CHUNK_SIZE);

    // Set chunk metadata
    chunk.frameID = m_currentFrameID;

    chunk.chunkIndex =
        static_cast<std::uint32_t>(m_currentOffset / MAX_CHUNK_SIZE);

    chunk.totalChunks =
        static_cast<std::uint32_t>(totalChunks);

    // Copy pixel data into chunk
    chunk.data.assign(
        m_currentFrame.begin() + m_currentOffset,
        m_currentFrame.begin() + m_currentOffset + chunkSize
    );
    chunk.width = screen.getSize().x;
    chunk.height = screen.getSize().y;
    // Move offset forward
    m_currentOffset += chunkSize;

    // Finished sending this frame
    if (m_currentOffset >= m_currentFrame.size())
    {
        m_currentFrame.clear();
        m_currentOffset = 0;
        m_hasCurrentFrame = false;
    }

    return true;
}



bool ScreenShareRecorder::setScreen(sf::Image& _screen)
{
    if (_screen.getSize().x == 0 || _screen.getSize().y == 0)
    {
        std::cout << "Couldn't copy the contents" << std::endl;
        return false;
    }

    std::lock_guard<std::mutex> lock(m_mutex);

    screen = _screen;

    return true;
}


void ScreenShareRecorder::onProcessSamples()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (screen.getSize().x == 0 || screen.getSize().y == 0)
        return;

    const std::uint8_t* pixels = screen.getPixelsPtr();

    if (!pixels)
        return;

    std::size_t size =
        static_cast<std::size_t>(screen.getSize().x) *
        screen.getSize().y * 4;

    // Copy the complete screen frame into the queue
    std::vector<std::uint8_t> frame(pixels, pixels + size);

    m_samples.push(std::move(frame));
}