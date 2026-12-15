#include "Server.h"

Server::Server(std::shared_ptr<Board> _board) :board(_board) {


}




void Server::init() {


	if (listener == nullptr) {
		listener = std::make_unique < sf::TcpListener>();
	}
	if (listener->listen(port) != sf::Socket::Status::Done) {
		std::cout << "Couldnt bind listener to port " << port;
	}
}



void Server::run(bool &connected){
	std::thread input_thread([&] {input(); });
	input_thread.detach();
	while (running) {
		std::cout << "Status: " << connected << std::endl;
		sf::TcpSocket& c_sock = *connecetions.emplace_back(std::make_unique<sf::TcpSocket>());
		if (listener->accept(c_sock) != sf::Socket::Status::Done) {
			connecetions.pop_back();
			std::cout << "Connections failed on server side" << std::endl;
			continue;
		}
	std::cout << "Client connected @ " << c_sock.getRemotePort() << std::endl;
	connected = true;

	workers.emplace_back([&] {
		listen(c_sock);
		std::cout << "Disconnect detected" << std::endl;
		std::lock_guard<std::mutex> lck(mutex);
		for (int i = 0; i < connecetions.size(); i++) {
			if (connecetions[i]->getRemotePort() == c_sock.getRemotePort()) {
				connecetions.erase(std::next(connecetions.begin(), i));
				break;
			}
		}
		});
	
	}

	
	
	
}

void Server::input() {
	while (running) {
		std::string str;
		std::getline(std::cin, str);
		std::cin.clear();
		sf::Packet packet = PacketUtil::packData(str);
		std::lock_guard<std::mutex>lck(mutex);
		for (std::unique_ptr<sf::TcpSocket>& connection : connecetions) {
			connection->send(packet);
		}
	}
	
}

void Server::listen(sf::TcpSocket& c_socket) {

	bool continue_recieveing = true;

	sf::Packet packet;
	std::string str;
	sf::Vector2f og;
	sf::Vector2f destination;

	while (continue_recieveing) {

		sf::Socket::Status status = c_socket.receive(packet);

		if (status == sf::Socket::Status::Disconnected) {

			continue_recieveing = false;
			std::cout << "Disconnected" << std::endl;

		}
		PacketUtil::unpackData(packet, str, og, destination);
		if (str.length() > 0)
		{
			relay(str, c_socket);
			std::cout << str << std::endl;

		}
		if (og.x >= 0 && destination.x >= 0) {

			std::lock_guard<std::mutex> lck(board_mutex);
			board->moveByCoords(og, destination);

		}
		
	}
	c_socket.disconnect();
}

void Server::relay(std::string buffer, sf::TcpSocket& c_socket) {
	char* message = reinterpret_cast<char*>(buffer.data());

	std::lock_guard<std::mutex> lck(mutex);
	for (std::unique_ptr<sf::TcpSocket>& connection : connecetions) {
		if (connection->getRemotePort() != c_socket.getRemotePort()) {
			std::cout << "sending messages to other clients" << std::endl;
			connection->send(message, buffer.size());
		}
	}
}

void Server::send_move(sf::Packet& packet) {
	for (std::unique_ptr<sf::TcpSocket>& connection : connecetions) {
		connection->send(packet);
	}
	
}


