#pragma once
#include "Scene.h"
#include "../Play/GamePlay.h"
#include "../Play/GameRenderer.h"
#include "Graphics/TextureManager.h"
#include "Graphics/SpriteAnimation.h"

namespace Sokoban
{
	class PlayScene : public Scene
	{
	public:
		PlayScene(const GameContext& context)
			: Scene(context) {
		}
		~PlayScene() = default;

		bool Initialize();
		void Cleanup();

		void Update(float dt);

		void Render();
		void RenderUI();

	private:
		void renderHud(const InfoSnapshot& snapshot);
		void showPauseDialogBox();
		void showClearDialogBox(const InfoSnapshot& snapshot);
		void showCompleteDialogBox(const InfoSnapshot& snapshot);

	private:
		GamePlay m_gamePlay;
		GameRenderer m_gameRenderer;

		Dive::TextureHandle m_lifeImage = Dive::INVALID_TEXTURE_HANDLE;

		eDialogType m_dialogType = eDialogType::None;
	};
}