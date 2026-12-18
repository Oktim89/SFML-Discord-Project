
#pragma once

#include <SFML/Graphics.hpp>
#include "Board.h"
#include "Server.h"
#include "Client.h"

#include "AudioStreamRecorder.h"
#include "AudioServer.h"
#include "AudioClient.h"

#include "ScreenShareServer.h"
#include "ScreenShareClient.h"
#include"ScreenShareRecorder.h"
#include "Move.h"

#include<vector>

class Game
{
public:
	Game(sf::RenderWindow& window);
	~Game();
	bool init();
	void update(float dt);
	void render();
	void mouseButtonPressed(const sf::Event::MouseButtonPressed* event);
	void mouseButtonReleased(const sf::Event::MouseButtonReleased* event);
	void keyPressed(const sf::Event::KeyPressed* event);
	void keyReleased(const sf::Event::KeyReleased* event);
	void mouseMoved(const sf::Event::MouseMoved* event);
	void renderScreenShare(sf::RenderWindow& w);

	enum GameState
	{
		MENU,
		PLAY,
		PAUSE


	};
	GameState gs = MENU;
	bool screen_share = false;
	AudioStreamRecorder recorder;
	ScreenShareRecorder screen_recoder;
private:
	sf::RenderWindow& window;
	sf::Font font{ "../Data/Fonts/OpenSans-Bold.ttf" };
	sf::Text host_text{ font };
	sf::Text join_text{ font };
	sf::Text send_text{ font };
	sf::RenderWindow screenSharewindow;
	std::shared_ptr<Board> board;
	std::unique_ptr<Server> server;
	std::unique_ptr<Client> client;
	std::thread server_thread;
	std::thread client_thread;
	bool connected = false;
	bool as_started = false;
	std::thread tcp_server_thread;
	std::thread tcp_client_thread;
	

	std::unique_ptr<AudioClient> ac;
	std::unique_ptr<AudioServer> as;

	std::unique_ptr<ScreenShareServer> screen_server;
	std::unique_ptr<ScreenShareClient> screen_client;
	std::thread screen_server_thread;
	std::thread screen_client_thread;
	sf::Image image;
	std::vector<std::array<sf::Vertex, 4>> onScreen;
	sf::RectangleShape rect;

};

