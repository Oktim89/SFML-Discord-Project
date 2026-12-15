#pragma once
#include <SFML/Network.hpp>
#include <thread>
#include <vector>
#include <iostream>
#include<mutex>
#include <memory>
class PacketUtil
{
public:
	static sf::Packet packData(std::string _string, sf::Vector2f _og, sf::Vector2f _destination) ;
	static void unpackData(sf::Packet _packet, std::string& _string, sf::Vector2f& _og, sf::Vector2f& _destination);
	static sf::Packet packData(std::string _string);
	static void unpackData(sf::Packet _packet, std::string& _string);
};
