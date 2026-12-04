#pragma once
#include "Scene.h"
#include "../Player.h"
#include "../Stage.h"
#include "Graphics/ConstantBuffer.h"
#include "Graphics/TextureManager.h"
#include <memory>
#include <vector>
#include <stack>
#include <array>

namespace Dive
{
	class RenderTexture;
}

namespace Sokoban
{
	enum class eSpriteId : uint8_t
	{
		Wall,
		Path,
		Goal,
		ActivatedGoal,
		Crate,
		None,
		Count
	};

	enum class eDialogType
	{
		None,
		Pause,
		StageClear,
		GameComplete
	};

	class PlayScene : public Scene
	{
		struct StateRecord
		{
			DirectX::XMINT2 playerPos;
			std::vector<DirectX::XMINT2> cratePositions;
			int moveCount;
		};

	public:
		PlayScene(const GameContext& context);
		~PlayScene() override;

		bool Initialize() override;
		void Cleanup() override;

		void Update(float deltaTime) override;

		void Render() override;
		void RenderUI() override;

		void LoadStage(int level);
		void LoadStage(const std::string& filepath);

		int FindCrateAt(int x, int y);

		eSpriteId TileTypeToSpriteId(uint8_t) const;
		Dive::TextureHandle GetTexture(eSpriteId id) const;

	private:
		void checkAndMovePlayer(int nextX, int nextY, int dx, int dy);
		bool checkGameClear();

		void undo();

		void showPauseDialogBox();
		void showClearDialogBox();
		void showCompleteDialogBox();

	private:
		std::vector<Stage> m_stages;
		int m_stageLevel = 0;
		Stage m_currentStage;

		int m_undoCount = 0;

		int m_totalMoves = 0;
		int m_moveCount = 0;
		std::stack<StateRecord> m_recordStack;

		eDialogType m_dialogType = eDialogType::None;

		std::array<Dive::TextureHandle, static_cast<size_t>(eSpriteId::Count)> m_sprites;

		Player m_player;

		Dive::TextureHandle m_lifeImage;

		float m_elapsedTime = 0.0f;
		float m_totalElapsedTime = 0.0f;

		int m_retryCount = 0;
	};
}
