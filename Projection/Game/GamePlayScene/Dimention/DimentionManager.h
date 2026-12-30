/**
 * @file    DimentionManager.h
 * @author  Hoshino Ryunosuke
 * @date    2026/06/06
 *
 * @brief   次元変更管理クラス
 */
#pragma once

#include "Common/Property/PropertyObject.h"
#include "GameObject/GameObject.h"

#include "../Camera/ProjectionSmoothCamera.h"
#include "../Player/Player.h"
#include "Dimention.h"
#include "DimentionPreview.h"

/**
 * @brief 次元変更を管理する
 */
class DimentionManager : public RHEngine::PropertyObject
{
private:
	/**
	 * @brief 状態を表す列挙型
	 */
	enum State
	{
		World2D,	///< 2D世界
		World3D,	///< 3D世界
		Preview,	///< 2Dプレビューを表示中
		ChangeTo2D,	///< 3Dから2Dへ変化中
		ChangeTo3D,	///< 2Dから3Dへ変化中
	};

private:

	// カメラ参照
	RHEngine::Ref<ProjectionSmoothCamera> m_camera;

	// カメラオブジェクト
	RHEngine::Ref<RHEngine::GameObject> m_cameraObject;

	// プレイヤー参照
	RHEngine::Ref<Player> m_player;

	// プレビューの表示担当
	DimentionPreview m_dimentionPreview;

	// 現在の状態
	State m_nowState;

	// 変更前のタイムスケール値
	float m_oldTimeScale;

public:

	DimentionManager();
	~DimentionManager() = default;

	// 初期化関数
	void Initialize();

	// 更新関数
	void Update();

	// 終了時関数
	void Finalize();

	// 次元変更のリクエストを受け取る関数
	void RequestDimentionChange();

	// 次元を切り替える関数
	void ChangeDimention(float changeTime = 1.0f);

	bool GetIs2D() const { return (m_nowState == State::World2D); }

	// 切り替え中か調べる関数
	bool IsChanging() const
	{
		return m_nowState == State::ChangeTo2D || m_nowState == State::ChangeTo3D || m_nowState == State::Preview;
	}

private:

	// 世界を2次元へ変更する関数
	void WorldTo2D();

	// 世界を3次元へ変更する関数
	void WorldTo3D();

	// カメラ設定を変更する関数
	void ApplyCameraSettings(Dimention dimention);
};
