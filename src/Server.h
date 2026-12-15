#pragma once
#include <SFML/Network.hpp>
#include <thread>
#include <vector>
#include "PacketUtil.h"
#include <iostream>
#include<mutex>
#include <memory>
#include "Board.h"
class Server
{
public:
	Server(std::shared_ptr<Board> _board);
	void init();
	void run(bool &connected);
	void listen(sf::TcpSocket& c_socket);
	void relay(std::string buffer, sf::TcpSocket& c_socket);
	void send_move(sf::Packet& packet);
	void send(std::string buffer, sf::TcpSocket& c_socket);

	void input();
	


private:
	std::shared_ptr<Board> board;
	std::vector<std::thread> workers;
	std::vector<std::unique_ptr<sf::TcpSocket>>connecetions;

	std::unique_ptr<sf::TcpListener> listener;
	int port = 53000;
	bool running = true;
	std::mutex mutex;
	std::mutex board_mutex;
};
