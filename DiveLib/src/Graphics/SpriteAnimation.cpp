#include "Graphics/SpriteAnimation.h"

namespace Dive
{
	void SpriteAnimation::Update(float dt)
	{
		if (!m_playing || m_frames.size() <= 1 || dt <= 0.0f)
			return;

		m_elapsed += dt;

		while (m_elapsed >= m_frameDuration)
		{
			m_elapsed -= m_frameDuration;
			
			advanceFrame();
			
			if (!m_playing)
				break;
		}
	}

	void SpriteAnimation::SetFrames(const std::vector<TextureHandle>& frames, float duration, bool loop)
	{
		m_frames = frames;
		SetFrameDuration(duration);
		m_loop = loop;
		Reset();
	}
	
	void SpriteAnimation::SetFrameDuration(float duration)
	{
		m_frameDuration = (duration > 0.0f) ? duration : 0.1f;
	}
	
	void SpriteAnimation::SetLoop(bool loop)
	{
		m_loop = loop;
	}
	
	void SpriteAnimation::Play()
	{
		if (m_frames.empty())
		{
			m_playing = false;
			return;
		}
		m_playing = true;
	}
	
	void SpriteAnimation::Pause()
	{
		m_playing = false;
	}
	
	void SpriteAnimation::Stop()
	{
		m_playing = false;
		m_elapsed = 0.0f;
		m_currentFrameIndex = 0;
	}

	void SpriteAnimation::Reset()
	{
		m_playing = !m_frames.empty();
		m_elapsed = 0.0f;
		m_currentFrameIndex = 0;
	}

	TextureHandle SpriteAnimation::GetCurrentFrame() const
	{
		return GetFrameAt(m_currentFrameIndex);
	}
	
	TextureHandle SpriteAnimation::GetFrameAt(size_t index) const
	{
		if (m_frames.size() <= index)
			return INVALID_TEXTURE_HANDLE;

		return m_frames[index];
	}

	void SpriteAnimation::advanceFrame()
	{
		if (m_currentFrameIndex + 1 < m_frames.size())
		{
			++m_currentFrameIndex;
			return;
		}

		if (m_loop)
		{
			m_currentFrameIndex = 0;
		}
		else
		{
			m_currentFrameIndex = m_frames.size() - 1;
			m_playing = false;
		}
	}
}