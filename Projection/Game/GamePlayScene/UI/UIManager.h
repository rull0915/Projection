/**
 * @file    UIManager.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/23
 *
 * @brief   UI管理コンポーネント
 */
#pragma once

#include "Components/World/WorldComponentBase.h"
#include "GameObject/Interface/IComponentOwner.h"
#include "GameObject/GameObject.h"
#include "Components/UI/Graphics/TextUI.h"
#include "Game/GamePlayScene/Player/Player.h"

/**
 * @brief UI管理コンポーネント
 */
class UIManager : public RHEngine::WorldComponentBase
{
public:
	DECLARE_COMPONENT_TYPE(WorldComponentBase);

private:

	// カウンターを表示するテキスト
	std::vector<RHEngine::Ref<RHEngine::TextUI>> m_counterTexts;

	// プレイヤーコンポーネント
	RHEngine::Ref<Player> m_playerComponent;

public:

	UIManager(RHEngine::IComponentOwner* own);
	~UIManager() = default;

	void Start() override;

	void Update(const RHEngine::GameTimer& gameTimer) override;
};
