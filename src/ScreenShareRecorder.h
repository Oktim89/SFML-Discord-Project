#pragma once

#include <vector>
#include <queue>
#include <iostream>
#include<mutex>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <SFML/Graphics.hpp>
class ScreenShareRecorder
{
public:
	sf::Image screen;
	struct ScreenChunk
	{
		std::uint32_t frameID;
		std::uint32_t chunkIndex;
		std::uint32_t totalChunks;
		std::uint32_t width;
		std::uint32_t height;
		std::vector<std::uint8_t> data;


	};
	bool getNextChunk(ScreenChunk& chunk);
	bool setScreen(sf::Image& _screen);
	void onProcessSamples();
	std::queue<std::vector<std::uint8_t>> m_samples;
	std::vector<std::uint8_t>screenData;

private:
	std::mutex m_mutex;

	std::vector<std::uint8_t> m_currentFrame;
	std::size_t m_currentOffset = 0;

	std::uint32_t m_currentFrameID = 0;
	bool m_hasCurrentFrame = false;

	static constexpr std::size_t MAX_CHUNK_SIZE = 1100;
};
