#pragma once
#include <vector>
#include <cstdint>
#include <DirectXMath.h>
#include <filesystem>
#include "Graphics/TextureManager.h"

namespace Sokoban
{
	const std::filesystem::path dir = "Assets/Textures/kenney_sokoban-pack/PNG/Default size";

	namespace TileType
	{
		constexpr uint8_t Empty = 0;
		constexpr uint8_t Wall = 1;
		constexpr uint8_t Floor = 2;
	}

	struct Stage
	{
		DirectX::XMINT2 size;
		std::vector<uint8_t> gridTiles;

		Dive::TextureHandle wall;
		Dive::TextureHandle path;
		Dive::TextureHandle crate;
		Dive::TextureHandle goal;
		Dive::TextureHandle activatedGoal;

		DirectX::XMINT2 playerPos;
		std::vector<DirectX::XMINT2> cratePosList;
		std::vector<DirectX::XMINT2> goalPosList;
	};

	inline Stage LevelOne()
	{
		Stage stage;
		stage.size = { 7, 11 };

		stage.gridTiles =
		{
			1,  1,  1,  1,  1,  1,  1,
			1,  2,  2,	2,	2,	2,	1,
			1,  2,	2,	2,	2,	2,	1,
			1,  2,	2,	2,  1,	2,  1,
			1,  2,	1,	2,	1,	2,	1,
			1,  2,	1,	2,  1,	2,  1,
			1,  2,	1,	2,	1,	2,	1,
			1,  2,  1,	2,	2,	2,	1,
			1,  2,  2,  2,  2,  2,  1,
			1,  2,  2,  2,  2,	2,  1,
			1,  1,  1,  1,  1,	1,  1,
		};

		stage.goalPosList = {
			{5, 3},
			{5, 4},
			{5, 5},
			{3, 4},
			{3, 5},
			{3, 6},
			{1, 6},
			{1, 7}
		};
		stage.cratePosList = { 
			{1, 2}, 
			{2, 2}, 
			{4, 2}, 
			{2, 3}, 
			{2, 8}, 
			{3, 8}, 
			{4, 8}, 
			{4, 7} 
		};
		stage.playerPos = { 3, 5 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_01.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_06.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_03.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_02.png");

		return stage;
	}

	inline Stage LevelTwo()
	{
		Stage stage;
		stage.size = { 8, 10 };
		
		stage.gridTiles =
		{
			0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 0, 1, 1, 2, 1,
			0, 0, 0, 0, 1, 2, 2, 1,
			0, 0, 0, 0, 1, 2, 2, 1,
			0, 0, 0, 1, 1, 2, 2, 1,
			1, 1, 1, 1, 2, 2, 2, 1,
			1, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 1, 2, 2, 1,
			1, 1, 2, 2, 2, 2, 2, 1,
			0, 1, 1, 1, 1, 1, 1, 1
		};
		stage.goalPosList =
		{
			{ 6, 1 },
			{ 1, 7 },
			{ 2, 8 },
			{ 5, 8 }
		};
		stage.cratePosList =
		{
			{ 2, 7 },
			{ 5, 6 },
			{ 6, 6 },
			{ 5, 3 }
		};
		stage.playerPos = { 5, 5 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_02.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_05.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_03.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_03.png");

		return stage;
	}

	inline Stage LevelThree()
	{
		Stage stage;
		stage.size = { 7, 10 };
		
		stage.gridTiles =
		{
			1, 1, 1, 1, 1, 1, 1,
			1, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1,
			1, 1, 2, 2, 2, 1, 1,
			0, 0, 1, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 1, 1,
			0, 1, 1, 2, 2, 2, 1,
			0, 1, 2, 2, 2, 1, 1,
			0, 1, 2, 2, 2, 2, 1,
			0, 1, 1, 1, 1, 1, 1,
		};
		
		stage.goalPosList =
		{
			{ 1, 1 },
			{ 3, 2 },
			{ 3, 6 }
		}; 
		stage.cratePosList =
		{
			{ 3, 3 },
			{ 3, 4 },
			{ 4, 7 }
		};
		stage.playerPos = { 4, 5 };
		
		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_03.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_06.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_03.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_04.png");

		return stage;
	}

	inline Stage LevelFour()
	{
		Stage stage;
		stage.size = { 7, 10 };
		
		stage.gridTiles =
		{
			0, 1, 1, 1, 1, 1, 0,
			0, 1, 2, 2, 2, 1, 1,
			0, 1, 2, 2, 2, 2, 1,
			1, 1, 2, 2, 2, 1, 1,
			1, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 1, 1,
			1, 2, 2, 2, 2, 1, 0,
			1, 1, 1, 1, 1, 1, 0,
		};
		
		stage.goalPosList =
		{
			{ 1, 8 },
			{ 2, 6 },
			{ 4, 6 },
			{ 5, 6 },
			{ 5, 4 }
		};
		stage.cratePosList =
		{
			{ 3, 2 },
			{ 4, 2 },
			{ 4, 4 },
			{ 4, 5 },
			{ 5, 5 }
		};
		stage.playerPos = { 3, 5 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_03.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}
}