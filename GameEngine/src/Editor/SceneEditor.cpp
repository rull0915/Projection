/**
 * @file    SceneEditor.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/07/05
 */

#include "pch.h"

#ifdef ENGINE_GUI

#include "Editor/SceneEditor.h"

#include "System/WindowManager.h"
#include "Scene/SceneManager.h"
#include "TestPlayManager.h"

#include "Input/MouseInput.h"
#include "Input/KeyInput.h"
#include "Editor/Saver/ObjectSaver.h"

#include "Assets/EngineDefaultAssets.h"
#include "Assets/Types/Texture.h"
#include "GameObject/GameObject.h"

namespace RHEngine
{
	// コンストラクタ
	SceneEditor::SceneEditor(Scene* pScene, AssetManager& assetManager, ID3D11Device* pDevice)
		: m_pScene{ pScene }
		, m_isActive{ false }
		, m_testPlayManager{ std::make_unique<TestPlayManager>(assetManager) }
		, m_gui{ m_pScene, assetManager, [this]() { TestPlay(); }, [this]() { PlayStop(); } }
		, m_sceneView{ std::make_unique<RenderTarget>() }
		, m_sceneViewCamera{}
		, m_assetManager{ assetManager }
		, m_oldMouseMode{}
	{
		// シーンビューの作成
		m_sceneView->Create(
			pDevice, WindowManager::Instance().GetWidth(), WindowManager::Instance().GetHeight()
		);

		// カメラの初期化
		m_sceneViewCamera.Initialize();

		// Projection行列の更新
		m_sceneViewCamera.UpdateView();
		m_sceneViewCamera.UpdateProj();
	}

	SceneEditor::~SceneEditor()
	{}

	// 初期化関数
	void SceneEditor::Initialize()
	{
		// GUIのリセット
		m_gui.Reset();

		// シーンのリセット
		m_testPlayManager->Reset(m_pScene);

		// エディットモードへ
		m_pScene->SetUpdateMode(UpdateMode::Edit);

		// アクティブ化
		m_isActive = true;

		// マウスの表示を設定
		Input::Mouse::SetMouseVisible(true);
		Input::Mouse::SetMode(DirectX::Mouse::MODE_ABSOLUTE);

		// ウィンドウに描画するためシーン描画をオフ
		SceneManager::Instance().SetDrawScene(false);
	}

	void SceneEditor::Finalize()
	{
		// GUIのリセット
		m_gui.Reset();

		// テストプレイの終了
		m_testPlayManager->Stop(m_pScene);

		// プレイモードへ
		m_pScene->SetUpdateMode(UpdateMode::Play);

		// 非アクティブ化
		m_isActive = false;

		// マウスの表示を設定
		Input::Mouse::SetMouseVisible(true);
		Input::Mouse::SetMode(DirectX::Mouse::MODE_ABSOLUTE);

		// シーン描画のオン
		SceneManager::Instance().SetDrawScene(true);
	}

	// 更新関数
	void SceneEditor::Update(const GameTimer& gameTimer)
	{
		if (!m_isActive) return;

		gameTimer;

		// ロゴアセットを取得
		auto logo = m_assetManager.GetAssetFromUUID<Texture>(DefaultAsset::ENGINE_LOGO_SPRITE);

		// ツールバーの表示
		m_gui.DrawToolBar(logo->Get(), m_testPlayManager->IsPlaying());

		// ドッキング領域の描画
		m_gui.DrawDockingArea();

		// 3つのウィンドウを描画
		m_gui.DrawWindows();

		// パフォーマンスウィンドウを描画
		m_gui.DrawPerformanceWindow();

		// シーンビューを描画
		bool canMove = m_gui.DrawSceneView(m_sceneView->GetShaderResourceView(), &m_sceneViewCamera);
		
		// ゲームビューを描画
		bool clickedGameView = m_gui.DrawGameView(m_pScene->GetGameView());

		// シーンビューカメラ
		m_sceneViewCamera.SetMovable(canMove);

		// カメラの更新
		m_sceneViewCamera.Update();

		// ビュー行列の更新
		m_sceneViewCamera.UpdateView();

		// 実行中なら
		if (m_testPlayManager->IsPlaying())
		{
			// Escapeが入力されたらマウスを絶対モードに
			if (Input::Key::GetDown(Input::Key::Code::Escape))
			{
				// 今の状態を保持
				m_oldMouseMode = Input::Mouse::GetMode();

				// 変更
				Input::Mouse::SetMode(DirectX::Mouse::Mode::MODE_ABSOLUTE);
			}

			// ゲームビューがクリックされたら元に戻す
			if (clickedGameView)
			{
				Input::Mouse::SetMode(m_oldMouseMode);
			}
		}
	}

	void SceneEditor::Render(Renderer& renderer)
	{
		// シーンビューを描画

		// 描画用コンテキストを用意
		RenderContext ctx;

		ctx.backColor = WindowManager::Instance().GetBackGroundColor();
		ctx.target = m_sceneView.get();
		ctx.clearTarget = true;
		ctx.cameraData = m_sceneViewCamera.GetData();

		// 選択中のオブジェクトを取得
		GameObject* pSelected = dynamic_cast<GameObject*>(m_gui.GetSelected());

		// 描画
		m_pScene->DrawOnceCamera(ctx, renderer, true, pSelected);
	}

	void SceneEditor::OnWindowSizeChanged(int width, int height)
	{
		width, height;

		// シーンビューカメラの射影行列を再構築する
		m_sceneViewCamera.UpdateProj();
	}

	void SceneEditor::TestPlay()
	{
		// GUIリセット
		m_gui.Reset();

		m_testPlayManager->Play(m_pScene);
	}

	void SceneEditor::PlayStop()
	{
		// GUIリセット
		m_gui.Reset();

		m_testPlayManager->Stop(m_pScene);
	}
}	// namespace RHEngine

#endif // ENGINE_GUI
