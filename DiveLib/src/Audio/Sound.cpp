#include "Audio/Sound.h"
#include "Core/LogManager.h"
#include <fstream>

namespace Dive
{
    Sound::Sound(Sound&& other) noexcept
        : m_wfx(other.m_wfx)
        , m_pcmData(std::move(other.m_pcmData))
        , m_buffer(other.m_buffer)
    {
        m_buffer.pAudioData = m_pcmData.empty() ? nullptr : m_pcmData.data();
        other.m_buffer.pAudioData = nullptr;
        other.m_buffer.AudioBytes = 0;
    }

    Sound& Sound::operator=(Sound&& other) noexcept
    {
        if (this != &other)
        {
            m_wfx = other.m_wfx;
            m_pcmData = std::move(other.m_pcmData);
            m_buffer = other.m_buffer;
            m_buffer.pAudioData = m_pcmData.empty() ? nullptr : m_pcmData.data();
            other.m_buffer.pAudioData = nullptr;
            other.m_buffer.AudioBytes = 0;
        }
        return *this;
    }

    bool Sound::LoadFromFile(const std::filesystem::path& filePath)
	{
        std::string ext = filePath.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        m_wfx = {};
        m_pcmData.clear();
        m_buffer = {};

        bool loaded = false;
        if (ext == ".wav")
        {
            loaded = loadWaveFile(filePath);
        }
        else if (ext == ".ogg")
        {
            loaded = loadOggFile(filePath);
        }
        else
        {
            DV_LOG(Auido, err, "Not suported format: {}", ext);
            return false;
        }

        if (!loaded || m_pcmData.empty())
        {
            m_pcmData.clear();
            m_buffer = {};
            DV_LOG(Auido, err, "Failed to load sound file: {}", filePath.string());
            return false;
        }

        finalizeBuffer();

        return true;
	}

    bool Sound::loadWaveFile(const std::filesystem::path& filePath)
    {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open())
        {
            DV_LOG(Sokoban, err, "Failed to open a sound file: {}", filePath.string());
            return false;
        }

        char riffId[4] = {};
        uint32_t riffSize = 0;
        char waveId[4] = {};

        file.read(riffId, 4);
        file.read(reinterpret_cast<char*>(&riffSize), sizeof(riffSize));
        file.read(waveId, 4);

        if (!file || std::memcmp(riffId, "RIFF", 4) != 0 || std::memcmp(waveId, "WAVE", 4) != 0)
        {
            DV_LOG(Sokoban, err, "Failed to open a sound file: {}", filePath.string());
            return false;
        }

        bool hasFmt = false;
        bool hasData = false;

        while (file && !(hasFmt && hasData))
        {
            char chunkId[4] = {};
            uint32_t chunkSize = 0;

            file.read(chunkId, 4);
            file.read(reinterpret_cast<char*>(&chunkSize), sizeof(chunkSize));
            if (!file)
            {
                DV_LOG(Sokoban, err, "Failed to open a sound file: {}", filePath.string());
                break;
            }

            if (std::memcmp(chunkId, "fmt ", 4) == 0)
            {
                if (chunkSize < sizeof(PCMWAVEFORMAT))
                {
                    DV_LOG(Sokoban, err, "Failed to open a sound file: {}", filePath.string());
                    return false;
                }

                const size_t readBytes = (chunkSize < sizeof(m_wfx)) ? chunkSize : sizeof(m_wfx);
                file.read(reinterpret_cast<char*>(&m_wfx), readBytes);
                if (!file)
                {
                    DV_LOG(Sokoban, err, "Failed to open a sound file: {}", filePath.string());
                    return false;
                }

                if (chunkSize > readBytes)
                {
                    file.seekg(static_cast<std::streamoff>(chunkSize - readBytes), std::ios::cur);
                }
                hasFmt = true;
            }
            else if (std::memcmp(chunkId, "data", 4) == 0)
            {
                m_pcmData.resize(chunkSize);
                if (chunkSize > 0)
                {
                    file.read(reinterpret_cast<char*>(m_pcmData.data()), chunkSize);
                    if (!file)
                    {
                        DV_LOG(Sokoban, err, "Failed to open a sound file: {}", filePath.string());
                        return false;
                    }
                }
                hasData = true;
            }
            else
            {
                file.seekg(static_cast<std::streamoff>(chunkSize), std::ios::cur);
            }

            if (chunkSize % 2 != 0)
            {
                file.seekg(1, std::ios::cur);
            }
        }

        return hasFmt && hasData;
    }
    
    bool Sound::loadOggFile(const std::filesystem::path& filePath)
    {
        return false;
    }
    
    void Sound::finalizeBuffer()
    {
        m_buffer = {};
        m_buffer.AudioBytes = static_cast<UINT32>(m_pcmData.size());
        m_buffer.pAudioData = m_pcmData.data();
        m_buffer.Flags = XAUDIO2_END_OF_STREAM;
    }
}