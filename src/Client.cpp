#include "Client.h"

Client::Client(std::shared_ptr<Board> _board) :board(_board)
{
}

void Client::connect() {

	
	if (socket == nullptr) {

		socket = std::make_unique<sf::TcpSocket>();
	}
	//127.0.0.1
	if (socket->connect(*sf::IpAddress::fromString("127.0.0.1"), 53000) == sf::Socket::Status::Done) {
		std::cout << "You're connected!" << std::endl;
		connected = true;
	}
	else {
		std::cout << "failed to connect to  127.0.0.1::53000" << std::endl;
	}
}

void Client::input() {

	while (running) {
		std::string str;
		std::getline(std::cin, str);
		std::cin.clear();
		sf::Packet packet = PacketUtil::packData(str,sf::Vector2f(0,0),sf::Vector2f(0,0));

		if (connected) {
			
			socket->send(packet);
		}
	}
	
}

void Client::run() {

	running = true;
	std::thread input_thread([&] {input(); });
	input_thread.detach();

	while (running) {

		char static_buffer[1028];
		sf::Packet packet;
		while (connected) {
			std::size_t received;
			sf::Socket::Status status = socket->receive(packet);
			if (status == sf::Socket::Status::Disconnected) {
				connected = false;
				std::cout << "Clean Disconnection" << std::endl;
				socket->disconnect();
				break;
			}
			else {
				
				std::string str;
				sf::Vector2f og;
				sf::Vector2f destination;

				PacketUtil::unpackData(packet, str,og, destination);
				if (str.length() > 0) {
					std::cout << str << std::endl;
				}
				
				if (og.x >= 0 && destination.x >= 0) {

					std::lock_guard<std::mutex> lck(board_mutex);
					board->moveByCoords(og, destination);

				}
				
			}
		}
	}
}

void Client::send_move(sf::Packet& packet) {
	

	if (connected) {

		socket->send(packet);
	}

}
