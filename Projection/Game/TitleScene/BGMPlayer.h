/**
 * @file    BGMPlayer.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/30
 *
 * @brief   ヘッダ概要
 */
#pragma once

#include "Components/World/WorldComponentBase.h"
#include "GameObject/Interface/IComponentOwner.h"

/**
 * @brief クラス概要
 */
class BGMPlayer : public RHEngine::WorldComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);

public:

	/// @name ライフサイクル
	/// @{
	
	BGMPlayer(RHEngine::IComponentOwner* own);
	~BGMPlayer() = default;

	/// @}
	
	void Start() override;
};

