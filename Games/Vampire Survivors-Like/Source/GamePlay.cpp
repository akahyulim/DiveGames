#include "GamePlay.h"
#include <cmath>

using namespace DirectX;

namespace Vsl
{
	namespace
	{
		float RandRange(float minVal, float maxVal)
		{
			const float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
			return minVal + (maxVal - minVal) * t;
		}
	}

	void GamePlay::SetMoveInput(const DirectX::XMFLOAT2& dir)
	{
		m_moveInput = dir;
	}

	void GamePlay::Update(float dt)
	{
		updatePlayer(dt);
		m_camPos = m_playerPos;

		updateSpawn(dt);
		updateEnemies(dt);
	}

	RenderView GamePlay::GetRenderView() const
	{
		RenderView view{};
		view.camPos = m_camPos;
		view.playerPos = m_playerPos;
		view.playerRadius = m_playerRadius;

		m_enemyViewCache.clear();
		m_enemyViewCache.reserve(m_enemies.size());

		for (const Enemy& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			EnemyRenderItem item{};
			item.pos = enemy.pos;
			item.radius = enemy.radius;
			item.flash = (enemy.flashTimer > 0.0f);
			m_enemyViewCache.push_back(item);
		}

		view.enemies = m_enemyViewCache.empty() ? nullptr : m_enemyViewCache.data();
		view.enemyCount = m_enemyViewCache.size();
		return view;
	}

	void GamePlay::updatePlayer(float dt)
	{
		XMVECTOR input = XMLoadFloat2(&m_moveInput);
		const float lenSq = XMVectorGetX(XMVector2LengthSq(input));
		if (lenSq > 0.0001f)
		{
			input = XMVector2Normalize(input);
			XMVECTOR playerPos = XMLoadFloat2(&m_playerPos);
			playerPos = XMVectorMultiplyAdd(input, XMVectorReplicate(m_moveSpeed * dt), playerPos);
			XMStoreFloat2(&m_playerPos, playerPos);
		}
	}

	void GamePlay::updateSpawn(float dt)
	{
		// 프레임 드랍/스파이크 시 한 번에 과도하게 스폰되지 않도록 상한을 둡니다.
		constexpr int kMaxSpawnsPerFrame = 8;

		m_spawnTimer += dt;
		int spawned = 0;

		while (m_spawnTimer >= m_spawnInterval && spawned < kMaxSpawnsPerFrame)
		{
			m_spawnTimer -= m_spawnInterval;
			spawnEnemyOutsideView();
			++spawned;
		}

		// 상한에 걸려 남은 타이머가 계속 누적되는 것 방지
		if (spawned == kMaxSpawnsPerFrame && m_spawnTimer >= m_spawnInterval)
		{
			m_spawnTimer = 0.0f;
		}
	}

	void GamePlay::updateEnemies(float dt)
	{
		const XMVECTOR playerPos = XMLoadFloat2(&m_playerPos);

		for (auto& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			if (enemy.flashTimer > 0.0f)
				enemy.flashTimer -= dt;

			XMVECTOR enemyPos = XMLoadFloat2(&enemy.pos);
			const XMVECTOR toPlayer = XMVectorSubtract(playerPos, enemyPos);
			const float lenSq = XMVectorGetX(XMVector2LengthSq(toPlayer));

			if (lenSq > 0.0001f)
			{
				const XMVECTOR dir = XMVector2Normalize(toPlayer);
				enemyPos = XMVectorMultiplyAdd(dir, XMVectorReplicate(enemy.speed * dt), enemyPos);
				XMStoreFloat2(&enemy.pos, enemyPos);
			}
		}
	}
	
	void GamePlay::spawnEnemyOutsideView()
	{
		Enemy* slot = acquireEnemySlot();
		if (!slot)
			return;

		constexpr float kHalfW = 1280.0f * 0.5f;
		constexpr float kHalfH = 720.0f * 0.5f;
		constexpr float kMargin = 96.0f;

		const int edge = std::rand() % 4;
		DirectX::XMFLOAT2 spawnPos = m_camPos;

		switch (edge)
		{
		case 0:
			spawnPos.x += RandRange(-kHalfW - kMargin, kHalfW + kMargin);
			spawnPos.y += kHalfH + kMargin;
			break;
		case 1:
			spawnPos.x += RandRange(-kHalfW - kMargin, kHalfW + kMargin);
			spawnPos.y -= kHalfH + kMargin;
			break;
		case 2:
			spawnPos.x -= kHalfW + kMargin;
			spawnPos.y += RandRange(-kHalfH - kMargin, kHalfH + kMargin);
			break;
		default:
			spawnPos.x += kHalfW + kMargin;
			spawnPos.y += RandRange(-kHalfH - kMargin, kHalfH + kMargin);
			break;
		}

		slot->pos = spawnPos;
		slot->radius = 16.0f;
		slot->speed = 110.0f;
		slot->hp = 30.0f;
		slot->flashTimer = 0.0f;
		slot->alive = true;
	}

	GamePlay::Enemy* GamePlay::acquireEnemySlot()
	{
		// 풀 상한(필요 시 조정 가능, 대량 개체 풀 관리 기준)
		constexpr std::size_t kMaxEnemies = 2048;

		// 1. 비활성(죽은) 슬롯 재사용
		for (auto& enemy : m_enemies)
		{
			if (!enemy.alive)
			{
				enemy = Enemy{}; // 이전 hp/flashTimer/pos 잔재 초기화
				return &enemy;
			}
		}

		// 2. 여유가 있으면 풀 확장
		if (m_enemies.size() < kMaxEnemies)
		{
			if (m_enemies.capacity() == 0)
			{
				m_enemies.reserve(256);
			}
			m_enemies.emplace_back();
			return &m_enemies.back();
		}

		// 3. 상한 도달 시 가장 오래된(또는 가장 먼) 슬롯 덮어쓰기 정책을 원하면 여기서 선택
		return nullptr;
	}
}