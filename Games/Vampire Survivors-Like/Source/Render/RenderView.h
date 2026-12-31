#pragma once

#include <cstddef>
#include <DirectXMath.h>

#include "../Game/EnemyDefs.h"

namespace Vsl
{
	struct EnemyRenderItem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		eEnemyType type = eEnemyType::Grunt;
		bool flash = false;
	};

	struct ProjectileRenderItem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		float radius = 6.0f;
	};

	enum class eMeleeDir : uint8_t
	{
		Up = 0,
		Down,
		Left,
		Right
	};

	struct MeleeSwingRenderItem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		DirectX::XMFLOAT2 halfExtents{ 42.0f, 24.0f };
		eMeleeDir dir = eMeleeDir::Right;
		int level = 1;
		float lifeRatio = 1.0f; // life / maxLife (0.0 ~ 1.0)
	};

	struct ExpGemRenderItem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		float radius = 6.0f;
	};

	struct RenderView
	{
		uint32_t elapsedTime = 0;

		DirectX::XMFLOAT2 camPos{ 0.0f ,0.0f };
		DirectX::XMFLOAT2 playerPos{ 0.0f ,0.0f };
		float playerRadius = 16.0f;
		int playerLevel = 1;
		bool playerFlash = false;
		bool playerInvuln = false;
		float playerHpRatio = 1.0f;

		const EnemyRenderItem* enemies = nullptr;
		std::size_t enemyCount = 0;

		const ProjectileRenderItem* projectiles = nullptr;
		std::size_t projectileCount = 0;

		const ExpGemRenderItem* expGems = nullptr;
		std::size_t expGemCount = 0;

		const MeleeSwingRenderItem* meleeSwings = nullptr;
		std::size_t meleeSwingCount = 0;
	};
}