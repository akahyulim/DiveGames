#pragma once
#include "Scene.h"
#include "../Play/GamePlay.h"
#include "../Play/GameRenderer.h"
#include "Graphics/TextureManager.h"
#include "Graphics/SpriteAnimation.h"

namespace Dive
{
	class Sound;
};

namespace Sokoban
{
	class LoadScene : public Scene
	{
	public:
		LoadScene(const GameContext& context);
		~LoadScene() override;

		bool Initialize() override;
		void Cleanup() override;

		void Update(float dt) override;

		void Render() override;
		void RenderUI() override;

	private:	
		GamePlay m_gamePlay;
		GameRenderer m_gameRenderer;
		
		int m_selectedStage = 0;

		Dive::Sound* m_movedSound = nullptr;
		Dive::Sound* m_pushedBoxSound = nullptr;
	};
}