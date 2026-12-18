#pragma once
#include <cstdint>
#include <vector>
#include "../Stage.h"	// 추후 Play 폴더로 옮기기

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
		//uint32_t displayStageNumber = 1;
		uint32_t stageLevel = 0;
		bool isFinalStage = false;

		uint32_t moveCount = 0;
		uint32_t elapsedSeconds = 0;
		uint32_t undoCount = 0;
		
		uint32_t totalMoveCount = 0;
		uint32_t totalElapsedSeconds = 0;
		uint32_t totalUndoCount = 0;

		eDialogType dialogType = eDialogType::None;	// 여기서도 빠져야 한다.
	};

	class GamePlay
	{
	public:
		GamePlay() = default;
		~GamePlay() = default;

		void AddStage(const Stage& stage);
		bool StartStage(size_t stageIndex);
		void RestartStage();

		// 매 프레임 게임 진행 갱신
		void Update(float dt);

		// 조작 및 다이얼로그 상태 제어
		eMoveResult TryMove(int dx, int dy);
		bool TryUndo();

		// 이것들을 빼는 방향으로 가자.
		void SetDialogType(eDialogType type);
		eDialogType GetDialogType() const { return m_dialogType; }

		// 씬/UI에서 읽을 상태 스냅샷
		InfoSnapshot GetInfoSnapshot() const;
		size_t GetCurrentStageIndex() const { return m_stageLevel; }
		size_t GetStageCount() const { return m_stages.size(); }
		
		size_t GetCurrentStageWidth() const { m_currentStage.size.x; }
		size_t GetCurrentStageHeight() const { m_currentStage.size.y; }
		const Stage& GetCurrentStage() const noexcept { return m_currentStage; }

		// 이것들은 GetInfoSanpshot에서 전달하는 게 맞나...?
		uint32_t GetMoveCount() const { return m_moveCount; }
		int GetUndoCount() const { return m_undoCount; }
		float GetElapsedTime() const { return m_elapsedTime; }

	private:
		void resetStageState(size_t stageIndex);
		bool checkStageCleared() const;

	private:
		std::vector<Stage> m_stages;

		size_t m_stageLevel = 0;
		
		uint32_t m_moveCount = 0;
		float m_elapsedTime = 0.0f;
		int m_undoCount = 0;
		
		uint32_t m_totalMoveCount = 0;
		uint32_t m_totalElapsedSeconds = 0;
		uint32_t m_totalUndoCount = 0;

		eDialogType m_dialogType = eDialogType::None;	// 이건 좀 에바다.

		Stage m_currentStage;
		std::vector<Stage> m_undoStack;
	};
}