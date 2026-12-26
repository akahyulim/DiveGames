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

	struct RenderView
	{
		DirectX::XMFLOAT2 camPos{ 0.0f ,0.0f };
		DirectX::XMFLOAT2 playerPos{ 0.0f ,0.0f };
		float playerRadius = 16.0f;

		const EnemyRenderItem* enemies = nullptr;
		std::size_t enemyCount = 0;
	};
}