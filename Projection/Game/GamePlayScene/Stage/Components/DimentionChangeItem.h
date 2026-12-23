/**
 * @file    DimentionChangeItem.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/23
 *
 * @brief   次元変更回数を増やすアイテム
 */
#pragma once

#include "Components/World/WorldComponentBase.h"
#include "GameObject/Interface/IComponentOwner.h"

/**
 * @brief 次元変更を増やすアイテム
 */
class DimentionChangeItem : public RHEngine::WorldComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);
	
private:

	/** @brief 既にプレイヤーと衝突した後かどうか */
	bool m_hitted;

public:

	DimentionChangeItem(RHEngine::IComponentOwner* own);
	~DimentionChangeItem() = default;

	void OnTriggerEnter(RHEngine::HitContact& contact) override;
};
