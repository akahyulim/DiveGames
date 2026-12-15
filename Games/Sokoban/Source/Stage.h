#pragma once
#include <vector>
#include <cstdint>
#include <filesystem>
#include "Graphics/TextureManager.h"

namespace Sokoban
{
	const std::filesystem::path dir = "Assets/Textures/kenney_sokoban-pack";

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
		DirectX::XMINT2 playerPos;
		std::vector<DirectX::XMINT2> cratePosList;
		std::vector<DirectX::XMINT2> goalPosList;

		Dive::TextureHandle wall;
		Dive::TextureHandle path;
		Dive::TextureHandle crate;
		Dive::TextureHandle goal;
		Dive::TextureHandle activatedGoal;
	};

	inline Stage LevelOne()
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
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_28.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_03.png");

		return stage;
	}

	inline Stage LevelTwo()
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
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_27.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_02.png");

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
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_29.png");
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
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelFive()
	{
		Stage stage;
		stage.size = { 19, 11 };

		stage.gridTiles =
		{
			0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 1, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 1, 2, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 1, 2, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 1, 2, 1, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 2, 2, 2, 1, 2, 1, 1, 2, 1, 1, 1, 1, 1, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 1, 1, 1, 1, 2, 1, 1, 1, 2, 1, 2, 1, 1, 2, 2, 2, 2, 1,
			0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
		};

		stage.goalPosList =
		{
			{16, 6},	{17, 6},
			{16, 7},	{17, 7},
			{16, 8},	{17, 8}
		};
		stage.cratePosList =
		{
			{2, 7},
			{5, 2}, {5, 4}, {5, 7},
			{7, 3}, {7, 4}
		};
		stage.playerPos = { 11, 8 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelSix()
	{
		Stage stage;
		stage.size = { 14, 10 };

		stage.gridTiles =
		{
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0,
			1, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 1, 1, 1,
			1, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 1, 2, 1, 1, 1, 1, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 1,
			1, 2, 2, 2, 2, 1, 2, 1, 2, 2, 2, 2, 1, 1,
			1, 1, 1, 1, 1, 1, 2, 1, 1, 2, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		};

		stage.goalPosList =
		{
			{1, 1}, {2, 1},
			{1, 2}, {2, 2},
			{1, 3}, {2, 3},
			{1, 4}, {2, 4},
			{1, 5}, {2, 5},
		};
		stage.cratePosList =
		{
			{4, 7}, {6, 3}, {7, 2}, {7, 7}, {9, 6},
			{9, 7}, {10, 2}, {10, 5}, {11, 6}, {11, 7}
		};
		stage.playerPos = { 7, 4 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelSeven()
	{
		Stage stage;
		stage.size = { 17, 10 };

		stage.gridTiles =
		{
			0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 1, 2, 2, 1, 1, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 2, 2, 1, 0, 0,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 2, 1, 1, 1,
			1, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		};

		stage.goalPosList =
		{
			{1, 6}, {1, 8}, {2, 6}, {2, 7}, {2, 8},
			{3, 6}, {3, 7}, {3, 8}, {4, 6}, {4, 7}, {4, 8}
		};
		stage.cratePosList =
		{
			{9, 7}, {10, 2}, {10, 3}, {10, 4}, {10, 5}, {10, 6},
			{12, 2}, {12, 4}, {12, 7}, {13, 3}, {13, 6}
		};
		stage.playerPos = { 14, 1 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelEight()
	{
		Stage stage;
		stage.size = { 12, 11 };

		stage.gridTiles =
		{
			1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0,
			1, 2, 2, 2, 2, 1, 0, 1, 1, 2, 1, 1,
			1, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 1, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 1, 1, 1, 2, 1, 2, 2, 2, 1,
			1, 1, 1, 1, 2, 2, 2, 1, 2, 2, 2, 1,
			0, 0, 0, 1, 2, 2, 2, 1, 2, 2, 2, 1,
			0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1,
			0, 0, 0, 1, 2, 2, 1, 1, 2, 2, 2, 1,
			0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		};

		stage.goalPosList =
		{
			{1, 1}, {1, 2}, {1, 3}, {1, 4}, {1, 5},
			{2, 1}, {2, 2}, {2, 3}, {2, 4}, {2, 5}
		};
		stage.cratePosList =
		{
			{5, 6}, {5, 8}, {6, 7}, {8, 3}, {8, 6}, {8, 8},
			{9, 3}, {9, 4}, {9, 5}, {9, 7}
		};
		stage.playerPos = { 9, 1 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelNine()
	{
		Stage stage;
		stage.size = { 13, 12 };

		stage.gridTiles =
		{
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0,
			0, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1,
			1, 1, 2, 1, 2, 2, 1, 1, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 1,
			1, 1, 1, 2, 1, 1, 1, 1, 1, 2, 1, 1, 1,
			1, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 1, 0,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0,
			1, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 1, 0,
			1, 2, 2, 2, 2, 1, 0, 1, 2, 2, 2, 1, 0,
			1, 2, 2, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0,
			1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		};

		stage.goalPosList =
		{
			{8, 7}, {8, 8}, {8, 9},
			{9, 6}, {9, 7}, {9, 8}, {9, 9},
			{10, 6}, {10, 7}, {10, 8}, {10, 9},
		};
		stage.cratePosList =
		{
			{2, 6}, {2, 7}, {2, 9},
			{3, 4}, {3, 9},
			{4, 7},
			{5, 3},
			{6, 7},
			{9, 2}, {9, 5},
			{10, 2}
		};
		stage.playerPos = { 5, 2 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelTen()
	{
		Stage stage;
		stage.size = { 16, 16 };

		stage.gridTiles =
		{
			0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 1, 2, 2, 2, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 1,
			1, 1, 1, 2, 2, 1, 2, 1, 2, 2, 1, 1, 1, 1, 2, 1,
			1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 1, 2, 1, 2, 2, 2, 1, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
		};

		stage.goalPosList =
		{
			{3, 12}, {4, 12}, {5, 12}, {6, 12}, {7, 12}, {8, 12},
			{3, 13}, {4, 13}, {5, 13}, {6, 13}, {7, 13}, {8, 13},
			{3, 14}, {4, 14}, {5, 14}, {6, 14}, {7, 14}, {8, 14},
		};
		stage.cratePosList =
		{
			{3, 6},
			{4, 3}, {4, 5}, {4, 8},
			{5, 4}, {5, 6}, {5, 7},
			{7, 2}, {7, 3}, {7, 4}, {7, 6},
			{8, 7},
			{9, 8},
			{11, 2}, {11, 8},
			{12, 3},
			{13, 2}, {13, 8}
		};
		stage.playerPos = { 1, 6 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelEleven()
	{
		Stage stage;
		stage.size = { 17, 14 };

		stage.gridTiles =
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			0, 0, 0, 0, 0, 0, 1, 2, 2, 1, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 0, 0, 0, 0, 1, 1, 2, 1, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 0, 0, 0, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 1, 1, 0, 0, 0, 0,
			0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1,
			1, 1, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1,
			0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
		};

		stage.goalPosList =
		{
			{13, 1}, {14, 1}, {15, 1},
			{13, 2}, {14, 2}, {15, 2},
			{13, 3}, {15, 3},
			{13, 4}, {14, 4}, {15, 4},
			{13, 5}, {14, 5}, {15, 5}
		};
		stage.cratePosList =
		{
			{3, 10},
			{6, 9}, {6, 10},
			{7, 7}, {7, 11},
			{8, 7}, {8, 8}, {8, 9}, {8, 11},
			{9, 7},
			{10, 8}, {10, 11},
			{11, 10},
			{14, 10}
		};
		stage.playerPos = { 1, 10 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelTwelve()
	{
		Stage stage;
		stage.size = { 19, 16 };

		stage.gridTiles =
		{
			0, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 2, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 1, 1, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 2, 2, 2, 1,
			1, 1, 2, 1, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1,
			1, 2, 2, 1, 1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 1,
			1, 2, 2, 2, 1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1,
			1, 2, 2, 2, 1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1,
			1, 1, 1, 1, 1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1, 2, 1,
			0, 0, 0, 0, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 1, 2, 1,
			0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1,
			0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		};

		stage.goalPosList =
		{
			{2, 10}, {2, 11},
			{3, 10}, {3, 11},
			{15, 2}, {16, 2}, {17, 2},
			{15, 3}, {16, 3}, {17, 3},
			{15, 4}, {16, 4}, {17, 4},
			{15, 5}, {16, 5}, {17, 5},
			{15, 6}, {16, 6}, {17, 6},
			{15, 7}, {16, 7}, {17, 7},
			{15, 8}, {16, 8}, {17, 8},
			{16, 9}, {17, 9},
			{17, 10},
			{17, 11},
			{17, 12},
			{17, 13},
			{17, 14},
		};
		stage.cratePosList =
		{
			{2, 2}, {3, 2}, {7, 2}, {8, 2}, {11, 2}, {13, 2},
			{3, 3}, {4, 3}, {5, 3}, {11, 3},
			{2, 4}, {8, 4}, {9, 4}, {11, 4}, {12, 4},
			{9, 5},
			{8, 6}, {10, 6}, {12, 6},
			{9, 8}, {11, 8},
			{8, 9}, {9, 9}, {11, 9}, {13, 9},
			{9, 10}, 
			{8, 11}, {9, 11}, {10, 11}, {12, 11}, {13, 11}, {14, 11}
 		};
		stage.playerPos = { 2, 1 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}

	inline Stage LevelThirteen()
	{
		Stage stage;
		stage.size = { 19, 16 };

		stage.gridTiles =
		{
			0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
			0, 0, 0, 0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 1, 0,
			0, 0, 0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0,
			0, 0, 0, 1, 1, 2, 2, 2, 2, 1, 2, 1, 2, 1, 2, 2, 1, 1, 0,
			0, 0, 0, 1, 2, 2, 2, 2, 1, 2, 1, 2, 1, 2, 2, 2, 2, 1, 0,
			1, 1, 1, 1, 2, 2, 2, 1, 2, 2, 1, 2, 2, 2, 2, 1, 2, 1, 0,
			1, 2, 2, 1, 1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 0,
			1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 2, 1, 2, 1, 2, 1, 1, 0,
			1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1, 2, 2, 2, 1, 0, 0,
			1, 1, 1, 2, 2, 2, 2, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 0, 0,
			0, 0, 1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 1, 2, 1, 1, 1, 1, 1,
			0, 0, 1, 2, 2, 1, 2, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 2, 2, 1, 0, 0, 0, 1, 2, 2, 2, 1, 2, 2, 1,
			0, 0, 1, 2, 2, 1, 1, 1, 0, 0, 0, 1, 1, 2, 2, 2, 2, 2, 1,
			0, 0, 1, 2, 2, 1, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1, 1,
			0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0,
		};

		stage.goalPosList =
		{
			{7, 1}, {8, 1},
			{6, 2}, {7, 2},{8, 2},
			{ 5, 3 }, {6, 3}, {7, 3}, { 8, 3 },
			{4, 4}, {5, 4}, { 6, 4 }, {7, 4},
			{4, 5}, {5, 5}, {6, 5}
		};
		stage.cratePosList =
		{
			{8, 2}, {10, 2}, {15, 2},
			{7, 3}, {14, 3},
			{6, 4}, {14, 4},
			{3, 7}, {5, 7},
			{2, 8}, {6, 8},
			{3, 9}, {4, 9},
			{6, 10},
			{4, 11},
			{3, 12}
		};
		stage.playerPos = { 2, 7 };

		stage.wall = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_08.png");
		stage.path = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_01.png");
		stage.goal = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_30.png");
		stage.activatedGoal = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		stage.crate = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_05.png");

		return stage;
	}
}