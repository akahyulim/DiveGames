#pragma once
#include "Application.h"
#include "GamePlay.h"
#include "GameRenderer.h"

namespace Vsl
{
	class PlayScene
	{
	public:
		PlayScene(const GameContext& context);
		~PlayScene() = default;

		bool Initialize();

		void Update(float dt);

		void Render();
		void RenderUI();

	private:
		GameContext m_gameContext;

		GamePlay m_play;
		GameRenderer m_renderer;
	};
}