#include "ScreenShareServer.h"

ScreenShareServer::ScreenShareServer(ScreenShareRecorder& m_recorder):recorder(m_recorder)
{
}

ScreenShareServer::~ScreenShareServer()
{
}

void ScreenShareServer::init() {
	if (u_socket.bind(53003) != sf::Socket::Status::Done) {
		std::cout << "Error in screen share server";
	}
	
}

void ScreenShareServer::input() {
	
	while (running) {
		ScreenShareRecorder::ScreenChunk chunk; 


		if (recorder.getNextChunk(chunk))
		{
			std::uint32_t width;
			std::uint32_t height;
		
			sf::Packet packet;
			packet << PacketType::ScreenShare;
			packet << chunk.frameID;
			packet << chunk.chunkIndex;
			packet << chunk.totalChunks;
			packet << chunk.width;
			packet << chunk.height;
			packet.append(chunk.data.data(), chunk.data.size());
			//std::cout << "go the samples" << std::endl;

			if (u_socket.send(packet, sf::IpAddress::Broadcast, 53004)
				!= sf::Socket::Status::Done)
			{
				std::cout << "Failed to send audio packet" << std::endl;
				running = false;
				break;
			}
		

			//std::cout << "Sent " << chunk.totalChunks << " samples" << std::endl;
		}
		else {
			sf::sleep(sf::milliseconds(1));
			continue;
		}
		
		
	}
}