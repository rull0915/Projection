/**
 * @file    Mirror.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/02
 *
 * @brief   カメラを操作し疑似鏡を作るコンポーネント
 */

#pragma once

#include "Components/World/WorldComponentBase.h"

#include "Components/World/Transform/Transform.h"
#include "Components/World/Camera/Derived/StandardCamera.h"

/**
 * @brief 
 */
class Mirror : public RHEngine::WorldComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);

private:

	// 自身のトランスフォーム
	RHEngine::Transform* m_pOwnTransform;

	// メインカメラのトランスフォーム
	RHEngine::Ref<RHEngine::Transform> m_mainCameraTransform;

	// 疑似鏡のカメラ
	RHEngine::Ref<RHEngine::StandardCamera> m_mirrorCamera;
	RHEngine::Transform* m_mirrorCameraTransform;

public:
	Mirror(RHEngine::IComponentOwner* own);
	~Mirror() = default;

	void Start() override;

	void Update(const RHEngine::GameTimer& gameTimer) override;
};
