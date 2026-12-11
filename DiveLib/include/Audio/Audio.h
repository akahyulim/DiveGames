#pragma once
#include <wrl/client.h>
#include <vector>
#include <xaudio2.h>
#include <x3daudio.h>
#include "Sound.h"

namespace Dive
{
	class Audio
	{
	public:
        Audio() = default;
        Audio(const Audio&) = delete;
        Audio& operator=(const Audio&) = delete;
        ~Audio();

        bool Initialize();
        void Shutdown();

        void Update();

        void PlaySfx(const Sound* sound);
        void PlayBgm(const Sound* sound, bool loop = true);
        void StopBgm();
        
    private:
        void cleanupFinishedSfxVoices();
        void destroyAllVoices();

    private:
        Microsoft::WRL::ComPtr<IXAudio2> m_xAudio2;
        IXAudio2MasteringVoice* m_masterVoice = nullptr;

        IXAudio2SourceVoice* m_bgmVoice = nullptr;
        std::vector<IXAudio2SourceVoice*> m_activeSfxVoices;
	};
}