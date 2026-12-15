#pragma once
#include <SFML/Network.hpp>
#include <atomic>
#include<iostream>
#include <thread>
#include "PacketUtil.h"
#include "Board.h"
class Client
{
public:
	Client(std::shared_ptr<Board> _board);
	void connect();
	void input();
	void run();
	void send_move(sf::Packet& packet);
	sf::Packet packData(std::string _string, sf::Vector2f _og, sf::Vector2f _destination);
	sf::Packet unpackData(sf::Packet _packet, std::string& _string, sf::Vector2f& _og, sf::Vector2f& _destination);
	void listen();
	void init();
	std::atomic<bool> running = false;
	std::atomic<bool> connected = false;
	std::shared_ptr<Board> board;
private:
	std::unique_ptr<sf::TcpSocket> socket;
	std::mutex board_mutex;
	

};
