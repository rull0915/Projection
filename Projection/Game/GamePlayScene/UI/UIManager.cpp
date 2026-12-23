/**
 * @file    UIManager.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/23
 */

#include "pch.h"
#include "UIManager.h"

UIManager::UIManager(RHEngine::IComponentOwner* own)
	: WorldComponentBase(own)
	, m_counterTexts{}
	, m_playerComponent{}
{
	ADD_PROPERTY(UIManager, m_counterTexts);
	ADD_PROPERTY(UIManager, m_playerComponent);
}

void UIManager::Start()
{
}

void UIManager::Update(const RHEngine::GameTimer&)
{
	// プレイヤーがいなければ何もしない
	if (!m_playerComponent) return;

	// 文字列を作成
	std::string counterStr = std::to_string(m_playerComponent->GetChangeCount());

	// 全てのテキストを変更
	for (auto& text : m_counterTexts)
	{
		text->SetText(counterStr);
	}
}
