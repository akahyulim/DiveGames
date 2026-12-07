#pragma once
#include "Scene.h"
#include "Graphics/TextureManager.h"

namespace Sokoban
{
	class LoadScene : public Scene
	{
	public:
		LoadScene(const GameContext& context);
		~LoadScene() override;

		bool Initialize() override;
		void Cleanup() override;

		void Update(float deltaTime) override;

		void Render() override;
		void RenderUI() override;

	private:
	};
}