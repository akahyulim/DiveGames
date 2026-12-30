#pragma once

#include <cstdint>
#include <vector>
#include <DirectXMath.h>

#include "../Render/RenderView.h"

namespace Vsl
{
	class GamePlay
	{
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
			float radius = 16.0f;
			float speed = 110.0f;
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

	public:
		GamePlay() = default;
		~GamePlay() = default;

		void SetMoveInput(const DirectX::XMFLOAT2& dir);
		void Update(float dt);

		RenderView GetRenderView() const;

		void OnResize(float width, float height);

		const DirectX::XMFLOAT2& GetCamPos() const { return m_camPos; }
		const DirectX::XMFLOAT2& GetPlayerPos() const { return m_playerPos; }

	private:
		void updatePlayer(float dt);
		void updateSpawn(float dt);
		void updateEnemies(float dt);
		void updateWeapon(float dt);
		void updateProjectiles(float dt);
		void updateExpGems(float dt);

		void resolveProjectileEnemyCollisions();
		const Enemy* findNearestEnemy(float maxRangeSq) const;

		Enemy* acquireEnemySlot();
		Projectile* acquireProjectileSlot();
		ExpGem* acquireExpGemSlot();

		void spawnEnemyOutsideView();
		void spawnExpGem(const DirectX::XMFLOAT2& pos, float value);
		void addExp(float amount);

	private:
		DirectX::XMFLOAT2 m_viewport{ 1280, 720 };

		DirectX::XMFLOAT2 m_moveInput{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 m_playerPos{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 m_camPos{ 0.0f, 0.0f };

		std::vector<Enemy> m_enemies;
		std::vector<Projectile> m_projectiles;
		std::vector<ExpGem> m_expGems;

		mutable std::vector<EnemyRenderItem> m_enemyViewCache;
		mutable std::vector<ProjectileRenderItem> m_projectileViewCache;
		mutable std::vector<ExpGemRenderItem> m_expGemViewCache;

		float m_playerRadius = 16.0f;
		float m_moveSpeed = 240.0f;
		float m_magnetRadius = 140.0f;
		float m_magnetSpeed = 420.0f;

		float m_exp = 0.0f;
		float m_nextLevelExp = 30.0f;
		int m_level = 1;

		float m_elapsedTime = 0.0f;
		float m_spawnTimer = 0.0f;
		float m_spawnInterval = 1.0f;
		float m_fireTimer = 0.0f;
		float m_fireInterval = 0.35f;
		float m_projectileSpeed = 520.0f;
		float m_projectileRange = 700.0f;
	};
}