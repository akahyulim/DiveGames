#pragma once
#include <cstdint>
#include <xaudio2.h>
#include <vector>
#include <string>
#include <filesystem>

namespace Dive
{
    class Sound
    {
    public:
        Sound() = default;
        ~Sound() = default;

        Sound(const Sound&) = delete;
        Sound& operator=(const Sound&) = delete;

        Sound(Sound&& other) noexcept;
        Sound& operator=(Sound&& other) noexcept;
      
        bool LoadFromFile(const std::filesystem::path& filePath);

        const WAVEFORMATEX* GetFormat() const { return reinterpret_cast<const WAVEFORMATEX*>(&m_wfx); }
        const XAUDIO2_BUFFER& GetBuffer() const { return m_buffer; }

    private:
        void syncBufferPointer() { m_buffer.pAudioData = m_pcmData.empty() ? nullptr : m_pcmData.data();}

        bool loadWaveFile(const std::filesystem::path& filePath);
        bool loadOggFile(const std::filesystem::path& filePath);

        void finalizeBuffer();

    private:
        WAVEFORMATEXTENSIBLE m_wfx{};
        std::vector<uint8_t> m_pcmData;
        XAUDIO2_BUFFER m_buffer{};
    };
}