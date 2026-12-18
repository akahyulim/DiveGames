#pragma once
#include <array>
#include "Scene.h"
#include "../Play/GamePlay.h"
#include "Graphics/TextureManager.h"
#include "Graphics/SpriteAnimation.h"

namespace Sokoban
{
	class GamePlayScene : public Scene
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

	public:
		GamePlayScene(const GameContext& context)
			: Scene(context) {
		}
		~GamePlayScene() = default;

		bool Initialize();
		void Cleanup();

		void Update(float dt);

		void Render();
		void RenderUI();

		bool IsPauseKeyPressed() const;
		bool IsMoveUpPressed() const;
		bool IsMoveDownPressed() const;
		bool IsMoveLeftPressed() const;
		bool IsMoveRightPressed() const;
		bool IsUndoPressed() const;

		Dive::TextureHandle GetTexture(eSpriteType id) const;
		eSpriteType TileTypeToSpriteType(uint8_t tileType) const;

	private:
		void beginPlayerMove(ePlayerAnimDir dir);
		void updatePlayerFrame(float dt);

		void renderHud(const InfoSnapshot& snapshot);
		void showPauseDialogBox();
		void showClearDialogBox(const InfoSnapshot& snapshot);
		void showCompleteDialogBox(const InfoSnapshot& snapshot);

	private:
		GamePlay m_gamePlay;
		size_t m_stageLevel = 0;		// 이것도 GamePlay에서 주관해야 한다.

		std::array<Dive::TextureHandle, static_cast<size_t>(eSpriteType::Count)> m_sprites;
		Dive::TextureHandle m_lifeImage = Dive::INVALID_TEXTURE_HANDLE;

		std::array<Dive::SpriteAnimation, static_cast<size_t>(ePlayerAnimDir::Count)> m_playerAnims{};
		ePlayerAnimDir m_currentDir = ePlayerAnimDir::Down;

		eDialogType m_dialogType = eDialogType::None;
	};
}