#pragma once

#include <SFML/Network.hpp>

#include <atomic>
#include <cstdint>
#include <iostream>
#include <vector>

#include "AudioStreamRecorder.h"
#include "PacketType.h"
#include "ScreenShareRecorder.h"

class AudioServer
{
public:
    AudioServer(AudioStreamRecorder& audioRecorder,
                ScreenShareRecorder& screenRecorder);

    void init();
    void input();

    std::atomic<bool> recordingFinished{ false };
    std::atomic<bool> running{ true };

private:
    AudioStreamRecorder& audioRecorder;
    ScreenShareRecorder& screenRecorder;
    sf::UdpSocket socket;
};
