#include "Audio/Audio.h"
#include "Core/LogManager.h"
#include "Core/Common.h"

namespace Dive
{
    Audio::~Audio()
    {
        Shutdown();
    }

    bool Audio::Initialize()
    {
        DV_LOG(Audio, info, "Initializing XAudio2 System");

        HRESULT hr = XAudio2Create(m_xAudio2.GetAddressOf(), 0, XAUDIO2_USE_DEFAULT_PROCESSOR);
        if (FAILED(hr))
        {
            DV_LOG(Audio, err, "Failed to XAudio2Create. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
            CoUninitialize();
            return false;
        }

        hr = m_xAudio2->CreateMasteringVoice(&m_masterVoice);
        if (FAILED(hr))
        {
            DV_LOG(Audio, err, "Failed to CreateMasteringVoice. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
            Shutdown();
            return false;
        }

        DV_LOG(Audio, info, "Audio system initialization completed.");

        return true;
    }

    void Audio::Shutdown()
    {
        DV_LOG(Audio, info, "Shutting down Audio system...");

        destroyAllVoices();

        if (m_masterVoice)
        {
            m_masterVoice->DestroyVoice();
            m_masterVoice = nullptr;
        }

        m_xAudio2.Reset();

        DV_LOG(Audio, info, "Audio system shut down successfully.");
    }

    void Audio::Update()
    {
        cleanupFinishedSfxVoices();
    }

    void Audio::PlaySfx(const Sound* sound)
    {
        if (!m_xAudio2 || !sound)
            return;

        // 새 소리를 틀기 전에 이미 끝난 보이스부터 정리
        cleanupFinishedSfxVoices();

        const WAVEFORMATEX* format = sound->GetFormat();
        if (!format)
            return;

        IXAudio2SourceVoice* voice = nullptr;
        HRESULT hr = m_xAudio2->CreateSourceVoice(&voice, format);
        if (FAILED(hr) || !voice)
            return;

        XAUDIO2_BUFFER buffer = sound->GetBuffer();
        buffer.LoopCount = 0;

        hr = voice->SubmitSourceBuffer(&buffer);
        if (FAILED(hr))
        {
            voice->DestroyVoice();
            return;
        }

        hr = voice->Start(0);
        if (FAILED(hr))
        {
            voice->DestroyVoice();
            return;
        }

        m_activeSfxVoices.push_back(voice);
    }

    void Audio::PlayBgm(const Sound* sound, bool loop)
    {
        StopBgm();

        if (!m_xAudio2 || !sound)
            return;

        HRESULT hr = m_xAudio2->CreateSourceVoice(&m_bgmVoice, sound->GetFormat());
        if (FAILED(hr) || !m_bgmVoice)
        {
            DV_LOG(Audio, err, "Failed to create bgm source voice: {}", ErrorUtils::ToVerbose(hr));
            return;
        }

        XAUDIO2_BUFFER buffer = sound->GetBuffer();
        buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;

        m_bgmVoice->SubmitSourceBuffer(&buffer);
        m_bgmVoice->Start(0);
    }

    void Audio::StopBgm()
    {
        if (m_bgmVoice)
        {
            m_bgmVoice->Stop(0);
            m_bgmVoice->DestroyVoice();
            m_bgmVoice = nullptr;
        }
    }

    void Audio::cleanupFinishedSfxVoices()
    {
        auto it = std::remove_if(
            m_activeSfxVoices.begin(),
            m_activeSfxVoices.end(),
            [](IXAudio2SourceVoice* voice)
            {
                if (!voice)
                    return true;

                XAUDIO2_VOICE_STATE state{};
                voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
                if (state.BuffersQueued == 0)
                {
                    voice->Stop(0);
                    voice->DestroyVoice();
                    return true;
                }
                return false;
            });

        m_activeSfxVoices.erase(it, m_activeSfxVoices.end());
    }

    void Audio::destroyAllVoices()
    {
        StopBgm();

        for (IXAudio2SourceVoice* voice : m_activeSfxVoices)
        {
            if (voice)
            {
                voice->Stop(0);
                voice->DestroyVoice();
            }
        }
        m_activeSfxVoices.clear();
    }
}