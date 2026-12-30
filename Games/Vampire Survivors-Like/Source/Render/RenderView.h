#pragma once

#include <cstddef>
#include <DirectXMath.h>

namespace Vsl
{
	struct EnemyRenderItem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		float radius = 16.0f;
		bool flash = false;
	};

	struct ProjectileRenderItem
	{
		DirectX::XMFLOAT2 pos{ 0.0f, 0.0f };
		float radius = 6.0f;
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

		const EnemyRenderItem* enemies = nullptr;
		std::size_t enemyCount = 0;

		const ProjectileRenderItem* projectiles = nullptr;
		std::size_t projectileCount = 0;

		const ExpGemRenderItem* expGems = nullptr;
		std::size_t expGemCount = 0;
	};
}