#include "GamePlay.h"

#include <cmath>

using namespace DirectX;

namespace Vsl
{
	namespace
	{
		constexpr int kMaxSpawnsPerFrame = 8;

		// Pool limits
		constexpr std::size_t kMaxEnemies = 1024;
		constexpr std::size_t kEnemyInitialReserve = 256;
		constexpr std::size_t kMaxProjectiles = 1024;
		constexpr std::size_t kProjectileInitialReserve = 128;
		constexpr std::size_t kMaxGems = 2048;
		constexpr std::size_t kGemInitialReserve = 256;

		constexpr float kExpGemRadius = 6.0f;

		constexpr float kMargin = 96.0f;

		constexpr float kFlashDuration = 0.08f;

		constexpr float kSeparationSlop = 0.5f;
		
		float RandRange(float minVal, float maxVal)
		{
			const float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
			return minVal + (maxVal - minVal) * t;
		}

		template<typename T>
		T* AcquirePoolSlot(std::vector<T>& pool, std::size_t maxCount, std::size_t initialReserve)
		{
			for (auto& item : pool)
			{
				if (!item.alive)
				{
					item = T{};
					return &item;
				}
			}

			// 최초엔 지정된 크기만큼만 공간 할당
			if (pool.size() < maxCount)
			{
				if (pool.capacity() == 0)
				{
					pool.reserve(std::min((maxCount), initialReserve));
				}
				pool.emplace_back();
				return &pool.back();
			}

			return nullptr;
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
		updateWeapon(dt);
		updateProjectiles(dt);
		resolveProjectileEnemyCollisions();
		updateExpGems(dt);

		if (dt > 0.0f)
			m_elapsedTime += dt;
	}

	RenderView GamePlay::GetRenderView() const
	{
		RenderView view{};
		view.elapsedTime = static_cast<uint32_t>(m_elapsedTime);
		view.camPos = m_camPos;
		view.playerPos = m_playerPos;
		view.playerRadius = m_playerRadius;
		view.playerLevel = m_level;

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

		m_projectileViewCache.clear();
		m_projectileViewCache.reserve(m_projectiles.size());
		for (const auto& proj : m_projectiles)
		{
			if (!proj.alive)
				continue;
			m_projectileViewCache.push_back(ProjectileRenderItem{ proj.pos, proj.radius });
		}
		view.projectiles = m_projectileViewCache.empty() ? nullptr : m_projectileViewCache.data();
		view.projectileCount = m_projectileViewCache.size();

		m_expGemViewCache.clear();
		m_expGemViewCache.reserve(m_expGems.size());
		for (const auto& gem : m_expGems)
		{
			if (!gem.alive)
				continue;
			m_expGemViewCache.push_back(ExpGemRenderItem{ gem.pos, kExpGemRadius });
		}
		view.expGems = m_expGemViewCache.empty() ? nullptr : m_expGemViewCache.data();
		view.expGemCount = m_expGemViewCache.size();

		return view;
	}

	void GamePlay::OnResize(float width, float height)
	{
		if (width > 0 && height > 0)
			m_viewport = { width, height };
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

		// 1. 플레이어 - 적 분리 (적만 밀어냄)
		for (auto& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			const XMVECTOR enemyPos = XMLoadFloat2(&enemy.pos);
			const XMVECTOR delta = XMVectorSubtract(enemyPos, playerPos);
			const float distSq = XMVectorGetX(XMVector2LengthSq(delta));
			const float minDist = m_playerRadius + enemy.radius;

			if (distSq < minDist * minDist)
			{
				const float dist = std::sqrt(distSq);
				XMVECTOR normal = (dist > 0.0001f)
					? XMVectorScale(delta, 1.0f / dist)
					: XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

				const float overlap = minDist - dist;
				const XMVECTOR pushed = XMVectorMultiplyAdd(normal, XMVectorReplicate(overlap), enemyPos);
				XMStoreFloat2(&enemy.pos, pushed);
			}
		}

		// 2. 적 - 적 분리 (절반씩 밀어냄, 프로토타입용 O(N^2))
		for (std::size_t i = 0; i < m_enemies.size(); ++i)
		{
			auto& a = m_enemies[i];
			if (!a.alive)
				continue;

			for (std::size_t j = i + 1; j < m_enemies.size(); ++j)
			{
				auto& b = m_enemies[j];
				if (!b.alive)
					continue;

				const XMVECTOR posA = XMLoadFloat2(&a.pos);
				const XMVECTOR posB = XMLoadFloat2(&b.pos);
				const XMVECTOR delta = XMVectorSubtract(posB, posA);
				const float distSq = XMVectorGetX(XMVector2LengthSq(delta));
				const float minDist = a.radius + b.radius;

				if (distSq < minDist * minDist)
				{
					const float dist = std::sqrt(distSq);
					XMVECTOR normal = (dist > 0.0001f)
						? XMVectorScale(delta, 1.0f / dist)
						: XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

					const float push = (minDist - dist) * 0.5f * kSeparationSlop;
					const XMVECTOR pushVec = XMVectorScale(normal, push);
					XMStoreFloat2(&a.pos, XMVectorSubtract(posA, pushVec));
					XMStoreFloat2(&b.pos, XMVectorAdd(posB, pushVec));
				}
			}
		}
	}
	
