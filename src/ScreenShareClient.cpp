#include "ScreenShareClient.h"
#include "ScreenShareRecorder.h"


void ScreenShareClient::connect() {
	
	//if (socket == nullptr) { socket = std::make_unique<sf::UdpSocket>(); }
	

	if (socket.bind(53004) != sf::Socket::Status::Done)
	{
		std::cout << "Client couldnt bind to port" << std::endl;
	}
	else {
		std::cout << " Screen share client: We binded" << std::endl;
		std::cout << socket.getLocalPort() << std::endl;
	}
    socket.setBlocking(true);


	

}

void ScreenShareClient::run()
{
    while(running){
        sf::Packet packet;
       // std::cout << "We in screen share client run" << std::endl;
        if (socket.receive(packet, server_sender, r_port)
            != sf::Socket::Status::Done)
        {
            std::cout << "We cant recieve anything in client screen share" <<std::endl;
            return;
        }

        ScreenShareRecorder::ScreenChunk chunk;

        // Extract the metadata
        if (!(packet >> chunk.frameID
            >> chunk.chunkIndex
            >> chunk.totalChunks
            >> chunk.width
            >> chunk.height))
        {
            std::cout << "Invalid packet header\n";
            continue;
        }

        // Validate the metadata
        if (chunk.totalChunks == 0 ||
            chunk.totalChunks > 10000 ||
            chunk.chunkIndex >= chunk.totalChunks)
        {
            std::cout << "Inavlid meta data" << std::endl;
            return;
        }

        // Find where the actual pixel data begins
        const std::size_t dataOffset = packet.getReadPosition();
        const std::size_t packetSize = packet.getDataSize();

        if (dataOffset >= packetSize) {
            std::cout << "Offset is greater than packetSize" << std::endl;
            return;
        }


        const auto* data = static_cast<const std::uint8_t*>(
            packet.getData()
            );

        // Copy the raw pixel data into this chunk
        chunk.data.assign(
            data + dataOffset,
            data + packetSize
        );

        // Find or create the frame this chunk belongs to
        ReceivedFrame& frame = m_receivedFrames[chunk.frameID];

        // Initialise storage for this frame
        if (frame.chunks.empty())
        {
            frame.chunks.resize(chunk.totalChunks);
        }

        // Make sure the frame metadata is consistent
        if (frame.chunks.size() != chunk.totalChunks)
        {
            m_receivedFrames.erase(chunk.frameID);
            std::cout << "making sure data is consitent" << std::endl;
            continue;
        }

        // Ignore duplicate packets
        if (!frame.chunks[chunk.chunkIndex].empty()) {
            std::cout << "Ignoring dupilacte packets" << std::endl;
            continue;
        }
          

        // Store the chunk in its correct position
        frame.chunks[chunk.chunkIndex] = std::move(chunk.data);
        frame.receivedChunks++;

        // Have we received the entire frame?
        if (frame.receivedChunks == frame.chunks.size())
        {
            std::vector<std::uint8_t> completeFrame;

            // Calculate total frame size
            std::size_t totalSize = 0;

            for (const auto& part : frame.chunks)
            {
                totalSize += part.size();
                std::cout << "Total size: " << totalSize << std::endl;
            }

            completeFrame.reserve(totalSize);

            // Reassemble in the correct order
            for (const auto& part : frame.chunks)
            {
                completeFrame.insert(
                    completeFrame.end(),
                    part.begin(),
                    part.end()
                );
            }

            std::cout << "Successfully reconstructed frame "
                << chunk.frameID
                << " (" << completeFrame.size() << " bytes)\n";


         
            std::size_t expectedSize =
                static_cast<std::size_t>(chunk.width) *
                chunk.height * 4;

            if (completeFrame.size() != expectedSize) {
                std::cout << "Incorrect reconstructed frame size\n";
                m_receivedFrames.erase(chunk.frameID);
                continue;
            }

            sf::Image image(
                sf::Vector2u(chunk.width, chunk.height),
                completeFrame.data()
            );

            std::cout << "Image width: " << image.getSize().x
                << " height: " << image.getSize().y << '\n';
            std::cout << "Client X: " << image.getSize().x << "Client Y: " << image.getSize().y << std::endl;
            m_receivedFrames.erase(chunk.frameID);
        }
    }
  
}