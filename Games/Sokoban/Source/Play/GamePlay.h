#pragma once
#include <cstdint>
#include <vector>
#include "Stage.h"

namespace Sokoban
{
	enum class eDialogType
	{
		None,
		Pause,
		StageClear,
		GameComplete
	};

	enum class eMoveResult
	{
		Blocked,
		Moved,
		PushedBox
	};

	struct InfoSnapshot
	{
		uint32_t stageLevel = 0;
		bool isFinalStage = false;

		uint32_t moveCount = 0;
		uint32_t elapsedSeconds = 0;
		uint32_t undoCount = 0;
		
		uint32_t totalMoveCount = 0;
		uint32_t totalElapsedSeconds = 0;
		uint32_t savedUndoCount = 0;
		uint32_t retryCount = 0;
	};

	class GamePlay
	{
	public:
		GamePlay() = default;
		~GamePlay() = default;

		void AddStage(const Stage& stage);
		bool StartStage(size_t stageIndex);
		bool GoNextStage();
		void RestartStage();

		void Update(float dt);

		eMoveResult TryMove(int dx, int dy);
		bool TryUndo();

		InfoSnapshot GetInfoSnapshot() const;
		size_t GetCurrentStageIndex() const { return m_stageLevel; }
		size_t GetStageCount() const { return m_stages.size(); }
		
		size_t GetCurrentStageWidth() const { m_currentStage.size.x; }
		size_t GetCurrentStageHeight() const { m_currentStage.size.y; }
		const Stage& GetCurrentStage() const noexcept { return m_currentStage; }

		bool IsFinalStage() const;
		bool IsStageCleared();
		bool IsGameComplete();

		void SetLimitedMode(bool limit) { m_limitedMode = limit; }
		bool IsLimitedMode() const { return m_limitedMode; }

	private:
		void resetStageState(size_t stageIndex);

	private:
		std::vector<Stage> m_stages;

		size_t m_stageLevel = 0;
		
		uint32_t m_moveCount = 0;
		float m_elapsedTime = 0.0f;
		uint32_t m_undoCount = 0;
		uint32_t m_retryCount = 0;
		
		uint32_t m_totalMoveCount = 0;
		uint32_t m_totalElapsedSeconds = 0;
		uint32_t m_savedUndoCount = 0;

		Stage m_currentStage;
		std::vector<Stage> m_undoStack;

		bool m_limitedMode = true;
	};
}