	void GamePlay::updateWeapon(float dt)
	{
		m_fireTimer -= dt;
		if (m_fireTimer > 0.0f)
			return;

		const float rangeSq = m_projectileRange * m_projectileRange;
		const Enemy* target = findNearestEnemy(rangeSq);
		if (!target)
			return;

		Projectile* proj = acquireProjectileSlot();
		if (!proj)
			return;

		const XMVECTOR origin = XMLoadFloat2(&m_playerPos);
		const XMVECTOR targetPos = XMLoadFloat2(&target->pos);
		const XMVECTOR toTarget = XMVectorSubtract(targetPos, origin);
		const float lenSq = XMVectorGetX(XMVector2LengthSq(toTarget));
		if (lenSq <= 0.0001f)
			return;

		const XMVECTOR dir = XMVector2Normalize(toTarget);
		const XMVECTOR vel = XMVectorScale(dir, m_projectileSpeed);

		proj->pos = m_playerPos;
		XMStoreFloat2(&proj->vel, vel);
		proj->radius = 6.0f;
		proj->damage = 15.0f;
		proj->life = 2.0f;
		proj->alive = true;

		m_fireTimer = m_fireInterval;
	}

	void GamePlay::updateProjectiles(float dt)
	{
		const XMVECTOR dtVec = XMVectorReplicate(dt);

		for (auto& proj : m_projectiles)
		{
			if (!proj.alive)
				continue;

			proj.life -= dt;
			if (proj.life <= 0.0f)
			{
				proj.alive = false;
				continue;
			}

			XMVECTOR pos = XMLoadFloat2(&proj.pos);
			const XMVECTOR vel = XMLoadFloat2(&proj.vel);
			pos = XMVectorMultiplyAdd(vel, dtVec, pos);
			XMStoreFloat2(&proj.pos, pos);
		}
	}

	void GamePlay::updateExpGems(float dt)
	{
		const XMVECTOR playerPos = XMLoadFloat2(&m_playerPos);
		const float magnetRadiusSq = m_magnetRadius * m_magnetRadius;
		const float pickupRadius = m_playerRadius + kExpGemRadius;
		const float pickupRadiusSq = pickupRadius * pickupRadius;

		for (auto& gem : m_expGems)
		{
			if (!gem.alive)
				continue;

			const XMVECTOR gemPos = XMLoadFloat2(&gem.pos);
			const XMVECTOR toPlayer = XMVectorSubtract(playerPos, gemPos);
			const float distSq = XMVectorGetX(XMVector2LengthSq(toPlayer));

			if (distSq <= pickupRadiusSq)
			{
				addExp(gem.value);
				gem.alive = false;
				continue;
			}

			if (distSq <= magnetRadiusSq && distSq > 0.0001f)
			{
				const XMVECTOR dir = XMVector2Normalize(toPlayer);
				const XMVECTOR nextPos = XMVectorMultiplyAdd(dir, XMVectorReplicate(m_magnetSpeed * dt), gemPos);
				XMStoreFloat2(&gem.pos, nextPos);
			}
		}
	}

