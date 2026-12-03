#pragma once
#include "Scene.h"
#include "Graphics/TextureManager.h"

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
		Dive::TextureHandle m_hTitle;
		DirectX::XMUINT2 m_size;
	};
}