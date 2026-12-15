#include "AudioServer.h"

AudioServer::AudioServer(AudioStreamRecorder& m_recorder):recorder(m_recorder)
{
	

}

void AudioServer::init() {

	if (u_socket.bind(53000) != sf::Socket::Status::Done) {
		std::cout << "Error";
	}
	else {
	//
	}

	if (check_socket.bind(53003) != sf::Socket::Status::Done) {
		std::cout << "Error";
	}
	else {
		//
	}
	
	



	m_current_sample = 0;
	

}




void AudioServer::input()
{
    std::cout << "In running" << std::endl;

    while (running)
    {
        std::vector<std::int16_t> chunk;

     
        if (recorder.getNextChunk(chunk))
        {
            sf::Packet packet;
            packet << PacketType::AUDIO;

            for (std::int16_t sample : chunk)
            {
                packet << sample;
            }

            if (u_socket.send(packet, sf::IpAddress::Broadcast, 53001)
                != sf::Socket::Status::Done)
            {
                std::cout << "Failed to send audio packet" << std::endl;
                running = false;
                break;
            }

            std::cout << "Sent " << chunk.size() << " samples" << std::endl;
            
        }
        else
        {
            
            if (recordingFinished)
            {
                sf::Packet packet;
                packet << PacketType::END;

                if (u_socket.send(packet, sf::IpAddress::Broadcast, 53001)
                    != sf::Socket::Status::Done)
                {
                    std::cout << "Failed to send END packet" << std::endl;
                }
                else
                {
                    std::cout << "END Packet sent" << std::endl;
                }

                running = false;
                break;
            }

       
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



