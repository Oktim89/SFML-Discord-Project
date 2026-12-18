#include "AudioClient.h"

void AudioClient::connect() {
	recorder.setChannelCount(2);
	if(socket==nullptr){ socket = std::make_unique<sf::UdpSocket>(); }
	if (check_socket == nullptr) { check_socket = std::make_unique<sf::UdpSocket>(); }
	
	if (socket->bind(53001) != sf::Socket::Status::Done)
	{
		std::cout << "Client couldnt bind to port" << std::endl;
	}
	else {
		std::cout << "We binded" << std::endl;
		std::cout << socket->getLocalPort() << std::endl;
	}


	
	socket->setBlocking(true);
  

}



void AudioClient::run()
{
    std::cout << "In Client running state\n";

    while (running)
    {
        sf::Packet packet;

        auto status = socket->receive(packet, sender, r_port);

        // Non-blocking socket: no packet available yet
        if (status == sf::Socket::Status::NotReady)
        {
            std::cout << "Socket receive nada yet\n";
            sf::sleep(sf::milliseconds(1));
            continue;
        }

        if (status != sf::Socket::Status::Done)
        {
            std::cout << "Socket receive error\n";
            continue;
        }

        // Read packet type first
        PacketType type;

        if (!(packet >> type))
        {
            std::cout << "Invalid packet type\n";
            continue;
        }
        

        switch (type)
        {
        case PacketType::AUDIO:
        {
           
            std::vector<std::int16_t> samples;
            std::int16_t sample;

            while (packet >> sample)
            {
                samples.push_back(sample);
            }

            if (!samples.empty())
            {
                play(samples);
            }

            break;
        }

        case PacketType::END:
        {
            recorder.stop();
            std::cout << "Finished audio transmission\n";
            break;
        }

        case PacketType::ScreenShare:
        {
       
            processScreenPacket(packet);
            break;
        }

        default:
        {
            std::cout << "Unknown packet type\n";
            break;
        }
        }
    }
}
void AudioClient::play(const std::vector<std::int16_t>& samples)
{
	buffer.loadFromSamples(
		samples.data(),
		samples.size(),
		2,
		44100,recorder.getChannelMap()
	);

	sound = std::make_unique<sf::Sound>(buffer);
	sound->play();
}

