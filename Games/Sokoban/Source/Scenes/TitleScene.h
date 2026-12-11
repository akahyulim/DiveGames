#pragma once
#include "Scene.h"
#include "Graphics/TextureManager.h"

namespace Dive
{
	class Sound;
}

namespace Sokoban
{
	class TitleScene : public Scene
	{
	public:
		TitleScene(const GameContext& context);
		~TitleScene() override;

		bool Initialize() override;
		void Cleanup() override;

		void Update(float deltaTime) override;

		void Render() override;
		void RenderUI() override;

	private:
		Dive::TextureHandle m_hTitle = Dive::INVALID_TEXTURE_HANDLE;
		DirectX::XMUINT2 m_size = {0, 0};

		const Dive::Sound* m_menuSelectSound = nullptr;
	};
}