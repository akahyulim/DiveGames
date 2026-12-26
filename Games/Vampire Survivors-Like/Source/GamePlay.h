#pragma once
#include <cstdint>
#include <vector>
#include <DirectXMath.h>
#include "RenderView.h"

namespace Vsl
{
	class GamePlay
	{
		struct Enemy
		{
			DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
			float radius = 16.0f;
			float speed = 110.0f;
			float hp = 30.0f;
			float flashTimer = 0.0f;
			bool alive = false;
		};

	public:
		GamePlay() = default;
		~GamePlay() = default;

		void SetMoveInput(const DirectX::XMFLOAT2& dir);
		void Update(float dt);

		RenderView GetRenderView() const;

		const DirectX::XMFLOAT2& GetCamPos() const { return m_camPos; }
		const DirectX::XMFLOAT2& GetPlayerPos() const { return m_playerPos; }
		
	private:
		void updatePlayer(float dt);
		void updateSpawn(float dt);
		void updateEnemies(float dt);

		Enemy* acquireEnemySlot();
		void spawnEnemyOutsideView();

	private:
		DirectX::XMFLOAT2 m_moveInput{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 m_camPos{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 m_playerPos{ 0.0f, 0.0f };
		float m_playerRadius = 16.0f;
		float m_moveSpeed = 240.0f;

		std::vector<Enemy> m_enemies;
		float m_spawnTimer = 0.0f;
		float m_spawnInterval = 1.0f;

		mutable std::vector<EnemyRenderItem> m_enemyViewCache;
	};
}