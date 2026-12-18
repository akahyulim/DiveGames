#pragma once
#include <DirectXMath.h>

namespace Dive
{
	namespace Math
	{
		bool XMINT2Equal(const DirectX::XMINT2& a, const DirectX::XMINT2& b);
		bool XMUINT2Equal(const DirectX::XMUINT2& a, const DirectX::XMUINT2& b);

		bool XMFLOAT3Equal(const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b, float epsilon = 1e-6f);
		bool XMFLOAT4Equal(const DirectX::XMFLOAT4& a, const DirectX::XMFLOAT4& b, float epsilon = 1e-6f);
		bool XMFLOAT4X4Equal(const DirectX::XMFLOAT4X4& a, const DirectX::XMFLOAT4X4& b, float epsilon = 1e-6f);

		bool XMMatrixEqual(const DirectX::XMMATRIX& a, const DirectX::XMMATRIX& b);
		bool XMMatrixNearEqual(const DirectX::XMMATRIX& a, const DirectX::XMMATRIX& b, float epsilon = 1e-5f);

		DirectX::XMFLOAT3 CalcuBiTangent(const DirectX::XMFLOAT3& normal, const DirectX::XMFLOAT3& tangent);

		DirectX::XMFLOAT3 QuaternionToDegrees(const DirectX::XMFLOAT4& quaternion);
		DirectX::XMFLOAT4 DegreesToQuaternion(const DirectX::XMFLOAT3& degrees);
		DirectX::XMFLOAT3 QuaternionToRadians(const DirectX::XMFLOAT4& quaternion);
		DirectX::XMFLOAT4 RadiansToQuaternion(const DirectX::XMFLOAT3& radians);

		DirectX::XMFLOAT3 GetPositionFromTransform(const DirectX::XMFLOAT4X4& transform);
		DirectX::XMFLOAT4 GetRotationFromTransform(const DirectX::XMFLOAT4X4& transform);
		DirectX::XMFLOAT3 GetScaleFromTransform(const DirectX::XMFLOAT4X4& transform);
	}
}