/**
 * @file    PlaySceneManager.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/07/08
 */

#include "pch.h"
#include "PlaySceneManager.h"

#include "Player/Player.h"
#include "Camera/TPSCamera.h"
#include "Camera/CameraCorrection.h"

#include "Input/InputSystem.h"
#include "Scene/Scene.h"

#include "Effect/ClearEffect.h"

PlaySceneManager::PlaySceneManager(RHEngine::IComponentOwner* own)
	: WorldComponentBase(own)
	, m_camera{}
	, m_player{}
	, m_dimentionManager{}
	, m_eventIds{}
{
	ADD_PROPERTY(PlaySceneManager, m_camera);
	ADD_PROPERTY(PlaySceneManager, m_player);
	ADD_PROPERTY(PlaySceneManager, m_dimentionManager);
}

void PlaySceneManager::Awake()
{
	// 次元管理の初期化
	m_dimentionManager.Initialize();

	// 開始イベントの追加
	m_eventIds.push_back(
	RHEngine::EventBus<GamePlayEvent>::Register(
		GamePlayEvent::Start,
		[this]() {
			if (!m_player) return;

			// Playerをアクティブ化
			if (auto* p = m_player->GetComponent<Player>())
			{
				p->SetActive(true);
			}
		}
	));

	// ゴールイベントの追加
	m_eventIds.push_back(
		RHEngine::EventBus<GamePlayEvent>::Register(
			GamePlayEvent::Goal,
			[this]()
			{
				// クリアUIの出現
				if (auto* clear = GetComponent<ClearEffect>())
				{
					clear->SetActive(true);
				}
			}
		));
}

void PlaySceneManager::OnDestroy()
{
	// イベントの削除
	for (auto& id : m_eventIds)
	{
		RHEngine::EventBus<GamePlayEvent>::Remove(id);
	}

	// 次元管理の終了
	m_dimentionManager.Finalize();
}

void PlaySceneManager::Start()
{
	// プレイヤーを非アクティブにしておく
	if (m_player)
	{
		if (auto p = m_player->GetComponent<Player>()) p->SetActive(false);
	}
}

void PlaySceneManager::Update(const RHEngine::GameTimer& gameTimer)
{
	gameTimer;

	m_dimentionManager.Update();

	// Qキーで次元の変更
	if (RHEngine::Input::Custom::GetButtonDown("ChangeDimention"))
	{
		m_dimentionManager.RequestDimentionChange();
	}
}
