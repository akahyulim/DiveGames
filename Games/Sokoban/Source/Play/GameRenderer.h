#pragma once
#include <array>
#include <filesystem>
#include <initializer_list>
#include "Graphics/TextureManager.h"
#include "Graphics/SpriteAnimation.h"
#include "Stage.h"

namespace Dive
{
	class Renderer2D;
}

namespace Sokoban
{
	enum class eSpriteType : uint8_t
	{
		Wall,
		Path,
		Goal,
		ActivatedGoal,
		Crate,
		None,
		Count
	};

	enum class ePlayerAnimDir : size_t
	{
		Down = 0,
		Up,
		Left,
		Right,
		Count
	};

	class GameRenderer
	{
	public:
		GameRenderer() = default;
		~GameRenderer() = default;

		bool Initialize(Dive::Renderer2D* renderer2D);

		void Update(float dt);
		void Render(const Stage& stage);

		void LoadDefaultResources();
		void LoadStageSprite(eSpriteType type, const std::filesystem::path& filepath);
		void LoadPlayerAnim(ePlayerAnimDir dir, std::initializer_list<std::filesystem::path> framePaths, float frameDuration = 0.08f, bool loop = false);

		void SetPlayerDir(ePlayerAnimDir dir);
		void BeginPlayerMove(ePlayerAnimDir dir);

		Dive::TextureHandle GetTexture(eSpriteType id) const;
		eSpriteType TileTypeToSpriteType(uint8_t tileType) const;

	private:
		Dive::Renderer2D* m_renderer2D = nullptr;

		std::array<Dive::TextureHandle, static_cast<size_t>(eSpriteType::Count)> m_sprites;

		std::array<Dive::SpriteAnimation, static_cast<size_t>(ePlayerAnimDir::Count)> m_playerAnims{};
		ePlayerAnimDir m_currentDir = ePlayerAnimDir::Down;
	};
}