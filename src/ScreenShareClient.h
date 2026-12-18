#pragma once
#include <SFML/Network.hpp>
#include <atomic>
#include<iostream>
#include <thread>
#include <SFML/Graphics.hpp>
#include <map>
#include <vector>
#include <cstdint>
class ScreenShareClient
{
public:
	struct ReceivedFrame
	{
		std::vector<std::vector<std::uint8_t>> chunks;
		std::size_t receivedChunks = 0;
	};
	void connect();
	void run();
	sf::UdpSocket socket;
	std::atomic<bool> running = true;
	std::atomic<bool> connected = false;

private:
	std::size_t received;
	unsigned short r_port;
	std::optional<sf::IpAddress> server_sender;
	std::unordered_map<std::uint32_t, ReceivedFrame> m_receivedFrames;
};
