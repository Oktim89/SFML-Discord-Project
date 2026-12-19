#include "Game.h"
#include "Tile.h"

#include <iostream>

Game::Game(sf::RenderWindow& game_window)
    : window(game_window)
{
}

Game::~Game()
{
}

bool Game::init()
{
    sf::Vector2i window_pos = window.getPosition();
    window_pos.x -= 1350 / 2;
    window.setPosition(window_pos);
    board = std::make_shared<Board>(window);
    board->init();

    host_text.setString("Host Game");
    host_text.setCharacterSize(50);
    host_text.setPosition({ 900.f, 300.f });

    join_text.setString("Join Game");
    join_text.setCharacterSize(50);
    join_text.setPosition({ 900.f, 400.f });

    screenshare_text.setString("Screen share \n text only works on client side \nlike the mic for now");
    screenshare_text.setCharacterSize(30);
    screenshare_text.setPosition({ 900.f, 500.f });

    recorder.start();
    return true;
}

void Game::update(float dt)
{
    if (connected && !as_started)
    {
        as = std::make_unique<AudioServer>(recorder, screen_recoder);
        as->init();

        server_thread = std::thread([this] { as->input(); });
        server_thread.detach();

        as_started = true;
        screenCaptureTimer = 0.1f; // Capture the first frame immediately.
    }

    // Capture at approximately 10 frames per second.
    // Capture and JPEG encoding happen on the game thread; network sending
    // happens on the AudioServer thread.
    if (as_started)
    {
        screenCaptureTimer += dt;

        if (screenCaptureTimer >= 0.05f)
        {
            screenCaptureTimer = 0.f;

            sf::Texture texture(window.getSize());
            texture.update(window);
            sf::Image i;
            i = texture.copyToImage();

            if (screen_recoder.setScreen(i))
                screen_recoder.onProcessSamples();
        }
    }

    std::vector<Move> moves = board->update();

    if (!moves.empty())
    {
        if (server != nullptr)
        {
            sf::Packet packet =
                PacketUtil::packData("", moves.back().og, moves.back().dest);
            server->send_move(packet);
        }
        else if (client != nullptr)
        {
            sf::Packet packet =
                PacketUtil::packData("", moves.back().og, moves.back().dest);
            client->send_move(packet);
        }
    }
}

void Game::render()
{
    window.draw(host_text);
    window.draw(join_text);
    window.draw(screenshare_text);
    board->render();
}

void Game::mouseButtonPressed(const sf::Event::MouseButtonPressed* event)
{
    const sf::Vector2f mousePos = window.mapPixelToCoords(event->position);

    if (gs == MENU)
    {
        if (host_text.getGlobalBounds().contains(mousePos))
        {
            gs = PLAY;
            std::cout << "Creating server\n";

            server = std::make_unique<Server>(board);
            server->init();

            tcp_server_thread = std::thread([this] {
                server->run(connected);
            });
            tcp_server_thread.detach();
            host = true;
        }
        else if (join_text.getGlobalBounds().contains(mousePos))
        {
            gs = PLAY;
            std::cout << "Attempting to connect to Server\n";

            client = std::make_unique<Client>(board);
            client->connect();

            tcp_client_thread = std::thread([this] {
                client->run();
            });
            tcp_client_thread.detach();

            ac = std::make_unique<AudioClient>();
            ac->connect();

            client_thread = std::thread([this] {
                ac->run();
            });
            client_thread.detach();
            host = false;
            client_bool = true;
        }
        else if (screenshare_text.getGlobalBounds().contains(mousePos)) {
            client_bool = true;
            std::cout << "Clicked o text" << std::endl;
        }
    }

    board->mouseButtonPressed(event);
}

void Game::mouseButtonReleased(const sf::Event::MouseButtonReleased* event)
{
    board->mouseButtonReleased(event);
}

void Game::keyPressed(const sf::Event::KeyPressed* event)
{
    if (event->scancode == sf::Keyboard::Scancode::W && as)
        as->recordingFinished = false;
}

void Game::keyReleased(const sf::Event::KeyReleased* event)
{
    if (event->scancode == sf::Keyboard::Scancode::W && as)
    {
        recorder.stop();
        as->recordingFinished = true;
    }
}

void Game::mouseMoved(const sf::Event::MouseMoved* event)
{
    board->mouseMoved(event);
}

void Game::renderScreenShare(sf::RenderWindow& target)
{
    /*rect.setFillColor(sf::Color::Red);
    rect.setSize({ 500.f, 500.f });
    rect.setPosition({ 300.f, 300.f });
    target.draw(rect);*/
    if (host) {
       
        target.close();
        return;
    }
    if (!client_bool) {
        return;
    }
    sf::Image image;
    bool newFrameAvailable = false;

    {
        std::lock_guard<std::mutex> lock(ac->imageMutex);

        if (ac->latestFrameID != lastDisplayedFrameID)
        {
            image = ac->decodedImage;
            lastDisplayedFrameID = ac->latestFrameID;
            newFrameAvailable = true;
            std::cout << "Displaying frame: " << lastDisplayedFrameID << '\n';
        }
    }

    if (newFrameAvailable)
    {
        if (screenTexture.loadFromImage(image))
        {
            screenSprite = std::make_unique<sf::Sprite>(screenTexture);
        }
    }

    if (screenSprite)
    {
        target.draw(*screenSprite);
    }
}
