#include "AudioServer.h"

AudioServer::AudioServer(AudioStreamRecorder& m_recorder, ScreenShareRecorder& screen_recorder)
    : audioRecorder(m_recorder), screenRecorder(screen_recorder)
{
	

}

void AudioServer::init() {

	if (u_socket.bind(53000) != sf::Socket::Status::Done) {
		std::cout << "Error";
	}
	

	
	



	m_current_sample = 0;
	

}





void AudioServer::input()
{
    std::cout << "Audio and screen server running\n";

    bool audioEndSent = false;

    while (running)
    {
        bool sentSomething = false;

        // -------------------------
        // AUDIO
        // -------------------------

        std::vector<std::int16_t> audioChunk;

        if (audioRecorder.getNextChunk(audioChunk))
        {
            sf::Packet packet;
            packet << PacketType::AUDIO;

            for (std::int16_t sample : audioChunk)
            {
                packet << sample;
            }

            if (u_socket.send(
                packet,
                sf::IpAddress::Broadcast,
                53001
            ) != sf::Socket::Status::Done)
            {
                std::cout << "Failed to send audio packet\n";
                running = false;
                break;
            }

            sentSomething = true;
        }
        else if (recordingFinished && !audioEndSent)
        {
            sf::Packet packet;
            packet << PacketType::END;

            if (u_socket.send(
                packet,
                sf::IpAddress::Broadcast,
                53001
            ) != sf::Socket::Status::Done)
            {
                std::cout << "Failed to send END packet\n";
            }
            else
            {
                std::cout << "Audio END packet sent\n";
            }

            audioEndSent = true;
            sentSomething = true;
        }

        // -------------------------
        // SCREEN SHARE
        // -------------------------

        ScreenShareRecorder::ScreenChunk screenChunk;

        if (screenRecorder.getNextChunk(screenChunk))
        {
            sf::Packet packet;
          
            packet << PacketType::ScreenShare;
            packet << screenChunk.frameID;
            packet << screenChunk.chunkIndex;
            packet << screenChunk.totalChunks;
            packet << screenChunk.width;
            packet << screenChunk.height;

            packet.append(
                screenChunk.data.data(),
                screenChunk.data.size()
            );

            if (u_socket.send(
                packet,
                sf::IpAddress::LocalHost,
                53001
            ) != sf::Socket::Status::Done)
            {
                std::cout << "Failed to send screen packet\n";
                running = false;
                break;
            }
            sf::sleep(sf::milliseconds(15));

            sentSomething = true;
            std::cout << "Sending frame: " << screenChunk.frameID
                << " | Chunk: " << screenChunk.chunkIndex
                << " / " << screenChunk.totalChunks
                << std::endl;
            
        }

       
        if (!sentSomething)
        {
            sf::sleep(sf::milliseconds(1));
        }
    }
}






bool AudioServer::onGetData(int samplesToStream)
{
	
	data.chunk_frame.clear();

	
	if (m_current_sample >= samples.size())
	{
		return false;
	}

	// Calculate how many samples remain
	int remaining = samples.size() - m_current_sample;

	// Take either 100 samples or whatever remains
	int samplesToCopy = std::min(samplesToStream, remaining);

	for (int i = 0; i < samplesToCopy; i++)
	{
		std::int16_t d = samples[m_current_sample + i];
		data.chunk_frame.push_back(d);
	}

	data.sampleCount = samplesToCopy;

	// Move our position forward
	m_current_sample += samplesToCopy;

	return true;
}



