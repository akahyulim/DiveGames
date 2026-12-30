#include "Graphics/Graphics.h"
#include "Graphics/ConstantBuffer.h"
#include "Graphics/VertexBuffer.h"
#include "Graphics/IndexBuffer.h"
#include "Graphics/InputLayout.h"
#include "Core/Common.h"
#include "Core/LogManager.h"
#include "Core/Window.h"
#include <assert.h>

namespace Dive
{
	namespace
	{
		constexpr UINT DV_BACKBUFFER_COUNT = 3;
		constexpr UINT DV_REFRESHRATE_NUMERATOR = 60;
		constexpr UINT DV_REFRESHRATE_DENOMINATOR = 1;
		constexpr DXGI_FORMAT DV_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;

		D3D11_PRIMITIVE_TOPOLOGY ConvertToDXTopology(ePrimitiveTopology topology)
		{
			switch (topology)
			{
			case ePrimitiveTopology::PointList:						return D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;
			case ePrimitiveTopology::LineList:						return D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
			case ePrimitiveTopology::LineStrip:						return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
			case ePrimitiveTopology::TriangleList:					return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			case ePrimitiveTopology::TriangleStrip:					return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
			case ePrimitiveTopology::PatchList_3_ControlPoints:		return D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST;
			default:												return D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
			}
		}

		DXGI_FORMAT ConvertToDXGIFormat(eFormat format)
		{
			switch (format)
			{
			case eFormat::R16_UINT:					return DXGI_FORMAT_R16_UINT;
			case eFormat::R32_UINT:					return DXGI_FORMAT_R32_UINT;
			case eFormat::R32_FLOAT:				return DXGI_FORMAT_R32_FLOAT;
			case eFormat::R32G32_FLOAT:				return DXGI_FORMAT_R32G32_FLOAT;
			case eFormat::R32G32B32_FLOAT:			return DXGI_FORMAT_R32G32B32_FLOAT;
			case eFormat::R8G8B8A8_UNORM:			return DXGI_FORMAT_R8G8B8A8_UNORM;
			case eFormat::R8G8B8A8_UNORM_SRGB:		return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
			case eFormat::D24_UNORM_S8_UINT:		return DXGI_FORMAT_D24_UNORM_S8_UINT;
			default:								return DXGI_FORMAT_UNKNOWN;
			}
		}
	}

