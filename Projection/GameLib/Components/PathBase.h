/**
 * @file    PathBase.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/29
 *
 * @brief   パスクラスの基底
 */

#pragma once

#include "Components/World/WorldComponentBase.h"
#include "GameObject/Interface/IComponentOwner.h"
#include "Components/Interface/IDebugRenderable.h"

/**
 * @brief クラス概要
 */
class PathBase : public RHEngine::WorldComponentBase, public RHEngine::IDebugRenderable
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);

public:

	/// @name ライフサイクル
	/// @{
	
	PathBase(RHEngine::IComponentOwner* own);
	~PathBase() = default;

	/// @}

	virtual void DebugRender(RHEngine::Renderer&) override {};

	// 値を取得する関数
	virtual DirectX::SimpleMath::Vector3 GetValue(float ratio) = 0;

	// 接線ベクトルを返す関数
	virtual DirectX::SimpleMath::Vector3 GetTangent(float ratio) = 0;
};

