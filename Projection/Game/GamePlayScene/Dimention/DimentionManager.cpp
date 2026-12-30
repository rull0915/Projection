/**
 * @file    DimentionManager.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/06/06
 */

#include "pch.h"
#include "DimentionManager.h"

#include "Settings/WorldSetting2D.h"
#include "GameObject/GameObject.h"
#include "ChangeColliderComponent.h"
#include "Scene/Scene.h"
#include "Scene/ComponentRegister.h"
#include "Scene/SceneManager.h"

#include "Game/GamePlayScene/Camera/TPSCamera.h"
#include "Game/GamePlayScene/Camera/CameraCorrection.h"
#include "Settings/TimeSettings.h"

// コンストラクタ
DimentionManager::DimentionManager()
	: m_camera{}
	, m_cameraObject{}
	, m_player{}
	, m_dimentionPreview{}
	, m_nowState{ State::World3D }
	, m_oldTimeScale{ RHEngine::TimeSettings::Instance().GetTimeScale() }
{
	using ThisClass = DimentionManager;

	ADD_PROPERTY(ThisClass, m_camera);
	ADD_PROPERTY(ThisClass, m_cameraObject);
	ADD_PROPERTY(ThisClass, m_player);
	ADD_PROPERTY(ThisClass, m_dimentionPreview);
}

void DimentionManager::Initialize()
{
	// プレビューの初期化
	m_dimentionPreview.Initialize();

	// コールバックの設定
	m_dimentionPreview.SetOnAccept(
		[this]() 
		{
			m_nowState = State::World3D;
			ChangeDimention(); 
		}
	);
	m_dimentionPreview.SetOnCancel(
		[this]()
		{
			// タイムスケールを戻す
			RHEngine::TimeSettings::Instance().SetTimeScale(m_oldTimeScale);

			m_nowState = State::World3D;

			// カメラを再開
			ApplyCameraSettings(Dimention::Perspective);
		}
	);
}

void DimentionManager::Update()
{
	m_dimentionPreview.Update();

	// 今の状態によって分岐
	switch (m_nowState)
	{
		// 2Dへ変更中の時
	case DimentionManager::ChangeTo2D:

		// カメラの変更が終わったら
		if (m_camera && !m_camera->IsChanging())
		{
			// 世界を変更
			WorldTo2D();

			m_nowState = State::World2D;

			// タイムスケールを戻す
			RHEngine::TimeSettings::Instance().SetTimeScale(m_oldTimeScale);
		}

		break;
	case DimentionManager::ChangeTo3D:

		// カメラの変更が終わったら
		if (m_camera && !m_camera->IsChanging())
		{
			m_nowState = State::World3D;
			
			// タイムスケールを戻す
			RHEngine::TimeSettings::Instance().SetTimeScale(m_oldTimeScale);
		}

		break;
	default:
		break;
	}
}

void DimentionManager::Finalize()
{
	// プレビューの終了
	m_dimentionPreview.Finalize();
}

void DimentionManager::RequestDimentionChange()
{
	// 切り替え中なら対応不可
	if (IsChanging()) return;

	// 各オブジェクトが設定されてなければ何もしない
	if (!m_camera || !m_player) return;

	// 切り替え中なら何もしない
	if (m_camera->IsChanging()) return;

	LOG_DEBUG("次元切り替え開始");

	// プレイヤーを取得
	auto pPlayer = m_player->GetComponent<Player>();

	// 取得できない場合対応不可
	if (!pPlayer) return;

	// 3Dから2Dへの切り替え時
	if (m_nowState == State::World3D)
	{
		// プレイヤーに切り替え回数が残っていなければ対応不可
		if (pPlayer->GetChangeCount() <= 0) return;

		// プレビューを表示
		m_dimentionPreview.RequestChangeDimention();
		m_nowState = State::Preview;

		// カメラを止める
		ApplyCameraSettings(Dimention::Orthographic);

		// タイムスケールを0に
		m_oldTimeScale = RHEngine::TimeSettings::Instance().GetTimeScale();
		RHEngine::TimeSettings::Instance().SetTimeScale(0.0f);
	}
	// 2Dから3Dの切り替え時
	else
	{
		ChangeDimention();
	}
}

void DimentionManager::ChangeDimention(float changeTime)
{
	// カメラが設定されてなければ何もしない
	if (!m_camera) return;

	// 切り替え中なら何もしない
	if (m_camera->IsChanging()) return;

	// カメラの投影モードを変更
	m_camera->ChangeProjectionMode(changeTime);

	// 状態の変更
	switch (m_nowState)
	{
		// 現在が2D (3dへ切り替え時)
	case State::World2D:
		m_nowState = State::ChangeTo3D;
		WorldTo3D();
		ApplyCameraSettings(Dimention::Perspective);
		break;
		// 現在が3D (2Dへ切り替え時)
	case State::World3D:
		if (auto pPlayer = m_player->GetComponent<Player>())
		{
			m_nowState = State::ChangeTo2D;
			ApplyCameraSettings(Dimention::Orthographic);

			// プレイヤーの次元変更回数を減らす
			pPlayer->SetChangeCount(pPlayer->GetChangeCount() - 1);
		}
		break;
	default:
		break;
	}
}

void DimentionManager::WorldTo2D()
{
	// 2次元世界の軸方向をカメラ基準に変更
	RHEngine::WorldSetting2D::Instance().SetAxis(m_camera->GetInverseView().Right(), m_camera->GetInverseView().Up());

	RHEngine::Scene* pScene = RHEngine::SceneManager::Instance().GetCurrentScene();

	// 管理しているコンポーネントの切り替え関数を呼び出す
	for (auto& component : pScene->GetComponentRegister()->GetAllComponents<ChangeColliderComponent>())
	{
		static_cast<ChangeColliderComponent*>(component)->Change3DTo2D();
	}

	m_player->ChangeDimention(Dimention::Orthographic);
}

void DimentionManager::WorldTo3D()
{
	RHEngine::Scene* pScene = RHEngine::SceneManager::Instance().GetCurrentScene();

	// 管理しているコンポーネントの切り替え関数を呼び出す
	for (auto& component : pScene->GetComponentRegister()->GetAllComponents<ChangeColliderComponent>())
	{
		static_cast<ChangeColliderComponent*>(component)->Change2DTo3D();
	}

	m_player->ChangeDimention(Dimention::Perspective);
}

void DimentionManager::ApplyCameraSettings(Dimention dimention)
{
	bool is3D = dimention == Dimention::Perspective;

	auto pTransform = m_camera->GetComponent<RHEngine::Transform>();

	// TPSをアクティブ化
	m_camera->GetComponent<TPSCamera>()->SetActive(is3D);
	m_camera->GetComponent<CameraCorrection>()->SetActive(is3D);

	if (is3D)
	{
		pTransform->SetParent(nullptr);
	}
	else
	{
		pTransform->SetParent(m_player->GetComponent<RHEngine::Transform>());
	}
}