	Graphics::Graphics(Window* window, bool vSync)
		: m_window(window),
		m_vSync(vSync)
	{
		auto width = window->GetWidth();
		auto height = window->GetHeight();

		DV_LOG(Graphics, info, "Initializing DirectX 11 Graphics System (Resolution:{}x{}, VSync: {})...",
			width, height, m_vSync ? "True" : "False");

		HRESULT hr = ::D3D11CreateDevice(
			nullptr,
			D3D_DRIVER_TYPE_HARDWARE,
			nullptr,
			0,
			nullptr,
			0,
			D3D11_SDK_VERSION,
			m_device.GetAddressOf(),
			nullptr,
			m_deviceContext.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create D3D11 device. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
			return;
		}
		DV_LOG(Graphics, info, "D3D11 device and device context created successfully.");

		Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
		hr = m_device.As(&dxgiDevice);
		if (FAILED(hr) || !dxgiDevice)
		{
			DV_LOG(Graphics, err, "Failed to query IDXGIDevice. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
			return;
		}

		Microsoft::WRL::ComPtr<IDXGIAdapter> dxgiAdapter;
		hr = dxgiDevice->GetAdapter(dxgiAdapter.GetAddressOf());
		if (FAILED(hr) || !dxgiAdapter)
		{
			DV_LOG(Graphics, err, "Failed to get DXGI adapter. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
			return;
		}

		Microsoft::WRL::ComPtr<IDXGIFactory> dxgiFactory;
		hr = dxgiAdapter->GetParent(IID_PPV_ARGS(dxgiFactory.GetAddressOf()));
		if (FAILED(hr) || !dxgiFactory)
		{
			DV_LOG(Graphics, err, "Failed to get DXGI factory. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
			return;
		}

		DXGI_SWAP_CHAIN_DESC swapChainDesc{};
		swapChainDesc.BufferDesc.Width = 0;
		swapChainDesc.BufferDesc.Height = 0;
		swapChainDesc.BufferDesc.Format = DV_FORMAT;
		swapChainDesc.BufferDesc.RefreshRate.Numerator = 0;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = 0;
		swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
		swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = DV_BACKBUFFER_COUNT;
		swapChainDesc.OutputWindow = window->GetWindowHandle();
		swapChainDesc.Windowed = TRUE;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

		hr = dxgiFactory->CreateSwapChain(m_device.Get(), &swapChainDesc, m_swapChain.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create DXGI swap chain. (HRESULT: {})", ErrorUtils::ToVerbose(hr));
			return;
		}
		DV_LOG(Graphics, info, "DXGI swap chain created successfully.");

		if (!createBackbufferResources(width, height))
		{
			DV_LOG(Graphics, err, "Failed to generate backbuffer.");
			return;
		}

		m_width = width;
		m_height = height;

		DV_LOG(Graphics, info, "Graphics system initialization completed successfully.");
	}

	Graphics::~Graphics()
	{
		DV_LOG(Graphics, info, "Shutting down Graphics system...");

		m_backbufferRTV.Reset();
		m_backbufferDSV.Reset();
		m_swapChain.Reset();
		m_deviceContext.Reset();
		m_device.Reset();

		DV_LOG(Graphics, info, "Graphics system shut down successfully.");
	}

	bool Graphics::IsValid() const
	{
		return m_device != nullptr &&
			m_deviceContext != nullptr &&
			m_swapChain != nullptr &&
			m_backbufferRTV != nullptr &&
			m_backbufferDSV != nullptr;
	}

	void Graphics::SetBackbuffer()
	{
		SetViewport(m_width, m_height);
		m_deviceContext->OMSetRenderTargets(1, m_backbufferRTV.GetAddressOf(), m_backbufferDSV.Get());
	}

	void Graphics::ClearBackbuffer()
	{
		{
			m_currentVS = nullptr;
			m_currentHS = nullptr;
			m_currentDS = nullptr;
			m_currentPS = nullptr;
			m_currentCS = nullptr;

			m_currentIL = nullptr;

			m_currentDSS = nullptr;
			m_currentRS = nullptr;
			m_currentBS = nullptr;

			m_currentTopology = ePrimitiveTopology::None;
		}

		m_deviceContext->ClearDepthStencilView(m_backbufferDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

		float clearColor[] = { 0.0f, 0.0f, 0.0f, 0.0f };
		m_deviceContext->ClearRenderTargetView(m_backbufferRTV.Get(), clearColor);
	}

	void Graphics::ResizeBackbuffer(uint32_t width, uint32_t height)
	{
		if (width == 0 || height == 0)
			return;

		if (m_width == width && m_height == height)
			return;

		DV_LOG(Graphics, info, "Resizing backbuffer resources from {}x{} to {}x{}...", m_width, m_height, width, height);

		if (!createBackbufferResources(width, height))
		{
			DV_LOG(Graphics, err, "Failed to recreate backbuffer resources for {}x{}.", width, height);
			return;
		}

		m_width = width;
		m_height = height;
		DV_LOG(Graphics, info, "Backbuffer resources successfully recreated for resolution {}x{}.", width, height);
	}

	void Graphics::SwapBuffers()
	{
		m_swapChain->Present(m_vSync ? 1 : 0, 0);
	}

	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> Graphics::CreateDepthStencilState(const D3D11_DEPTH_STENCIL_DESC& desc)
	{
		Microsoft::WRL::ComPtr<ID3D11DepthStencilState> state;

		auto hr = m_device->CreateDepthStencilState(&desc, state.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create DepthStencilState: {}", ErrorUtils::ToVerbose(hr));
			return nullptr;
		}

		return state;
	}

	Microsoft::WRL::ComPtr<ID3D11RasterizerState> Graphics::CreateRasterizerState(const D3D11_RASTERIZER_DESC& desc)
	{
		Microsoft::WRL::ComPtr<ID3D11RasterizerState> state;

		auto hr = m_device->CreateRasterizerState(&desc, state.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create RasterizerState: {}", ErrorUtils::ToVerbose(hr));
			return nullptr;
		}

		return state;
	}

	Microsoft::WRL::ComPtr<ID3D11BlendState> Graphics::CreateBlendState(const D3D11_BLEND_DESC& desc)
	{
		Microsoft::WRL::ComPtr<ID3D11BlendState> state;

		auto hr = m_device->CreateBlendState(&desc, state.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create BlendState: {}", ErrorUtils::ToVerbose(hr));
			return nullptr;
		}

		return state;
	}

	Microsoft::WRL::ComPtr<ID3D11SamplerState> Graphics::CreateSamplerState(const D3D11_SAMPLER_DESC& desc)
	{
		Microsoft::WRL::ComPtr<ID3D11SamplerState> state;

		auto hr = m_device->CreateSamplerState(&desc, state.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create SamplerState: {}", ErrorUtils::ToVerbose(hr));
			return nullptr;
		}

		return state;
	}

	void Graphics::UpdateBuffer(ID3D11Buffer* cbuffer, const void* data, uint32_t size)
	{
		D3D11_MAPPED_SUBRESOURCE mappedResource = {};

		auto hr = m_deviceContext->Map(
			static_cast<ID3D11Resource*>(cbuffer),
			0,
			D3D11_MAP_WRITE_DISCARD,
			0,
			&mappedResource
		);

		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to map constant/vertex buffer: {}", ErrorUtils::ToVerbose(hr));
			return;
		}

		memcpy(mappedResource.pData, data, size);

		m_deviceContext->Unmap(static_cast<ID3D11Resource*>(cbuffer), 0);
	}

	void Graphics::SetVertexBuffer(VertexBuffer* vb, uint32_t slot)
	{
		ID3D11Buffer* rawBuffer = vb ? vb->GetRawBuffer() : nullptr;
		UINT stride = vb ? static_cast<UINT>(vb->GetStride()) : 0;
		UINT offset = 0;

		m_deviceContext->IASetVertexBuffers(slot, rawBuffer == nullptr ? 0 : 1, &rawBuffer, &stride, &offset);
	}

	void Graphics::SetVertexBuffers(uint32_t startSlot, std::span<VertexBuffer*> vbs)
	{
		if (vbs.empty())
			return;

		constexpr uint32_t MaxBuffers = 8;
		uint32_t count = static_cast<uint32_t>(vbs.size());

		assert(count <= MaxBuffers && "Too many vertex buffers to bind at once!");

		ID3D11Buffer* rawBuffers[MaxBuffers];
		UINT strides[MaxBuffers];
		UINT offsets[MaxBuffers];

		for (uint32_t i = 0; i < count; ++i)
		{
			VertexBuffer* vb = vbs[i];
			if (vb)
			{
				rawBuffers[i] = vb->GetRawBuffer();
				strides[i] = static_cast<UINT>(vb->GetStride());
				offsets[i] = 0;
			}
			else
			{
				rawBuffers[i] = nullptr;
				strides[i] = 0;
				offsets[i] = 0;
			}
		}

		m_deviceContext->IASetVertexBuffers(startSlot, count, rawBuffers, strides, offsets);
	}

	void Graphics::SetIndexBuffer(IndexBuffer* ib)
	{
		ID3D11Buffer* rawBuffer = ib ? ib->GetRawBuffer() : nullptr;
		DXGI_FORMAT format = ib ? ConvertToDXGIFormat(ib->GetFormat()) : DXGI_FORMAT_UNKNOWN;

		m_deviceContext->IASetIndexBuffer(rawBuffer, format, 0);
	}

	void Graphics::SetConstantBuffer(eShaderStage stage, uint32_t slot, ID3D11Buffer* const* ppBuffer)
	{
		switch (stage)
		{
		case eShaderStage::VS:
			m_deviceContext->VSSetConstantBuffers(slot, 1, ppBuffer);
			break;
		case eShaderStage::HS:
			m_deviceContext->HSSetConstantBuffers(slot, 1, ppBuffer);
			break;
		case eShaderStage::DS:
			m_deviceContext->DSSetConstantBuffers(slot, 1, ppBuffer);
			break;
		case eShaderStage::GS:
			m_deviceContext->GSSetConstantBuffers(slot, 1, ppBuffer);
			break;
		case eShaderStage::PS:
			m_deviceContext->PSSetConstantBuffers(slot, 1, ppBuffer);
			break;
		case eShaderStage::CS:
			m_deviceContext->CSSetConstantBuffers(slot, 1, ppBuffer);
			break;
		}
	}

	void Graphics::SetDepthStencilState(ID3D11DepthStencilState* dss, uint32_t stencilRef)
	{
		if (m_currentDSS != dss)
		{
			m_currentDSS = dss;
			m_deviceContext->OMSetDepthStencilState(dss ? m_currentDSS : nullptr, stencilRef);
		}
	}

	void Graphics::SetRasterizerState(ID3D11RasterizerState* rs)
	{
		if (m_currentRS != rs)
		{
			m_currentRS = rs;
			m_deviceContext->RSSetState(rs ? m_currentRS : nullptr);
		}
	}

	void Graphics::SetBlendState(ID3D11BlendState* bs, const float* blendFactor, uint32_t sampleMask)
	{
		if (m_currentBS != bs)
		{
			m_currentBS = bs;
			m_deviceContext->OMSetBlendState(bs ? m_currentBS : nullptr, blendFactor, sampleMask);
		}
	}

	void Graphics::SetVertexShader(VertexShader* vs)
	{
		if (vs != m_currentVS)
		{
			m_currentVS = vs;
			m_deviceContext->VSSetShader(vs ? *vs : nullptr, nullptr, 0);
		}
	}

	void Graphics::SetHullShader(HullShader* hs)
	{
		if (hs != m_currentHS)
		{
			m_currentHS = hs;
			m_deviceContext->HSSetShader(hs ? *hs : nullptr, nullptr, 0);
		}
	}

	void Graphics::SetDomainShader(DomainShader* ds)
	{
		if (ds != m_currentDS)
		{
			m_currentDS = ds;
			m_deviceContext->DSSetShader(ds ? *ds : nullptr, nullptr, 0);
		}
	}

	void Graphics::SetPixelShader(PixelShader* ps)
	{
		if (ps != m_currentPS)
		{
			m_currentPS = ps;
			m_deviceContext->PSSetShader(ps ? *ps : nullptr, nullptr, 0);
		}
	}

	void Graphics::SetComputeShader(ComputeShader* cs)
	{
		if (cs != m_currentCS)
		{
			m_currentCS = cs;
			m_deviceContext->CSSetShader(cs ? *cs : nullptr, nullptr, 0);
		}
	}

	void Graphics::SetInputLayout(InputLayout* il)
	{
		if (il != m_currentIL)
		{
			m_currentIL = il;
			m_deviceContext->IASetInputLayout(*il);
		}
	}

	void Graphics::SetShaderResourceView(eShaderStage stage, uint32_t slot, ID3D11ShaderResourceView* const* ppSrv)
	{
		ID3D11ShaderResourceView* nullSrv = nullptr;

		switch (stage)
		{
		case eShaderStage::VS:
			m_deviceContext->VSSetShaderResources(slot, 1, ppSrv != nullptr ? ppSrv : &nullSrv);
			break;
		case eShaderStage::DS:
			m_deviceContext->DSSetShaderResources(slot, 1, ppSrv != nullptr ? ppSrv : &nullSrv);
			break;
		case eShaderStage::PS:
			m_deviceContext->PSSetShaderResources(slot, 1, ppSrv != nullptr ? ppSrv : &nullSrv);
			break;
		case eShaderStage::CS:
			m_deviceContext->CSSetShaderResources(slot, 1, ppSrv != nullptr ? ppSrv : &nullSrv);
			break;
		}
	}

	void Graphics::SetShaderResourceViews(eShaderStage stage, uint32_t startSlot, uint32_t count, ID3D11ShaderResourceView* const* srvs)
	{
		if (count == 0 || srvs == nullptr)
			return;

		switch (stage)
		{
		case eShaderStage::VS:
			m_deviceContext->VSSetShaderResources(startSlot, count, srvs);
			break;
		case eShaderStage::HS:
			m_deviceContext->HSSetShaderResources(startSlot, count, srvs);
			break;
		case eShaderStage::DS:
			m_deviceContext->DSSetShaderResources(startSlot, count, srvs);
			break;
		case eShaderStage::GS:
			m_deviceContext->GSSetShaderResources(startSlot, count, srvs);
			break;
		case eShaderStage::PS:
			m_deviceContext->PSSetShaderResources(startSlot, count, srvs);
			break;
		case eShaderStage::CS:
			m_deviceContext->CSSetShaderResources(startSlot, count, srvs);
			break;
		}
	}

	void Graphics::SetTopology(ePrimitiveTopology topology)
	{
		if (m_currentTopology != topology)
		{
			m_currentTopology = topology;
			m_deviceContext->IASetPrimitiveTopology(ConvertToDXTopology(m_currentTopology));
		}
	}

	void Graphics::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
	{
		D3D11_VIEWPORT vp{};
		vp.TopLeftX = static_cast<FLOAT>(x);
		vp.TopLeftY = static_cast<FLOAT>(y);
		vp.Width = static_cast<FLOAT>(width);
		vp.Height = static_cast<FLOAT>(height);
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;

		m_deviceContext->RSSetViewports(1, &vp);
	}

	void Graphics::SetViewport(const Viewport& vp)
	{
		D3D11_VIEWPORT d3d11_vp{};
		d3d11_vp.TopLeftX = vp.topLeftX;
		d3d11_vp.TopLeftY = vp.topLeftY;
		d3d11_vp.Width = vp.width;
		d3d11_vp.Height = vp.height;
		d3d11_vp.MinDepth = vp.minDepth;
		d3d11_vp.MaxDepth = vp.maxDepth;

		m_deviceContext->RSSetViewports(1, &d3d11_vp);
	}

	void Graphics::SetViewport(uint32_t width, uint32_t height)
	{
		D3D11_VIEWPORT vp{};
		vp.TopLeftX = static_cast<FLOAT>(0.0f);
		vp.TopLeftY = static_cast<FLOAT>(0.0f);
		vp.Width = static_cast<FLOAT>(width);
		vp.Height = static_cast<FLOAT>(height);
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;

		m_deviceContext->RSSetViewports(1, &vp);
	}

	void Graphics::SetViewport()
	{
		D3D11_VIEWPORT vp{};
		vp.TopLeftX = static_cast<FLOAT>(0.0f);
		vp.TopLeftY = static_cast<FLOAT>(0.0f);
		vp.Width = static_cast<FLOAT>(m_width);
		vp.Height = static_cast<FLOAT>(m_height);
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;

		m_deviceContext->RSSetViewports(1, &vp);
	}

	void Graphics::BeginRenderPass(const RenderPassDesc& desc)
	{
		std::vector<ID3D11RenderTargetView*> rtvs;
		for (const auto& rtDesc : desc.renderTargetDescs)
		{
			rtvs.push_back(rtDesc.RenderTargetView);

			if (rtDesc.AccessType == eLoadAccessOp::Clear)
			{
				m_deviceContext->ClearRenderTargetView(
					rtDesc.RenderTargetView,
					rtDesc.ClearColor
				);
			}
		}

		ID3D11DepthStencilView* dsv = nullptr;
		if (desc.depthStencilDesc.has_value())
		{
			dsv = desc.depthStencilDesc->DepthStencilView;

			if (desc.depthStencilDesc->AccessType == eLoadAccessOp::Clear)
			{
				m_deviceContext->ClearDepthStencilView(
					dsv,
					desc.depthStencilDesc->ClearFlags,
					desc.depthStencilDesc->Depth,
					desc.depthStencilDesc->Stencil
				);
			}
		}

		m_deviceContext->OMSetRenderTargets(
			static_cast<UINT>(rtvs.size()),
			rtvs.data(),
			dsv
		);
	}

	void Graphics::EndRenderPass()
	{
		m_deviceContext->OMSetRenderTargets(0, nullptr, nullptr);
	}

	void Graphics::Draw(uint32_t vertexCount, uint32_t startVertexLocation)
	{
		m_deviceContext->Draw(vertexCount, startVertexLocation);
	}

	void Graphics::DrawIndexed(uint32_t indexCount, uint32_t startIndexLocation, int32_t baseVertexLocation)
	{
		m_deviceContext->DrawIndexed(indexCount, startIndexLocation, baseVertexLocation);
	}

	bool Graphics::createBackbufferResources(uint32_t width, uint32_t height)
	{
		m_deviceContext->OMSetRenderTargets(0, nullptr, nullptr);

		if (m_backbufferRTV)
			m_backbufferRTV.Reset();

		if (m_backbufferDSV)
			m_backbufferDSV.Reset();

		HRESULT hr = m_swapChain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to resize swap chain buffers: {}", ErrorUtils::ToVerbose(hr));
			return false;
		}

		Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
		hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)backBuffer.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to get swap chain back buffer texture: {}", ErrorUtils::ToVerbose(hr));
			return false;
		}

		hr = m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, m_backbufferRTV.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create back buffer RTV: {}", ErrorUtils::ToVerbose(hr));
			return false;
		}

		D3D11_TEXTURE2D_DESC depthDesc = {};
		depthDesc.Width = width;
		depthDesc.Height = height;
		depthDesc.MipLevels = 1;
		depthDesc.ArraySize = 1;
		depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depthDesc.SampleDesc.Count = 1;
		depthDesc.SampleDesc.Quality = 0;
		depthDesc.Usage = D3D11_USAGE_DEFAULT;
		depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		depthDesc.CPUAccessFlags = 0;
		depthDesc.MiscFlags = 0;

		Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
		hr = m_device->CreateTexture2D(&depthDesc, nullptr, depthStencilBuffer.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create depth stencil buffer texture: {}", ErrorUtils::ToVerbose(hr));
			return false;
		}

		hr = m_device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, m_backbufferDSV.GetAddressOf());
		if (FAILED(hr))
		{
			DV_LOG(Graphics, err, "Failed to create back buffer DSV: {}", ErrorUtils::ToVerbose(hr));
			return false;
		}

		return true;
	}
}