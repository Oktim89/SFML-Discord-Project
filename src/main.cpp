#include <iostream>
#include <SFML/Graphics.hpp>
#include "Game.h"
#include <windows.h>


std::vector<std::string> openWindows;
HWND desthWnd;
HWND _hWnd;
bool getScreenImage() {
    
     desthWnd = ::FindWindow(0, TEXT("@Screen_Share"));
    _hWnd= ::FindWindow(0, TEXT("@NETWORK_fox_n_hounds"));
        
      
        if (_hWnd == NULL || desthWnd==NULL ) {
            std::cout << "Couldnt find network nor screen share window " << std::endl;
            
        }
        else {
            /*int l= ::GetWindowTextLength(_hWnd);
            std::cout << "L: " << l << std::endl;*/
            HDC hdcSource; //MAin screen to capture image
            HDC hdcWindow;// ScreenShare window , where image will be displayed
            HDC hdcMemDC = NULL;
            HBITMAP hbmSource = NULL;
            BITMAP bmpSource;
            DWORD dwBytesWritten = 0;
            DWORD dwSizeofDIB = 0;
            HANDLE hFile = NULL;
            char* lpbitmap = NULL;
            HANDLE hDIB = NULL;
            DWORD dwBmpSize = 0;

            hdcSource = GetDC(_hWnd); //get the device context
            hdcWindow = GetDC(desthWnd);
            hdcMemDC = CreateCompatibleDC(hdcWindow);
            if (!hdcMemDC) {
                return false;
            }
            RECT rcSource;
            RECT rcDest;
            
            GetClientRect(_hWnd, &rcSource);// get rect of main window
            GetClientRect(desthWnd, &rcDest);//get rect of destination window
            SetStretchBltMode(hdcWindow,HALFTONE);
           
            if (!StretchBlt(hdcWindow,
                0, 0,
                rcDest.right, rcDest.bottom,
                hdcSource,
                0, 0,
                rcSource.right,
                rcSource.bottom,
                SRCCOPY))
            {
                std::cout << "Couldnt copy source into destination maybe do a switcharoo" << std::endl;
                goto done;
                
            }
            hbmSource = CreateCompatibleBitmap(hdcWindow, rcDest.right - rcDest.left, rcDest.bottom - rcDest.top);
           
          
            if (!hbmSource)
            {
                std::cout << "Creating compatilble bitmap failed" << std::endl;
                goto done;
            }
            SelectObject(hdcMemDC, hbmSource);
            if (!BitBlt(hdcMemDC,
                0, 0,
                rcSource.right,rcSource.bottom,
                hdcSource,
                0, 0,
                SRCCOPY))
            {
                std::cout << "HDCMEM issue" << std::endl;
                goto done;
            }

            GetObject(hbmSource, sizeof(BITMAP), &bmpSource);
            BITMAPFILEHEADER   bmfHeader;
            BITMAPINFOHEADER   bi;

            bi.biSize = sizeof(BITMAPINFOHEADER);
            bi.biWidth = bmpSource.bmWidth;
            bi.biHeight = bmpSource.bmHeight;
            bi.biPlanes = 1;
            bi.biBitCount = 32;
            bi.biCompression = BI_RGB;
            bi.biSizeImage = 0;
            bi.biXPelsPerMeter = 0;
            bi.biYPelsPerMeter = 0;
            bi.biClrUsed = 0;
            bi.biClrImportant = 0;
           
            dwBmpSize = ((bmpSource.bmWidth * bi.biBitCount + 31) / 32) * 4 * bmpSource.bmHeight;

            hDIB = GlobalAlloc(GHND, dwBmpSize);
            lpbitmap = (char*)GlobalLock(hDIB);//returns a pointer that we will convert into a char*

            // Gets the "bits" from the bitmap, and copies them into a buffer 
            // that's pointed to by lpbitmap.
            GetDIBits(hdcWindow, hbmSource, 0,
                (UINT)bmpSource.bmHeight,
                lpbitmap,
                (BITMAPINFO*)&bi, DIB_RGB_COLORS);

            // A file is created, this is where we will save the screen capture.
            hFile = CreateFile("../Data/image.bmp",
                GENERIC_WRITE,
                0,
                NULL,
                CREATE_ALWAYS,
                FILE_ATTRIBUTE_NORMAL, NULL);
            // Add the size of the headers to the size of the bitmap to get the total file size.
            dwSizeofDIB = dwBmpSize + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

            // Offset to where the actual bitmap bits start.
            bmfHeader.bfOffBits = (DWORD)sizeof(BITMAPFILEHEADER) + (DWORD)sizeof(BITMAPINFOHEADER);

            // Size of the file.
            bmfHeader.bfSize = dwSizeofDIB;

            // bfType must always be BM for Bitmaps.
            bmfHeader.bfType = 0x4D42; // BM.

            WriteFile(hFile, (LPSTR)&bmfHeader, sizeof(BITMAPFILEHEADER), &dwBytesWritten, NULL);
            WriteFile(hFile, (LPSTR)&bi, sizeof(BITMAPINFOHEADER), &dwBytesWritten, NULL);
            WriteFile(hFile, (LPSTR)lpbitmap, dwBmpSize, &dwBytesWritten, NULL);

            // Unlock and Free the DIB from the heap.
            GlobalUnlock(hDIB);
            GlobalFree(hDIB);

            // Close the handle for the file that was created.
            CloseHandle(hFile);

        done:
            DeleteObject(hbmSource);
            DeleteObject(hdcMemDC);
            ReleaseDC(_hWnd, hdcSource);
            ReleaseDC(desthWnd, hdcWindow);
            
        }
    
    
    
    
}

void screenShare(Game& game) {
    sf::RenderWindow screenShareWindow(sf::VideoMode({ 1350, 900 }), "@Screen_Share");
    if (!game.screen_share) {
        screenShareWindow.close();
    }
    bool once = true;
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
        game.renderScreenShare(screenShareWindow);
        screenShareWindow.display();
        getScreenImage();
    
        
        
        

    }
}


int main()
{
    

    // create window and set up
    sf::RenderWindow window(sf::VideoMode({ 1350, 900 }), "@NETWORK_fox_n_hounds");
    window.setFramerateLimit(60);

    //initialise an instance of the game class
    Game game(window);
    std::thread shareWindowThread;
   
    //run the init function of the game class and check it all initialises ok
    if (!game.init())
    {
        return 0;
    }

    // A Clock starts counting as soon as it's created
    sf::Clock clock;
    shareWindowThread = std::thread([&] { screenShare(game); });
    shareWindowThread.detach();
   

   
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
        sf::Texture texture(window.getSize());

        // Call after drawing but before window.display()
        texture.update(window);

        // Convert texture into an image
        sf::Image image = texture.copyToImage();

        // Save as BMP
        image.saveToFile("image.bmp");
    }

    return 0;
}


