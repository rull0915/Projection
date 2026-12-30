/**
 * @file    ControllerUI.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/30
 *
 * @brief   コントローラー接続時のみ表示するUI
 */
#pragma once

#include "Components/Both/BothComponentBase.h"
#include "GameObject/Interface/IComponentOwner.h"

#include "GameObject/GameObject.h"

/**
 * @brief クラス概要
 */
class ControllerUI : public RHEngine::BothComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(BothComponentBase);

private:

	/** @brief 表示切替対象のオブジェクト一覧 */
	std::vector<RHEngine::Ref<RHEngine::GameObject>> m_targets;

	/** @brief 1f前の接続状況 */
	bool m_oldConnnected;

public:

	/// @name ライフサイクル
	/// @{
	
	ControllerUI(RHEngine::IComponentOwner* own);
	~ControllerUI() = default;

	/// @}
	
	void Start() override;

	void Update(const RHEngine::GameTimer& gameTimer) override;
};

