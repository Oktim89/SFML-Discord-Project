#pragma once

#include <SFML/Graphics.hpp>

#include "Board.h"
#include "Server.h"
#include "Client.h"
#include "AudioStreamRecorder.h"
#include "AudioServer.h"
#include "AudioClient.h"
#include "ScreenShareRecorder.h"
#include "Move.h"

#include <memory>
#include <thread>
#include <vector>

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
    void renderScreenShare(sf::RenderWindow& window);

    enum GameState { MENU, PLAY, PAUSE };

    GameState gs = MENU;
    bool screen_share = false;

    AudioStreamRecorder recorder;
    ScreenShareRecorder screen_recoder;

private:
    sf::RenderWindow& window;
    sf::Font font{ "../Data/Fonts/OpenSans-Bold.ttf" };
    sf::Text host_text{ font };
    sf::Text join_text{ font };
    sf::Text screenshare_text{ font };

    std::shared_ptr<Board> board;
    std::unique_ptr<Server> server;
    std::unique_ptr<Client> client;

    std::thread server_thread;
    std::thread client_thread;
    std::thread tcp_server_thread;
    std::thread tcp_client_thread;

    bool connected = false;
    bool as_started = false;
    float screenCaptureTimer = 0.f;

    std::unique_ptr<AudioClient> ac;
    std::unique_ptr<AudioServer> as;

    sf::Image image;
    sf::RectangleShape rect;
    sf::Texture screenTexture;
    std::unique_ptr<sf::Sprite> screenSprite;
    bool client_bool = false;
    bool host = false;
    std::uint32_t lastDisplayedFrameID = UINT32_MAX;
};
