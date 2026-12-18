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

    board = std::make_shared<Board>(window);
    board->init();




















    host_text.setString("Host Game");
    host_text.setCharacterSize(50);
    host_text.setPosition({ 900.f,300.f });
    recorder.start();


    join_text.setString("Join Game");
    join_text.setCharacterSize(50);
    join_text.setPosition({ 900.f,400.f });

    send_text.setString("Send");
    send_text.setCharacterSize(50);
    send_text.setPosition({ 900.f,500.f });
    return true;
}

void Game::update(float dt)
{
    if (connected && !as_started) {
        as = std::make_unique<AudioServer>(recorder,screen_recoder);
        as->init();
        server_thread = std::thread([&] {   as->input(); });
        server_thread.detach();


       

       
        as_started = true;
        sf::Texture texture(window.getSize());
        texture.update(window);
        image = texture.copyToImage();
        image.saveToFile("og.png");
        // std::cout << "X " << image.getSize().x << std::endl;
        // std::cout << "Y " << image.getSize().y << std::endl;
        screen_recoder.setScreen(image);
        screen_recoder.onProcessSamples();
    }
    if (as_started) {
        //std::cout << "Screen Recording started" << std::endl;
        
    }
    std::vector<Move> moves = board->update();
    if (!moves.empty()) {

        if (server != nullptr) {
            sf::Packet packet = PacketUtil::packData("", moves.back().og, moves.back().dest);
            server->send_move(packet);
        }
        else if (client != nullptr) {
            sf::Packet packet = PacketUtil::packData("", moves.back().og, moves.back().dest);
            client->send_move(packet);
        }
    }
}

void Game::render()
{



    window.draw(host_text);
    window.draw(join_text);

    board->render();
  
    


}

void Game::mouseButtonPressed(const sf::Event::MouseButtonPressed* event)
{

    const sf::Vector2f mousePos =
        window.mapPixelToCoords(event->position);
    if (gs == MENU) {
        if (host_text.getGlobalBounds().contains(mousePos))
        {
            gs = PLAY;
            std::cout << "Creating server" << std::endl;
            server = std::make_unique<Server>(board);

            server->init();

            tcp_server_thread = std::thread([&] { server->run(connected); });
            tcp_server_thread.detach();



        }
        else if (join_text.getGlobalBounds().contains(mousePos)) {
            gs = PLAY;


            std::cout << "Attempting to connect to Server" << std::endl;
            client = std::make_unique<Client>(board);
            client->connect();

            tcp_client_thread = std::thread([&] { client->run(); });

            tcp_client_thread.detach();


            ac = std::make_unique<AudioClient>();
            ac->connect();
            client_thread = std::thread([&] { ac->run(); });
            client_thread.detach();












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

    if (event->scancode == sf::Keyboard::Scancode::W)
    {

        as->recordingFinished = false;
    }
}

void Game::keyReleased(const sf::Event::KeyReleased* event)
{
    if (event->scancode == sf::Keyboard::Scancode::W)
    {
        recorder.stop();
        as->recordingFinished = true;
    }

}

void Game::mouseMoved(const sf::Event::MouseMoved* event)
{
    board->mouseMoved(event);
}

void Game::renderScreenShare(sf::RenderWindow& w)
{

     rect.setFillColor(sf::Color::Red);
     rect.setSize({ 500,500 });
     rect.setPosition({ 300,300 });
     w.draw(rect);
    

}



