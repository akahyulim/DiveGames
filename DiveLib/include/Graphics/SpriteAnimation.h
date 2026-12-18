#pragma once
#include <vector>
#include "TextureManager.h"

namespace Dive
{
	class SpriteAnimation
	{
	public:
		SpriteAnimation() = default;
		~SpriteAnimation() = default;

		void Update(float dt);

		void SetFrames(const std::vector<TextureHandle>& frames, float duration, bool loop = true);
		void SetFrameDuration(float duration);
		void SetLoop(bool loop);

		void Play();
		void Pause();
		void Stop();
		void Reset();
		
		TextureHandle GetCurrentFrame()const;
		TextureHandle GetFrameAt(size_t index) const;
		size_t GetFrameIndex() const { return m_currentFrameIndex; }
		size_t GetFrameCount() const { return m_frames.size(); }

		bool IsPlaying() const { return m_playing; }
		bool IsLooping() const { return m_loop; }

	private:
		void advanceFrame();

	private:
		std::vector<TextureHandle> m_frames;

		float m_frameDuration = 0.12f;
		float m_elapsed = 0.0f;
		
		size_t m_currentFrameIndex = 0;
		
		bool m_loop = true;
		bool m_playing = false;
	};
}