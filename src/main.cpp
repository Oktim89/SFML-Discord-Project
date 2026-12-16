#include <iostream>
#include <SFML/Graphics.hpp>
#include "Game.h"
#include <windows.h>


std::vector<std::string> openWindows;

BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
    static const DWORD TITLE_SIZE = 1024;
    TCHAR windowTitle[TITLE_SIZE];
    int length = ::GetWindowTextLength(hwnd);

    if (length == 0) return TRUE;
    
    ::GetWindowText(hwnd, windowTitle, length + 1);
    std::string title(windowTitle, length + 1);
    if (title[0] == '@') {
        HWND _hWnd = ::FindWindow(0, TEXT("@Screen_Share"));
        if (_hWnd == NULL) {
            std::cout << "Couldnt find it again" << std::endl;
        }
        else {
            int l= ::GetWindowTextLength(_hWnd);
            std::cout << "L: " << l << std::endl;
        }
    }
    
    if (!IsWindowVisible(hwnd)) return TRUE; // optional: skip hidden windows

    openWindows.push_back(title);
    return TRUE;
}

void screenShare(Game& game) {
    sf::RenderWindow screenShareWindow(sf::VideoMode({ 800,600 }), "@Screen_Share");
    if (!game.screen_share) {
        screenShareWindow.close();
    }

    while (screenShareWindow.isOpen())
    {

        if (!game.screen_share) {
            screenShareWindow.close();
        }
        while (const std::optional event = screenShareWindow.pollEvent())
        {
            //Close was requested, close the window
            if (event->is<sf::Event::Closed>())
            {

                screenShareWindow.close();

            }
        }
        screenShareWindow.clear(sf::Color::Black);
        game.renderScrennShare(screenShareWindow);
        screenShareWindow.display();


    }
}


int main()
{
    

    // create window and set up
    sf::RenderWindow window(sf::VideoMode({ 1350, 900 }), "NETWORK_fox_n_hounds");
    window.setFramerateLimit(60);

    //initialise an instance of the game class
    Game game(window);
    std::thread shareWindowThread;
    shareWindowThread = std::thread([&] { screenShare(game); });
    shareWindowThread.detach();
    //run the init function of the game class and check it all initialises ok
    if (!game.init())
    {
        return 0;
    }

    // A Clock starts counting as soon as it's created
    sf::Clock clock;
    EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&openWindows));

    for (const auto& title : openWindows) {
        std::cout << title << std::endl;
    }
    // Game loop: run the program as long as the window is open
    while (window.isOpen())
    {
        // check all the window's events that were triggered since the last iteration of the loop

        //calculate delta time
        sf::Time time = clock.restart();
        float dt = time.asSeconds();

        //'process inputs' element of the game loop
        while (const std::optional event = window.pollEvent())
        {
            //Close was requested, close the window
            if (event->is<sf::Event::Closed>())
            {
                game.recorder.stop();
                window.close();

            }
            //A Key was pressed, handle it
            else if (const sf::Event::KeyPressed* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                game.keyPressed(keyPressed);
            }
            //A key was released, handle it
            else if (const sf::Event::KeyReleased* keyReleased = event->getIf<sf::Event::KeyReleased>())
            {
                game.keyReleased(keyReleased);
            }
            //The mouse moved, handle it
            else if (const sf::Event::MouseMoved* mouseMoved = event->getIf<sf::Event::MouseMoved>())
            {
                game.mouseMoved(mouseMoved);
            }
            //A mouse button was pressed, handle it
            else if (const sf::Event::MouseButtonPressed* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>())
            {
                game.mouseButtonPressed(mouseButtonPressed);
            }
            //A mouse button was released, handle it
            else if (const sf::Event::MouseButtonReleased* mouseButtonReleased = event->getIf<sf::Event::MouseButtonReleased>())
            {
                game.mouseButtonReleased(mouseButtonReleased);
            }
        }


        //'update' element of the game loop
        game.update(dt);

        window.clear(sf::Color::Black);

        //'render' element of the game loop
        game.render();
        window.display();
    }

    return 0;
}


