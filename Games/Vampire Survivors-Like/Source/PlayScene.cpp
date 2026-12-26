#include "PlayScene.h"
#include "Input/Input.h"

namespace Vsl
{
	PlayScene::PlayScene(const GameContext& context)
		: m_gameContext(context)
	{
	}
	
	bool PlayScene::Initialize()
	{
		if (!m_renderer.Initialize(m_gameContext.renderer))
			return false;

		return true;
	}

	void PlayScene::Update(float dt)
	{
		auto input = m_gameContext.input;

		DirectX::XMFLOAT2 move{ 0.0f, 0.0f };
		if (input->KeyPress(DIK_W)) move.y += 1.0f;
		if (input->KeyPress(DIK_S)) move.y -= 1.0f;
		if (input->KeyPress(DIK_D)) move.x += 1.0f;
		if (input->KeyPress(DIK_A)) move.x -= 1.0f;

		m_play.SetMoveInput(move);
		m_play.Update(dt);
		//m_renderer.Update(dt);
	}

	void PlayScene::Render()
	{
		auto view = m_play.GetRenderView();
		m_renderer.Render(view);
	}

	void PlayScene::RenderUI()
	{
		
	}
}