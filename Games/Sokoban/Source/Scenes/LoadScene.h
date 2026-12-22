#pragma once
#include "Scene.h"
#include "../Play/GamePlay.h"
#include "../Play/GameRenderer.h"
#include "Graphics/TextureManager.h"
#include "Graphics/SpriteAnimation.h"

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
	};
}