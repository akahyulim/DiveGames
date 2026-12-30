#pragma once

#include "../App/Application.h"
#include "../Game/GamePlay.h"
#include "../Render/GameRenderer.h"

namespace Vsl
{
	enum class eDialogType
	{
		None,
		Pause,
		StageClear,
		GameComplete
	};

	class PlayScene
	{
	public:
		PlayScene(const GameContext& context);
		~PlayScene() = default;

		bool Initialize();

		void Update(float dt);

		void Render();
		void RenderUI();

		void OnResize(float width, float height);

	private:
		void showPauseDialogBox();

	private:
		GameContext m_gameContext;

		GamePlay m_play;
		GameRenderer m_renderer;

		eDialogType m_dialogType = eDialogType::None;
	};
}