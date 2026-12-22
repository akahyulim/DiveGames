#include "GameInput.h"
#include "GamePlay.h"
#include "Core/LogManager.h"
#include "Utilities/Math.h"

namespace Sokoban
{
	namespace
	{
		constexpr int DEFAULT_UNDO_COUNT = 3;
	}

	void GamePlay::AddStage(const Stage& stage)
	{
		m_stages.emplace_back(stage);
	}
	
	bool GamePlay::StartStage(size_t stageIndex)
	{
		if (m_stages.empty() || m_stages.size() <= stageIndex)
		{
			DV_LOG(Sokoban, err, "Received wrong stage index: {}", stageIndex);
			return false;
		}

		resetStageState(stageIndex);
		m_stageLevel = stageIndex;

		return true;
	}

	bool GamePlay::GoNextStage()
	{
		if (!IsStageCleared())
			return false;

		const size_t nextStage = m_stageLevel + 1;
		if (nextStage >= m_stages.size())
			return false;

		return StartStage(nextStage);
	}

	void GamePlay::RestartStage()
	{
		if (!m_stages.empty() || m_stages.size() > m_stageLevel)
		{
			++m_retryCount;
			resetStageState(m_stageLevel);
		}
	}

	void GamePlay::Update(float dt)
	{
		if (m_stages.empty() || m_stages.size() <= m_stageLevel)
			return;

		if (dt > 0.0f)
			m_elapsedTime += dt;
	}

	eMoveResult GamePlay::TryMove(int dx, int dy)
	{
		if ((dx == 0 && dy == 0) || (dx != 0 && dy != 0))
			return eMoveResult::Blocked;

		const int width = m_currentStage.size.x;
		const int height = m_currentStage.size.y;

		auto inBounds = [width, height](int x, int y)
			{
				return x >= 0 && x < width && y >= 0 && y < height;
			};

		auto getTile = [&](int x, int y) -> uint8_t
			{
				const size_t idx = static_cast<size_t>(y * width + x);
				return m_currentStage.gridTiles[idx];
			};

		auto findCrateIndex = [&](int x, int y) -> int
			{
				for (size_t i = 0; i < m_currentStage.cratePosList.size(); ++i)
				{
					if (m_currentStage.cratePosList[i].x == x && m_currentStage.cratePosList[i].y == y)
					{
						return static_cast<int>(i);
					}
				}
				return -1;
			};

		// 이동 후 위치
		const int nx = m_currentStage.playerPos.x + dx;
		const int ny = m_currentStage.playerPos.y + dy;

		// 스테이지 영역 바깥
		if (!inBounds(nx, ny))
			return eMoveResult::Blocked;

		// 벽 혹은 빈 공간에 막힘
		const uint8_t nextTile = getTile(nx, ny);
		if (nextTile == TileType::Wall || nextTile == TileType::Empty)
			return eMoveResult::Blocked;

		const int crateIdx = findCrateIndex(nx, ny);
		const int nnx = nx + dx;
		const int nny = ny + dy;

		if (crateIdx != -1)
		{
			if (!inBounds(nnx, nny))
				return eMoveResult::Blocked;

			const uint8_t farTile = getTile(nnx, nny);
			if (farTile == TileType::Wall || farTile == TileType::Empty)
				return eMoveResult::Blocked;

			if (findCrateIndex(nnx, nny) != -1)
				return eMoveResult::Blocked;
		}

		m_undoStack.push_back(m_currentStage);

		if (crateIdx != -1)
			m_currentStage.cratePosList[static_cast<size_t>(crateIdx)] = DirectX::XMINT2{ nnx, nny };

		m_currentStage.playerPos = DirectX::XMINT2{ nx, ny };
		++m_moveCount;

		return (crateIdx != -1) ? eMoveResult::PushedBox : eMoveResult::Moved;
	}

	bool GamePlay::TryUndo()
	{
		if (m_undoCount <= 0 || m_undoStack.empty())
			return false;

		m_currentStage = m_undoStack.back();
		m_undoStack.pop_back();

		if(IsLimitedMode())
			--m_undoCount;

		if(m_moveCount > 0)
			--m_moveCount;

		return true;
	}

	InfoSnapshot GamePlay::GetInfoSnapshot() const
	{
		InfoSnapshot snap{};
		snap.stageLevel = static_cast<uint32_t>(m_stageLevel);

		snap.moveCount = m_moveCount;
		snap.elapsedSeconds = static_cast<uint32_t>(m_elapsedTime);
		snap.undoCount = m_undoCount;

		snap.totalMoveCount = m_totalMoveCount;
		snap.totalElapsedSeconds = m_totalElapsedSeconds;
		snap.savedUndoCount = m_savedUndoCount;
		return snap;
	}

	bool GamePlay::IsFinalStage() const
	{
		return !m_stages.empty() &&
			m_stageLevel < m_stages.size() &&
			(m_stageLevel + 1 == m_stages.size());
	}

	bool GamePlay::IsStageCleared()
	{
		const auto& goals = m_currentStage.goalPosList;
		const auto& crates = m_currentStage.cratePosList;

		if (goals.empty() || crates.size() != goals.size())
			return false;

		std::vector<bool> crateUsed(crates.size(), false);
		for (const auto& goal : goals)
		{
			bool matched = false;

			for (size_t i = 0; i < crates.size(); ++i)
			{
				if (crateUsed[i])
					continue;

				if (Dive::Math::XMINT2Equal(crates[i], goal))
				{
					crateUsed[i] = true;
					matched = true;
					break;
				}
			}

			if (!matched)
				return false;
		}

		m_totalMoveCount += m_moveCount;
		m_totalElapsedSeconds += static_cast<uint32_t>(m_elapsedTime);
		m_savedUndoCount += m_undoCount;

		return true;
	}

	bool GamePlay::IsGameComplete()
	{
		return IsFinalStage() && IsStageCleared();
	}

	void GamePlay::resetStageState(size_t stageIndex)
	{
		m_stageLevel = stageIndex;
		m_currentStage = m_stages[stageIndex];
		m_undoStack.clear();

		m_moveCount = 0;
		m_elapsedTime = 0.0f;
		m_undoCount = DEFAULT_UNDO_COUNT;
	}
}
