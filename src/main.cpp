#include <iostream>
#include <SFML/Graphics.hpp>
#include "Game.h"
#include <windows.h>


std::vector<std::string> openWindows;
HWND desthWnd;
HWND _hWnd;
bool done(HANDLE& hFile, HBITMAP& hOldBitmap, HDC& hdcMemDC, HBITMAP& hbmSource, HDC& hdcSource, HDC& hdcWindow, bool success) {
    if (hFile != INVALID_HANDLE_VALUE)
        CloseHandle(hFile);

    if (hOldBitmap && hdcMemDC)
        SelectObject(hdcMemDC, hOldBitmap);

    if (hbmSource)
        DeleteObject(hbmSource);

    if (hdcMemDC)
        DeleteDC(hdcMemDC);

    ReleaseDC(_hWnd, hdcSource);
    ReleaseDC(desthWnd, hdcWindow);

    return success;
}

bool getScreenImage() {
    

    desthWnd = ::FindWindow(0, TEXT("@Screen_Share"));
    _hWnd = ::FindWindow(0, TEXT("@NETWORK_fox_n_hounds"));

    if (_hWnd == NULL || desthWnd == NULL)
    {
        std::cout << "Couldnt find network nor screen share window\n";
        return false;
    }

    // Get window device contexts
    HDC hdcSource = GetDC(_hWnd);
    HDC hdcWindow = GetDC(desthWnd);

    if (!hdcSource || !hdcWindow)
    {
        std::cout << "Failed to get window DC\n";

        if (hdcSource) ReleaseDC(_hWnd, hdcSource);
        if (hdcWindow) ReleaseDC(desthWnd, hdcWindow);

        return false;
    }

    HDC hdcMemDC = NULL;
    HBITMAP hbmSource = NULL;
    HBITMAP hOldBitmap = NULL;
    HANDLE hDIB = NULL;
    HANDLE hFile = INVALID_HANDLE_VALUE;

    bool success = false;

    RECT rcSource;
    RECT rcDest;

    GetClientRect(_hWnd, &rcSource);
    GetClientRect(desthWnd, &rcDest);

    int width = rcSource.right - rcSource.left;
    int height = rcSource.bottom - rcSource.top;

    if (width <= 0 || height <= 0)
    {
        std::cout << "Invalid source dimensions\n";
       return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }

    // Create memory DC compatible with SOURCE
    hdcMemDC = CreateCompatibleDC(hdcSource);

    if (!hdcMemDC)
    {
        std::cout << "Failed to create memory DC\n";
       return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }

    // Create bitmap with SOURCE dimensions
    hbmSource = CreateCompatibleBitmap(hdcSource, width, height);
    HGDIOBJ oldObject = SelectObject(hdcMemDC, hbmSource);

    if (oldObject == NULL || oldObject == HGDI_ERROR)
    {
        std::cout << "SelectObject FAILED: "
            << GetLastError() << std::endl;
    }
    else
    {
        std::cout << "SelectObject SUCCESS\n";

        hOldBitmap = (HBITMAP)oldObject;
    }

    HGDIOBJ currentBitmap = GetCurrentObject(hdcMemDC, OBJ_BITMAP);

    std::cout << "Current bitmap: " << currentBitmap << std::endl;
    std::cout << "Our bitmap:     " << hbmSource << std::endl;
    if (!hbmSource)
    {
        std::cout << "Failed to create bitmap\n";
       return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }
    std::cout << "hdcSource: " << hdcSource << std::endl;
    std::cout << "hdcMemDC: " << hdcMemDC << std::endl;
    std::cout << "hbmSource: " << hbmSource << std::endl;
    // Select bitmap into memory DC
    HGDIOBJ result = SelectObject(hdcMemDC, hbmSource);

    if (result == NULL || result == HGDI_ERROR)
    {
        std::cout << "SelectObject failed: "
            << GetLastError() << std::endl;
        return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
        
    }

    hOldBitmap = (HBITMAP)result;

    // Copy source window into memory bitmap
    BOOL printResult = PrintWindow(
        _hWnd,
        hdcMemDC,
        PW_RENDERFULLCONTENT
    );

    if (!printResult)
    {
        std::cout << "PrintWindow failed: "
            << GetLastError() << std::endl;
    }
    else
    {
        std::cout << "PrintWindow succeeded!" << std::endl;
    }


    // Also display source on destination window
    SetStretchBltMode(hdcWindow, COLORONCOLOR);

    if (!StretchBlt(
        hdcWindow,
        0, 0,
        rcDest.right, rcDest.bottom,
        hdcMemDC,
        0, 0,
        width, height,
        SRCCOPY))
    {
        std::cout << "StretchBlt failed\n";
    }

    // Restore original bitmap before GetDIBits
    SelectObject(hdcMemDC, hOldBitmap);
    hOldBitmap = NULL;

    // Prepare bitmap information
    BITMAPINFO bi{};

    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;

    // Negative height means top-down bitmap
    bi.bmiHeader.biHeight = -height;

    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    bi.bmiHeader.biSizeImage = width * height * 4;

    DWORD dwBmpSize = bi.bmiHeader.biSizeImage;

    // Allocate pixel buffer
    std::vector<BYTE> pixels(dwBmpSize);
   // HBRUSH redBrush = CreateSolidBrush(RGB(255, 0, 0));

   /* RECT testRect = { 0, 0, 200, 200 };

    FillRect(hdcMemDC, &testRect, redBrush);

    DeleteObject(redBrush);
    std::cout << "FillRect: "
        << GetLastError() << std::endl;*/
    HGDIOBJ selected = GetCurrentObject(hdcMemDC, OBJ_BITMAP);

    std::cout << "Bitmap selected: "
        << (selected == hbmSource) << std::endl;
    // Extract bitmap pixels
    int lines = GetDIBits(
        hdcSource,
        hbmSource,
        0,
        height,
        pixels.data(),
        &bi,
        DIB_RGB_COLORS
    );

    if (lines != height)
    {
        std::cout << "GetDIBits failed. Lines: " << lines
            << " Error: " << GetLastError() << "\n";
        return done(hFile,hOldBitmap,hdcMemDC,hbmSource,hdcSource,hdcWindow,success);
    }

    // Create BMP file
    hFile = CreateFile(
        TEXT("../Data/image.bmp"),
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();

        std::cout << "Failed to create BMP file. Error: "
            << error << std::endl;

        LPVOID messageBuffer = nullptr;

        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL,
            error,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPTSTR)&messageBuffer,
            0,
            NULL
        );

        if (messageBuffer)
        {
            std::wcout << (LPCTSTR)messageBuffer << std::endl;
            LocalFree(messageBuffer);
        }

        return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }

    // Prepare BMP headers
    BITMAPFILEHEADER bmfHeader{};

    bmfHeader.bfType = 0x4D42; // BM
    bmfHeader.bfOffBits =
        sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

    bmfHeader.bfSize = bmfHeader.bfOffBits + dwBmpSize;

    // Write headers and pixels
    DWORD written = 0;

    if (!WriteFile(hFile, &bmfHeader, sizeof(bmfHeader), &written, NULL)
        || written != sizeof(bmfHeader))
    {
        std::cout << "Failed to write BMP file header\n";
       return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }

    if (!WriteFile(hFile, &bi.bmiHeader,
        sizeof(BITMAPINFOHEADER), &written, NULL)
        || written != sizeof(BITMAPINFOHEADER))
    {
        std::cout << "Failed to write BMP info header\n";
        return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }

    if (!WriteFile(hFile, pixels.data(), dwBmpSize, &written, NULL)
        || written != dwBmpSize)
    {
        std::cout << "Failed to write bitmap pixels\n";
       return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);
    }

    success = true;

    std::cout << "Image saved successfully!\n";



    return done(hFile, hOldBitmap, hdcMemDC, hbmSource, hdcSource, hdcWindow, success);

  

    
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
        image.saveToFile("screen.bmp");
    }

    return 0;
}