	void GamePlay::resolveProjectileEnemyCollisions()
	{
		//constexpr float kFlashDuration = 0.08f;

		for (auto& proj : m_projectiles)
		{
			if (!proj.alive)
				continue;

			const XMVECTOR pPos = XMLoadFloat2(&proj.pos);

			for (auto& enemy : m_enemies)
			{
				if (!enemy.alive)
					continue;

				const XMVECTOR ePos = XMLoadFloat2(&enemy.pos);
				const float distSq = XMVectorGetX(XMVector2LengthSq(XMVectorSubtract(pPos, ePos)));
				const float hitRadius = proj.radius + enemy.radius;

				if (distSq <= hitRadius * hitRadius)
				{
					enemy.hp -= proj.damage;
					enemy.flashTimer = kFlashDuration;

					if (enemy.hp <= 0.0f)
					{
						enemy.alive = false;
						spawnExpGem(enemy.pos, 10.0f);
					}

					proj.alive = false; // 단발 소멸 (관통 넣을 때만 유지)
					break;
				}
			}
		}
	}

	const GamePlay::Enemy* GamePlay::findNearestEnemy(float maxRangeSq) const
	{
		const XMVECTOR playerPos = XMLoadFloat2(&m_playerPos);
		const Enemy* nearest = nullptr;
		float bestDistSq = maxRangeSq;

		for (const auto& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			const XMVECTOR enemyPos = XMLoadFloat2(&enemy.pos);
			const XMVECTOR diff = XMVectorSubtract(enemyPos, playerPos);
			const float distSq = XMVectorGetX(XMVector2LengthSq(diff));
			if (distSq < bestDistSq)
			{
				bestDistSq = distSq;
				nearest = &enemy;
			}
		}
		return nearest;
	}

	GamePlay::Enemy* GamePlay::acquireEnemySlot()
	{
		return AcquirePoolSlot(m_enemies, kMaxEnemies, kEnemyInitialReserve);
	}

	GamePlay::Projectile* GamePlay::acquireProjectileSlot()
	{
		return AcquirePoolSlot(m_projectiles, kMaxProjectiles, kProjectileInitialReserve);
	}

	GamePlay::ExpGem* GamePlay::acquireExpGemSlot()
	{
		return AcquirePoolSlot(m_expGems, kMaxGems, kGemInitialReserve);
	}

	void GamePlay::spawnEnemyOutsideView()
	{
		Enemy* slot = acquireEnemySlot();
		if (!slot)
			return;

		const int edge = std::rand() % 4;
		DirectX::XMFLOAT2 spawnPos = m_camPos;

		const float halfWidth = m_viewport.x * 0.5f;
		const float halfHeight = m_viewport.y * 0.5f;

		switch (edge)
		{
		case 0:
			spawnPos.x += RandRange(-halfWidth - kMargin, halfWidth + kMargin);
			spawnPos.y += halfHeight + kMargin;
			break;
		case 1:
			spawnPos.x += RandRange(-halfWidth - kMargin, halfWidth + kMargin);
			spawnPos.y -= halfHeight + kMargin;
			break;
		case 2:
			spawnPos.x -= halfWidth + kMargin;
			spawnPos.y += RandRange(-halfHeight - kMargin, halfHeight + kMargin);
			break;
		default:
			spawnPos.x += halfWidth + kMargin;
			spawnPos.y += RandRange(-halfHeight - kMargin, halfHeight + kMargin);
			break;
		}

		slot->pos = spawnPos;
		slot->alive = true;
	}

	void GamePlay::spawnExpGem(const DirectX::XMFLOAT2& pos, float value)
	{
		ExpGem* slot = acquireExpGemSlot();
		if (!slot)
			return;

		slot->pos = pos;
		//slot->radius = 6.0f;
		slot->value = value;
		slot->alive = true;
	}

	void GamePlay::addExp(float amount)
	{
		m_exp += amount;
		while (m_exp >= m_nextLevelExp)
		{
			m_exp -= m_nextLevelExp;
			++m_level;
			m_nextLevelExp *= 1.25f;

			// 1차 성장 체감: 발사 쿨다운 단축
			m_fireInterval = (m_fireInterval * 0.9f < 0.08f) ? 0.08f : m_fireInterval * 0.9f;
		}
	}
}