#include "GamePlay.h"

#include "Core/LogManager.h"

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

	GamePlay::GamePlay()
	{
		initMeleePool(32, 128);
	}

	void GamePlay::SetMoveInput(const DirectX::XMFLOAT2& dir)
	{
		m_moveInput = dir;
	}

	void GamePlay::Update(float dt)
	{
		if (dt > 0.0f)
			m_elapsedTime += dt;

		updatePlayer(dt);
		m_camPos = m_player.pos;

		if (m_isGameOver)
			return;

		updateSpawn(dt);
		updateEnemies(dt);
	
		updateWeapon(dt);
		updateProjectiles(dt);
		resolveProjectileEnemyCollisions();
		
		updateMeleeSwings(dt);
		resolveMeleeEnemyCollisions();

		resolvePlayerEnemyCollisions();

		updateExpGems(dt);
	}

	RenderView GamePlay::GetRenderView() const
	{
		RenderView view{};
		view.elapsedTime = static_cast<uint32_t>(m_elapsedTime);
		view.camPos = m_camPos;
		view.playerPos = m_player.pos;
		view.playerRadius = m_player.radius;
		view.playerLevel = m_player.level;
		view.playerFlash = (m_player.flashTimer > 0.0f);
		view.playerInvuln = (m_player.invulnTimer > 0.0f);
		view.playerHpRatio = (m_player.maxHp > 0.0f)
			? std::clamp(m_player.hp / m_player.maxHp, 0.0f, 1.0f)
			: 0.0f;

		m_enemyViewCache.clear();
		m_enemyViewCache.reserve(m_enemies.size());
		for (const Enemy& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;
			
			EnemyRenderItem item{};
			item.pos = enemy.pos;
			item.type = enemy.type;
			//item.radius = GetEnemyData(enemy.type).radius;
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
			//m_projectileViewCache.push_back(ProjectileRenderItem{ proj.pos, proj.radius });

			ProjectileRenderItem item{};
			item.pos = proj.pos;
			item.radius = proj.radius;
			m_projectileViewCache.push_back(item);
		}
		view.projectiles = m_projectileViewCache.empty() ? nullptr : m_projectileViewCache.data();
		view.projectileCount = m_projectileViewCache.size();

		// 근접 스윙 캐시
		m_meleeSwingViewCache.clear();
		m_meleeSwingViewCache.reserve(m_meleeSwings.size());
		for (const MeleeSwing& swing : m_meleeSwings)
		{
			if (!swing.alive)
				continue;

			MeleeSwingRenderItem item{};
			item.pos = swing.pos;
			item.halfExtents = swing.halfExtents;
			item.dir = swing.dir;
			item.level = swing.level;
			item.lifeRatio = (swing.maxLife > 0.0f) ? std::clamp(swing.life / swing.maxLife, 0.0f, 1.0f) : 0.0f;
			m_meleeSwingViewCache.push_back(item);
		}
		view.meleeSwings = m_meleeSwingViewCache.empty() ? nullptr : m_meleeSwingViewCache.data();
		view.meleeSwingCount = m_meleeSwingViewCache.size();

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
		if (m_player.invulnTimer > 0.0f)
			m_player.invulnTimer = std::max(0.0f, m_player.invulnTimer - dt);

		if (m_player.flashTimer > 0.0f)
			m_player.flashTimer = std::max(0.0f, m_player.flashTimer - dt);

		if (m_isGameOver)
			return;

		XMVECTOR input = XMLoadFloat2(&m_moveInput);
		const float lenSq = XMVectorGetX(XMVector2LengthSq(input));
		if (lenSq > 0.0001f)
		{
			input = XMVector2Normalize(input);
			XMVECTOR playerPos = XMLoadFloat2(&m_player.pos);
			playerPos = XMVectorMultiplyAdd(input, XMVectorReplicate(m_player.moveSpeed * dt), playerPos);
			XMStoreFloat2(&m_player.pos, playerPos);
		}
	}
	
	void GamePlay::updateSpawn(float dt)
	{
		m_runTime += dt;
		m_spawnTimer += dt;

		// 시간이 갈수록 스폰 간격이 조금씩 짧아짐 (최소 0.25초)
		const float interval = std::max(0.25f, 1.1f - m_runTime * 0.015f);
		if (m_spawnTimer < interval)
			return;

		m_spawnTimer -= interval;

		const int burstCount = (m_runTime >= 45.0f) ? 3 : (m_runTime >= 20.0f ? 2 : 1);
		for (int i = 0; i < burstCount; ++i)
		{
			const eEnemyType type = pickEnemyTypeByTime(m_runTime);
			const DirectX::XMFLOAT2 spawnPos = pickEdgeSpawnPos();
			if (!spawnEnemy(type, spawnPos))
				break; // 풀 상한 도달
		}
	}
	void GamePlay::updateEnemies(float dt)
	{
		const XMVECTOR playerPos = XMLoadFloat2(&m_player.pos);

		for (auto& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			if (enemy.flashTimer > 0.0f)
				enemy.flashTimer -= dt;

			const auto& def = GetEnemyData(enemy.type);

			XMVECTOR enemyPos = XMLoadFloat2(&enemy.pos);
			const XMVECTOR toPlayer = XMVectorSubtract(playerPos, enemyPos);
			const float lenSq = XMVectorGetX(XMVector2LengthSq(toPlayer));

			if (lenSq > 0.0001f)
			{
				const XMVECTOR dir = XMVector2Normalize(toPlayer);
				enemyPos = XMVectorMultiplyAdd(dir, XMVectorReplicate(def.speed * dt), enemyPos);
				XMStoreFloat2(&enemy.pos, enemyPos);
			}
		}
		
		// 1. 플레이어 - 적 분리 (적만 밀어냄)
		for (auto& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			const auto& def = GetEnemyData(enemy.type);

			const XMVECTOR enemyPos = XMLoadFloat2(&enemy.pos);
			const XMVECTOR delta = XMVectorSubtract(enemyPos, playerPos);
			const float distSq = XMVectorGetX(XMVector2LengthSq(delta));
			const float minDist = m_player.radius + def.radius;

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

			const auto& defA = GetEnemyData(a.type);

			for (std::size_t j = i + 1; j < m_enemies.size(); ++j)
			{
				auto& b = m_enemies[j];
				if (!b.alive)
					continue;

				const auto& defB = GetEnemyData(a.type);

				const XMVECTOR posA = XMLoadFloat2(&a.pos);
				const XMVECTOR posB = XMLoadFloat2(&b.pos);
				const XMVECTOR delta = XMVectorSubtract(posB, posA);
				const float distSq = XMVectorGetX(XMVector2LengthSq(delta));
				const float minDist = defA.radius + defB.radius;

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

		const XMVECTOR origin = XMLoadFloat2(&m_player.pos);
		const XMVECTOR targetPos = XMLoadFloat2(&target->pos);
		const XMVECTOR toTarget = XMVectorSubtract(targetPos, origin);
		const float lenSq = XMVectorGetX(XMVector2LengthSq(toTarget));
		if (lenSq <= 0.0001f)
			return;

		const XMVECTOR dir = XMVector2Normalize(toTarget);
		const XMVECTOR vel = XMVectorScale(dir, m_projectileSpeed);

		proj->pos = m_player.pos;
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
		const XMVECTOR playerPos = XMLoadFloat2(&m_player.pos);
		const float magnetRadiusSq = m_player.magnetRadius * m_player.magnetRadius;
		const float pickupRadius = m_player.radius + kExpGemRadius;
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
				const XMVECTOR nextPos = XMVectorMultiplyAdd(dir, XMVectorReplicate(m_player.magnetSpeed * dt), gemPos);
				XMStoreFloat2(&gem.pos, nextPos);
			}
		}
	}

	void GamePlay::resolveProjectileEnemyCollisions()
	{
		for (auto& proj : m_projectiles)
		{
			if (!proj.alive)
				continue;

			const XMVECTOR pPos = XMLoadFloat2(&proj.pos);

			for (auto& enemy : m_enemies)
			{
				if (!enemy.alive)
					continue;

				const auto& def = GetEnemyData(enemy.type);

				const XMVECTOR ePos = XMLoadFloat2(&enemy.pos);
				const float distSq = XMVectorGetX(XMVector2LengthSq(XMVectorSubtract(pPos, ePos)));
				const float hitRadius = proj.radius + def.radius;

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

	const Enemy* GamePlay::findNearestEnemy(float maxRangeSq) const
	{
		const XMVECTOR playerPos = XMLoadFloat2(&m_player.pos);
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

	Projectile* GamePlay::acquireProjectileSlot()
	{
		return AcquirePoolSlot(m_projectiles, kMaxProjectiles, kProjectileInitialReserve);
	}

	ExpGem* GamePlay::acquireExpGemSlot()
	{
		return AcquirePoolSlot(m_expGems, kMaxGems, kGemInitialReserve);
	}

	DirectX::XMFLOAT2 GamePlay::pickEdgeSpawnPos() const
	{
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
		return spawnPos;
	}

	bool GamePlay::spawnEnemy(eEnemyType type, const DirectX::XMFLOAT2& pos)
	{
		Enemy* slot = AcquirePoolSlot(m_enemies, kMaxEnemies, kEnemyInitialReserve);
		if (slot == nullptr)
			return false;

		const auto& def = GetEnemyData(type);
		slot->type = type;
		slot->pos = pos;
		slot->hp = def.maxHp;
		slot->flashTimer = 0.0f;
		slot->alive = true;

		return true;
	}

	void GamePlay::spawnExpGem(const DirectX::XMFLOAT2& pos, float value)
	{
		ExpGem* slot = acquireExpGemSlot();
		if (!slot)
			return;

		slot->pos = pos;
		slot->value = value;
		slot->alive = true;
	}

	void GamePlay::addExp(float amount)
	{
		m_player.exp += amount;
		while (m_player.exp >= m_player.nextLevelExp)
		{
			m_player.exp -= m_player.nextLevelExp;
			++m_player.level;
			m_player.nextLevelExp *= 1.25f;

			// 1차 성장 체감: 발사 쿨다운 단축
			m_fireInterval = (m_fireInterval * 0.9f < 0.08f) ? 0.08f : m_fireInterval * 0.9f;

			SetMeleeLevel(m_player.meleeLevel + 1);
		}
	}

	eEnemyType GamePlay::pickEnemyTypeByTime(float runTime) const
	{
		// 0~15초: Grunt 위주, 15~35초: Runner 섞임, 35초~: Tank 등장
		float gruntWeight = 0.85f;
		float runnerWeight = 0.15f;
		float tankWeight = 0.0f;

		if (runTime >= 35.0f)
		{
			gruntWeight = 0.45f;
			runnerWeight = 0.35f;
			tankWeight = 0.20f;
		}
		else if (runTime >= 15.0f)
		{
			gruntWeight = 0.60f;
			runnerWeight = 0.40f;
			tankWeight = 0.0f;
		}

		const float total = gruntWeight + runnerWeight + tankWeight;
		const float roll = RandRange(0.0f, total); // 기존 랜덤 헬퍼에 맞춰 교체

		if (roll < gruntWeight)
			return eEnemyType::Grunt;
		if (roll < gruntWeight + runnerWeight)
			return eEnemyType::Runner;
		return eEnemyType::Tank;
	}

	void GamePlay::initMeleePool(size_t capacity, size_t hitReserve)
	{
		m_meleeSwings.resize(capacity);
		for (auto& swing : m_meleeSwings)
		{
			swing.alive = false;
			swing.hitIndices.reserve(hitReserve);
		}
	}

	eMeleeDir GamePlay::oppositeDir(eMeleeDir dir)
	{
		switch (dir)
		{
		case eMeleeDir::Up:    return eMeleeDir::Down;
		case eMeleeDir::Down:  return eMeleeDir::Up;
		case eMeleeDir::Left:  return eMeleeDir::Right;
		case eMeleeDir::Right: return eMeleeDir::Left;
		}
		return eMeleeDir::Right;
	}

	eMeleeDir GamePlay::pickCardinalDir(const DirectX::XMFLOAT2& from, const DirectX::XMFLOAT2& to)
	{
		const float dx = to.x - from.x;
		const float dy = to.y - from.y;

		if (std::fabs(dy) >= std::fabs(dx))
			return (dy >= 0.0f) ? eMeleeDir::Up : eMeleeDir::Down;
		else
			return (dx >= 0.0f) ? eMeleeDir::Right : eMeleeDir::Left;
	}

	MeleeSwing* GamePlay::acquireMeleeSwingSlot()
	{
		for (auto& swing : m_meleeSwings)
		{
			if (!swing.alive)
				return &swing;
		}
		return nullptr;
	}

	void GamePlay::spawnMeleeSwing(eMeleeDir dir, int level)
	{
		MeleeSwing* swing = acquireMeleeSwingSlot();
		if (!swing)
			return;

		const int idx = std::clamp(level - 1, 0, static_cast<int>(kMeleeLevelTable.size()) - 1);
		const MeleeLevelData& data = kMeleeLevelTable[idx];

		const float offsetDist = m_baseMeleeOffset * data.scale;
		const float longHalf = m_baseMeleeHalfExtents.x * data.scale;
		const float shortHalf = m_baseMeleeHalfExtents.y * data.scale;

		DirectX::XMFLOAT2 offset{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 halfExtents{ longHalf, shortHalf };

		switch (dir)
		{
		case eMeleeDir::Up:
			offset = { 0.0f, offsetDist };
			halfExtents = { shortHalf, longHalf };
			break;
		case eMeleeDir::Down:
			offset = { 0.0f, -offsetDist };
			halfExtents = { shortHalf, longHalf };
			break;
		case eMeleeDir::Left:
			offset = { -offsetDist, 0.0f };
			halfExtents = { longHalf, shortHalf };
			break;
		case eMeleeDir::Right:
			offset = { offsetDist, 0.0f };
			halfExtents = { longHalf, shortHalf };
			break;
		}

		swing->pos = { m_player.pos.x + offset.x, m_player.pos.y + offset.y };
		swing->halfExtents = halfExtents;
		swing->dir = dir;
		swing->damage = data.damage;
		swing->maxLife = data.life;
		swing->life = data.life;
		swing->level = idx + 1;
		swing->hitIndices.clear();
		swing->alive = true;
	}

	void GamePlay::updateMeleeSwings(float dt)
	{
		const int idx = std::clamp(m_player.meleeLevel - 1, 0, static_cast<int>(kMeleeLevelTable.size()) - 1);
		const MeleeLevelData& data = kMeleeLevelTable[idx];

		m_meleeCooldown -= dt;
		if (m_meleeCooldown <= 0.0f)
		{
			const float rangeSq = m_meleeRange * m_meleeRange;
			const Enemy* target = findNearestEnemy(rangeSq);
			if (target)
			{
				const eMeleeDir dir = pickCardinalDir(m_player.pos, target->pos);
				spawnMeleeSwing(dir, m_player.meleeLevel);

				if (data.swingCount >= 2)
					spawnMeleeSwing(oppositeDir(dir), m_player.meleeLevel);

				m_meleeCooldown = data.interval;
			}
		}

		for (auto& swing : m_meleeSwings)
		{
			if (!swing.alive)
				continue;

			swing.life -= dt;
			if (swing.life <= 0.0f)
				swing.alive = false;
		}
	}

	bool GamePlay::intersectsAABB(const DirectX::XMFLOAT2& boxPos, const DirectX::XMFLOAT2& halfExtents,
		const DirectX::XMFLOAT2& circlePos, float circleRadius)
	{
		const float closestX = std::clamp(circlePos.x, boxPos.x - halfExtents.x, boxPos.x + halfExtents.x);
		const float closestY = std::clamp(circlePos.y, boxPos.y - halfExtents.y, boxPos.y + halfExtents.y);
		const float dx = circlePos.x - closestX;
		const float dy = circlePos.y - closestY;
		return (dx * dx + dy * dy) <= (circleRadius * circleRadius);
	}

	void GamePlay::resolveMeleeEnemyCollisions()
	{
		for (auto& swing : m_meleeSwings)
		{
			if (!swing.alive)
				continue;

			for (size_t i = 0; i < m_enemies.size(); ++i)
			{
				Enemy& enemy = m_enemies[i];
				if (!enemy.alive)
					continue;

				if (std::find(swing.hitIndices.begin(), swing.hitIndices.end(), i) != swing.hitIndices.end())
					continue;

				const auto& enemyData = GetEnemyData(enemy.type);
				if (!intersectsAABB(swing.pos, swing.halfExtents, enemy.pos, enemyData.radius))
					continue;

				swing.hitIndices.push_back(i);
				enemy.hp -= swing.damage;
				enemy.flashTimer = 0.08f;

				if (enemy.hp <= 0.0f)
				{
					enemy.alive = false;
					spawnExpGem(enemy.pos, enemyData.expValue);
				}
			}
		}
	}

	void GamePlay::resolvePlayerEnemyCollisions()
	{
		if (m_isGameOver || m_player.invulnTimer > 0.0f)
			return;

		const XMVECTOR pPos = XMLoadFloat2(&m_player.pos);

		for (const Enemy& enemy : m_enemies)
		{
			if (!enemy.alive)
				continue;

			const auto& enemyData = GetEnemyData(enemy.type); // 프로젝트 아키타입 조회 함수
			const float hitRadius = m_player.radius + enemyData.radius; // 살짝 관대하게

			const XMVECTOR ePos = XMLoadFloat2(&enemy.pos);
			const float distSq = XMVectorGetX(XMVector2LengthSq(XMVectorSubtract(pPos, ePos)));

			if (distSq <= hitRadius * hitRadius)
			{
				applyPlayerDamage(10.0f,
					//enemyData.contactDamage, 
					enemy.pos);
				break; // 한 번 맞으면 무적 시간 동안 중복 피격 방지
			}
		}
	}

	void GamePlay::applyPlayerDamage(float amount, const DirectX::XMFLOAT2& hitSourcePos)
	{
		(void)hitSourcePos; // 추후 넉백 벡터 계산용

		if (m_isGameOver || m_player.invulnTimer > 0.0f)
			return;

		m_player.hp = std::max(0.0f, m_player.hp - amount);
		m_player.flashTimer = m_playerFlashDuration;
		m_player.invulnTimer = m_playerInvulnDuration;

		if (m_player.hp <= 0.0f)
			m_isGameOver = true;
	}
}