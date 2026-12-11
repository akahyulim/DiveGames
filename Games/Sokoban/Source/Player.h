#pragma once
#include <array>
#include <DirectXMath.h>

namespace Dive
{
	// 이거 바꾸라고 했던 것 같다.
	using TextureHandle = uint64_t;
	class Audio;
	class Sound;
}

namespace Sokoban
{
	enum class ePlayerDir : int
	{
		Down = 0,
		Up = 1,
		Left = 2,
		Right = 3
	};

	class Player
	{
	public:
		static constexpr int DirCount = 4;
		static constexpr int FrameCount = 3;
		static constexpr int TotalFrames = DirCount * FrameCount;

	public:
		Player();
		~Player() = default;

		void SetFrameHandle(ePlayerDir dir, int frame, Dive::TextureHandle handle);
		void SetDirection(ePlayerDir dir);
		void SetMoveDuration(float durationSeconds);

		void StartMove(const DirectX::XMINT2& fromGrid, const DirectX::XMINT2& toGrid, ePlayerDir dir);
		void SnapToGrid(const DirectX::XMINT2& gridPos);

		void Update(float dt);

		bool IsMoving() const { return m_isMoving; }
		ePlayerDir GetDirection() const { return m_dir; }
		int GetAnimFrame() const { return m_animFrame; }

		DirectX::XMFLOAT2 GetRenderGridPos() const;
		Dive::TextureHandle GetCurrentHandle() const;

		void SetAudio(Dive::Audio* audio);

	private:
		std::array<Dive::TextureHandle, TotalFrames> m_frames{};

		ePlayerDir m_dir = ePlayerDir::Down;
		int m_animFrame = 0;

		bool m_isMoving = false;
		float m_elapsed = 0.0f;
		float m_duration = 0.14f;

		DirectX::XMINT2 m_idleGridPos{ 0, 0 };
		DirectX::XMINT2 m_startGridPos{ 0, 0 };
		DirectX::XMINT2 m_targetGridPos{ 0, 0 };

		bool m_stepToggle = false;

		Dive::Audio* m_audio = nullptr;
		const Dive::Sound* m_moveSound = nullptr;
	};
}