void AudioClient::processScreenPacket(sf::Packet& packet)
{
    constexpr std::size_t CHUNK_SIZE = 1100;
    constexpr std::size_t MAX_MISSING_CHUNKS = 10;
    constexpr std::size_t BYTES_PER_PIXEL = 4;

    ScreenShareRecorder::ScreenChunk chunk;

    // Extract screen metadata
    if (!(packet >> chunk.frameID
        >> chunk.chunkIndex
        >> chunk.totalChunks
        >> chunk.width
        >> chunk.height))
    {
        std::cout << "Invalid screen packet header\n";
        return;
    }

    // Validate metadata
    if (chunk.totalChunks == 0 ||
        chunk.totalChunks > 10000 ||
        chunk.chunkIndex >= chunk.totalChunks ||
        chunk.width == 0 ||
        chunk.height == 0)
    {
        std::cout << "Invalid screen metadata\n";
        return;
    }

    // Locate pixel data
    const std::size_t dataOffset = packet.getReadPosition();
    const std::size_t packetSize = packet.getDataSize();

    if (dataOffset >= packetSize)
    {
        std::cout << "Screen packet contains no pixel data\n";
        return;
    }

    const auto* data =
        static_cast<const std::uint8_t*>(packet.getData());

    chunk.data.assign(data + dataOffset, data + packetSize);

    // Find or create the frame
    ReceivedFrame& frame = m_receivedFrames[chunk.frameID];

    if (frame.chunks.empty())
    {
        frame.chunks.resize(chunk.totalChunks);
        frame.width = chunk.width;
        frame.height = chunk.height;
    }

    // Validate frame metadata
    if (frame.chunks.size() != chunk.totalChunks ||
        frame.width != chunk.width ||
        frame.height != chunk.height)
    {
        m_receivedFrames.erase(chunk.frameID);
        std::cout << "Inconsistent screen frame metadata\n";
        return;
    }

    // Ignore duplicates
    if (!frame.chunks[chunk.chunkIndex].empty())
        return;

    // Store chunk
    frame.chunks[chunk.chunkIndex] = std::move(chunk.data);
    frame.receivedChunks++;

    std::cout << "Frame: " << chunk.frameID
        << " | Received: " << frame.receivedChunks
        << " / " << frame.chunks.size()
        << " | Chunk index: " << chunk.chunkIndex
        << '\n';

    // Wait until the final indexed chunk arrives
    if (chunk.chunkIndex != chunk.totalChunks - 1)
        return;

    // Calculate expected image size
    const std::size_t expectedSize =
        static_cast<std::size_t>(frame.width) *
        frame.height * BYTES_PER_PIXEL;

    // Count missing chunks
    std::size_t missingChunks = 0;

    for (const auto& part : frame.chunks)
    {
        if (part.empty())
            missingChunks++;
    }

    std::cout << "Missing chunks: " << missingChunks << '\n';

    // Too many missing chunks: discard frame
    if (missingChunks > MAX_MISSING_CHUNKS)
    {
        std::cout << "Too many missing chunks. Discarding frame.\n";
        m_receivedFrames.erase(chunk.frameID);
        return;
    }

    // Create full-sized image buffer
    std::vector<std::uint8_t> completeFrame(expectedSize, 0);

    // Copy received chunks into their correct positions
    for (std::size_t i = 0; i < frame.chunks.size(); i++)
    {
        if (frame.chunks[i].empty())
            continue;

        const std::size_t offset = i * CHUNK_SIZE;

        if (offset >= expectedSize)
            continue;

        const std::size_t copySize = std::min(
            frame.chunks[i].size(),
            expectedSize - offset
        );

        std::copy(
            frame.chunks[i].begin(),
            frame.chunks[i].begin() + copySize,
            completeFrame.begin() + offset
        );
    }

    // Interpolate missing chunks
    if (missingChunks > 0)
    {
        std::cout << "Estimating missing pixel data...\n";

        std::size_t i = 0;

        while (i < frame.chunks.size())
        {
            if (!frame.chunks[i].empty())
            {
                i++;
                continue;
            }

            // Find the end of this consecutive missing region
            const std::size_t firstMissing = i;

            while (i < frame.chunks.size() &&
                frame.chunks[i].empty())
            {
                i++;
            }

            const std::size_t lastMissing = i - 1;

            // Convert missing chunk range into pixel positions
            const std::size_t startByte =
                firstMissing * CHUNK_SIZE;

            const std::size_t endByte = std::min(
                (lastMissing + 1) * CHUNK_SIZE,
                expectedSize
            );

            const std::size_t firstPixel =
                startByte / BYTES_PER_PIXEL;

            const std::size_t endPixel =
                endByte / BYTES_PER_PIXEL;

            const std::size_t totalPixels =
                expectedSize / BYTES_PER_PIXEL;

            const bool hasLeft =
                firstPixel > 0;

            const bool hasRight =
                endPixel < totalPixels;

            // Find the nearest available pixels
            const std::size_t leftPixel =
                hasLeft ? firstPixel - 1 : 0;

            const std::size_t rightPixel =
                hasRight ? endPixel : 0;

            // Estimate every pixel in the missing region
            for (std::size_t p = firstPixel; p < endPixel; p++)
            {
                for (std::size_t channel = 0;
                    channel < BYTES_PER_PIXEL;
                    channel++)
                {
                    std::uint8_t estimatedValue = 0;

                    if (hasLeft && hasRight)
                    {
                        const float t =
                            static_cast<float>(p - leftPixel) /
                            static_cast<float>(rightPixel - leftPixel);

                        const std::uint8_t leftValue =
                            completeFrame[
                                leftPixel * BYTES_PER_PIXEL + channel
                            ];

                        const std::uint8_t rightValue =
                            completeFrame[
                                rightPixel * BYTES_PER_PIXEL + channel
                            ];

                        estimatedValue = static_cast<std::uint8_t>(
                            leftValue +
                            (rightValue - leftValue) * t
                            );
                    }
                    else if (hasLeft)
                    {
                        // Missing data at the end: copy left pixel
                        estimatedValue = completeFrame[
                            leftPixel * BYTES_PER_PIXEL + channel
                        ];
                    }
                    else if (hasRight)
                    {
                        // Missing data at the beginning: copy right pixel
                        estimatedValue = completeFrame[
                            rightPixel * BYTES_PER_PIXEL + channel
                        ];
                    }

                    completeFrame[
                        p * BYTES_PER_PIXEL + channel
                    ] = estimatedValue;
                }
            }
        }
    }

    // Reconstruct SFML image
    sf::Image image(
        sf::Vector2u(frame.width, frame.height),
        completeFrame.data()
    );
    image.saveToFile("recon.jpeg");
    std::cout << "Successfully reconstructed frame "
        << chunk.frameID
        << " (" << completeFrame.size() << " bytes)\n";

    std::cout << "Image width: " << image.getSize().x
        << " height: " << image.getSize().y << '\n';

    m_receivedFrames.erase(chunk.frameID);
}

