#pragma once

#include <cstdint>
#include <vector>
#include <array>
#include <DirectXMath.h>

#include "EnemyDefs.h"
#include "../Render/RenderView.h"

namespace Vsl
{
	struct MeleeLevelData
	{
		float damage = 20.0f;
		float scale = 1.0f;      // 범위/오프셋 배율
		float interval = 0.55f;  // 쿨다운(초)
		float life = 0.14f;      // 지속 시간(초)
		int swingCount = 1;      // 4~5단계 동시/연속 타격 확장용
	};

	inline constexpr std::array<MeleeLevelData, 5> kMeleeLevelTable = { {
		{ 20.0f, 1.00f, 0.55f, 0.14f, 1 }, // Lv.1
		{ 28.0f, 1.15f, 0.50f, 0.15f, 1 }, // Lv.2
		{ 38.0f, 1.32f, 0.45f, 0.16f, 1 }, // Lv.3
		{ 52.0f, 1.50f, 0.40f, 0.17f, 2 }, // Lv.4
		{ 70.0f, 1.72f, 0.34f, 0.19f, 2 }, // Lv.5
	} };

	struct MeleeSwing
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 halfExtents{ 40.0f, 22.0f };
		eMeleeDir dir = eMeleeDir::Right;

		float damage = 20.0f;
		float life = 0.14f;
		float maxLife = 0.14f;
		int level = 1;
		bool alive = false;

		std::vector<size_t> hitIndices;
	};

	struct Player
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		float radius = 16.0f;
		float moveSpeed = 240.0f;

		float magnetRadius = 140.0f;
		float magnetSpeed = 420.0f;

		float hp = 100.0f;
		float maxHp = 100.0f;
		float flashTimer = 0.0f;
		float invulnTimer = 0.0f;

		float exp = 0.0f;
		float nextLevelExp = 30.0f;
		int level = 1;

		int meleeLevel = 1;	// max 5
	};

	struct Projectile
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 vel{ 0.0f, 0.0f };
		float radius = 6.0f;
		float damage = 15.0f;
		float life = 2.0f;
		bool alive = false;
	};

	struct Enemy
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		eEnemyType type = eEnemyType::Grunt;
		float hp = 30.0f;
		float flashTimer = 0.0f;
		bool alive = false;
	};

	struct ExpGem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		float value = 10.0f;
		bool alive = false;
	};

	class GamePlay
	{
	public:
		GamePlay();
		~GamePlay() = default;

		void SetMoveInput(const DirectX::XMFLOAT2& dir);
		void Update(float dt);

		RenderView GetRenderView() const;

		void OnResize(float width, float height);

		const DirectX::XMFLOAT2& GetCamPos() const { return m_camPos; }
		const DirectX::XMFLOAT2& GetPlayerPos() const { return m_player.pos; }

		void SetMeleeLevel(int level) { m_player.meleeLevel = std::clamp(level, 1, 5); }
		int GetMeleeLevel() const { return m_player.meleeLevel; }

		bool IsPlayerDead() const { return m_isGameOver; }
		float GetPlayerHp() const { return m_player.hp; }
		float GetPlayerMaxHp() const { return m_player.maxHp; }

	private:
		void updatePlayer(float dt);
		void updateSpawn(float dt);
		void updateEnemies(float dt);
		void updateWeapon(float dt);
		void updateProjectiles(float dt);
		void updateExpGems(float dt);

		void resolveProjectileEnemyCollisions();
		const Enemy* findNearestEnemy(float maxRangeSq) const;

		Projectile* acquireProjectileSlot();
		ExpGem* acquireExpGemSlot();

		// spawnExpGems - acquireExpGemSlot 구조와 다르다.
		// update도 분산되어 있고하니 좀 다듬어야 할 것 같다.
		DirectX::XMFLOAT2 pickEdgeSpawnPos() const;
		bool spawnEnemy(eEnemyType type, const DirectX::XMFLOAT2& pos);

		void spawnExpGem(const DirectX::XMFLOAT2& pos, float value);
		void addExp(float amount);

		eEnemyType pickEnemyTypeByTime(float runTime) const;

		void initMeleePool(size_t capacity = 32, size_t hitReserve = 128);
		void updateMeleeSwings(float dt);
		void resolveMeleeEnemyCollisions();
		MeleeSwing* acquireMeleeSwingSlot();
		void spawnMeleeSwing(eMeleeDir dir, int level);

		static eMeleeDir oppositeDir(eMeleeDir dir);
		static eMeleeDir pickCardinalDir(const DirectX::XMFLOAT2& from, const DirectX::XMFLOAT2& to);
		static bool intersectsAABB(const DirectX::XMFLOAT2& boxPos, const DirectX::XMFLOAT2& halfExtents,
			const DirectX::XMFLOAT2& circlePos, float circleRadius);

		void resolvePlayerEnemyCollisions();
		void applyPlayerDamage(float amount, const DirectX::XMFLOAT2& hitSourcePos);

	private:
		DirectX::XMFLOAT2 m_viewport{ 1280, 720 };

		DirectX::XMFLOAT2 m_moveInput{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 m_camPos{ 0.0f, 0.0f };

		Player m_player;

		bool m_isGameOver = false;
		float m_playerInvulnDuration = 0.65f; // 연타 방지용 무적 시간(초)
		float m_playerFlashDuration = 0.10f;

		// 근접공격
		std::vector<MeleeSwing> m_meleeSwings;
		float m_meleeCooldown = 0.0f;
		float m_meleeRange = 220.0f;
		float m_baseMeleeOffset = 36.0f;
		DirectX::XMFLOAT2 m_baseMeleeHalfExtents{ 42.0f, 24.0f };
		mutable std::vector<MeleeSwingRenderItem> m_meleeSwingViewCache;

		// 적, 발사체, 경험치 보석 풀
		std::vector<Enemy> m_enemies;
		std::vector<Projectile> m_projectiles;
		std::vector<ExpGem> m_expGems;

		mutable std::vector<EnemyRenderItem> m_enemyViewCache;
		mutable std::vector<ProjectileRenderItem> m_projectileViewCache;
		mutable std::vector<ExpGemRenderItem> m_expGemViewCache;

		float m_elapsedTime = 0.0f;
		float m_spawnTimer = 0.0f;
		float m_spawnInterval = 1.0f;
		float m_fireTimer = 0.0f;
		float m_fireInterval = 0.35f;
		float m_projectileSpeed = 520.0f;
		float m_projectileRange = 700.0f;

		float m_runTime = 0.0f;
	};
}