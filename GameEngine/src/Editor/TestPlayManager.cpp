/**
 * @file    SceneEditor.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/16
 */

#include "pch.h"
#include "TestPlayManager.h"

#ifdef ENGINE_GUI

#include "Editor/Saver/ObjectSaver.h"
#include "Editor/Loader/ObjectLoader.h"

RHEngine::TestPlayManager::TestPlayManager(AssetManager& assetManager)
	: m_data{}
	, m_assetManager{ assetManager }
	, m_isPlaying{ false }
{}

void RHEngine::TestPlayManager::Play(Scene* pScene)
{
	if (!pScene || m_isPlaying) return;

	// シーンのリセット
	Reset(pScene);

	// プレイモードへ変更
	pScene->SetUpdateMode(UpdateMode::Play);

	m_isPlaying = true;
}

void RHEngine::TestPlayManager::Stop(Scene* pScene)
{
	if (!pScene || !m_isPlaying) return;

	// ローダーを作成
	ObjectLoader loader(m_assetManager);

	// シーンの終了処理
	pScene->Finalize(SceneResetMode::All);

	// データをロード
	loader.LoadScene(m_data, pScene);

	// エディットモードへ移行
	pScene->SetUpdateMode(UpdateMode::Edit);

	// シーンの開始処理
	pScene->Initialize();

	// メモリ確保のためデータキャッシュを解放
	m_data = {};

	m_isPlaying = false;
}

void RHEngine::TestPlayManager::Reset(Scene* pScene)
{
	// セーバーを作成
	ObjectSaver saver(m_assetManager);

	// シーンを保存
	m_data = saver.SaveScene(pScene);

	// シーンの再読み込み
	pScene->Finalize(SceneResetMode::All);

	ObjectLoader loader(m_assetManager);
	loader.LoadScene(m_data, pScene);

	pScene->Initialize();
}

#endif 
