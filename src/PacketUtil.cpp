#include "PacketUtil.h"


sf::Packet PacketUtil::packData(std::string _string, sf::Vector2f _og, sf::Vector2f _destination) {
	sf::Packet packet;
	packet << _string << _og.x << _og.y << _destination.x << _destination.y;
	return packet;

}

void PacketUtil::unpackData(sf::Packet _packet, std::string& _string, sf::Vector2f& _og, sf::Vector2f& _destination) {
	_packet >> _string >> _og.x >> _og.y >> _destination.x >> _destination.y;
	

}

sf::Packet PacketUtil::packData(std::string _string) {
	sf::Packet packet;
	packet << _string;
	return packet;

}

void PacketUtil::unpackData(sf::Packet _packet, std::string& _string) {
	_packet >> _string;

}