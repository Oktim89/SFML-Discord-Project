#pragma once
#include <SFML/Network.hpp>
#include <thread>
#include <vector>
#include <iostream>
#include<mutex>
#include <memory>
#include <SFML/Graphics.hpp>
#include "ScreenShareRecorder.h"
class ScreenShareServer
{
public:
	ScreenShareServer(ScreenShareRecorder& m_recorder);
	~ScreenShareServer();
	void init();
	void listen(sf::TcpSocket& u_socket);
	void relay(std::string buffer, sf::TcpSocket& u_socket);


	void input();
private:
	struct ScreenChunk
	{
		std::uint32_t frameID;
		std::uint32_t chunkIndex;
		std::uint32_t totalChunks;

		std::vector<std::uint8_t> data;


	};
	enum class PacketType : std::uint8_t {
		AUDIO = 0,
		END = 1,
		ScreenShare = 2,
		ScreenShareEnd= 3
	};
	sf::UdpSocket u_socket;
	bool running = true;

	friend sf::Packet& operator<<(sf::Packet& packet, const PacketType& type)
	{
		return packet << static_cast<std::uint8_t>(type);
	}

	friend sf::Packet& operator>>(sf::Packet& packet, PacketType& type)
	{
		std::uint8_t value;
		packet >> value;
		type = static_cast<PacketType>(value);
		return packet;
	}
	ScreenShareRecorder& recorder;
};
