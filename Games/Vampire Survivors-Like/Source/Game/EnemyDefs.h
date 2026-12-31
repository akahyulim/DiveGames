#pragma once

#include <stdint.h>

#include "Graphics/Types.h"

namespace Vsl
{
	enum class eEnemyType : uint8_t
	{
		Grunt = 0,
		Runner,
		Tank,
		Count
	};

	struct EnemyData
	{
		float radius;
		float speed;
		float maxHp;
		float expValue;
		Dive::Color color;
	};

	constexpr std::size_t kEnemyTypeCount = static_cast<std::size_t>(eEnemyType::Count);

	inline const EnemyData kEnemyDatas[kEnemyTypeCount] = {
		{ 16.0f, 110.0f, 30.0f, 10.0f, Dive::Color::Red },
		{ 12.0f, 185.0f, 18.0f, 8.0f, Dive::Color::Orange },
		{ 26.0f,  65.0f, 110.0f, 35.0f, Dive::Color::Magenta }
	};

	constexpr const EnemyData& GetEnemyData(eEnemyType type)
	{
		const auto index = static_cast<std::size_t>(type);
		return kEnemyDatas[index < kEnemyTypeCount ? index : 0];
	}
}