/**
 * @file    CatmullRomComponent.h
 * @author  Hoshino Ryunosuke
 * @date    2026/05/27
 *
 * @brief   Catmull–Romスプライン補間をするコンポーネント
 */

#pragma once

#include "GameObject/Interface/IComponentOwner.h"
#include "PathBase.h"

/**
 * @brief Catmull-Romスプライン補間
 */
class CatmullRomComponent : public PathBase
{
public:
	DECLARE_COMPONENT_TYPE(PathBase);

private:

	// ループフラグ
	bool m_isLoop;

	// オフセット
	DirectX::SimpleMath::Vector3 m_offset;

	// 各点
	DirectX::SimpleMath::Vector3 m_p0;
	DirectX::SimpleMath::Vector3 m_p1;
	DirectX::SimpleMath::Vector3 m_p2;
	DirectX::SimpleMath::Vector3 m_p3;

public:

	CatmullRomComponent(RHEngine::IComponentOwner* own);
	~CatmullRomComponent() = default;

	void DebugRender(RHEngine::Renderer& renderer) override;

	// 値を取得する関数
	DirectX::SimpleMath::Vector3 GetValue(float ratio) override;

	// 接線ベクトルを返す関数
	DirectX::SimpleMath::Vector3 GetTangent(float ratio) override;
};
