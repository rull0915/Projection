/**
 * @file    Scene.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/02/17
 */

#include "pch.h"
#include "Scene/Scene.h"

// 各管理クラス
#include "Scene/UpdatePipeline.h"
#include "Scene/ComponentRegister.h"
#include "Scene/ObjectFinder.h"
#include "Managers/3DManagers/Ray/RaySystem.h"
#include "ReferenceRegistry.h"

// 各コンポーネント
#include "Components/ComponentBase.h"
#include "Components/Interface/IAssetDependent.h"

#include "Renderer/Renderer.h"
#include "Renderer/Shadow/ShadowRenderer.h"
#include "Timer/GameTimer.h"
#include "Scene/SceneRenderer.h"

#include "System/Render/GraphicsManager.h"
#include "System/WindowManager.h"
#include "Scene/ObjectFactory.h"
#include "Assets/Managers/AssetManager.h"

namespace RHEngine
{
	Scene::Scene(AssetManager& assetManager, GraphicsManager& graphicsManager)
		: m_updatePipeline{ std::make_unique<UpdatePipeline>(this) }
		, m_componentRegister{ std::make_unique<ComponentRegister>(m_updatePipeline.get()) }
		, m_objectFinder{ std::make_unique<ObjectFinder>(this) }
		, m_sceneRenderer{ std::make_unique<SceneRenderer>(this) }
		, m_objectFactory{ std::make_unique<ObjectFactory>(this, assetManager) }
		, m_referenceRegistry{ std::make_unique<ReferenceRegistry>() }
		, m_updateMode{ UpdateMode::Play }
		, m_assetManager{ assetManager }
		, m_graphicsManager{ graphicsManager }
		, m_sceneData{}
		, m_gameView{}
		, m_mainMaterial{}
	{
		// デバイスの取得
		ID3D11Device* device = m_graphicsManager.GetDeviceResources()->GetD3DDevice();

		// ゲームビューの作成
		m_mainWorld.Create(device, WindowManager::Instance().GetWidth(), WindowManager::Instance().GetHeight());
		m_gameView.Create(device, WindowManager::Instance().GetWidth(), WindowManager::Instance().GetHeight());

		// シャドウマップを作成
		m_shadowMap.Initialize(device, 2048, 2048);
	}

	// デストラクタ
	Scene::~Scene()
	{}

	void Scene::Initialize()
	{
		// 待機中の参照を解決
		for (auto& ref : m_waitingRefBases)
		{
			ResolveRef(ref);
		}

		m_waitingRefBases.clear();
	}

	void Scene::Update(const GameTimer& gameTimer)
	{
		// 各管理クラスの更新
		m_updatePipeline->Update(gameTimer, m_updateMode);

		// シーンデータの更新

		// ライトデータの更新
		m_updatePipeline->GetLightManager()->RebuildLightData();
		m_sceneData.lightData = m_updatePipeline->GetLightManager()->GetLightData();

		// 時間データの更新
		m_sceneData.timeData.time = gameTimer.GetTime();
		m_sceneData.timeData.elapsedTime = gameTimer.GetElapsedTime();

		// 描画準備
		PrepareRender();
	}

	void Scene::OnWindowSizeChanged(int width, int height)
	{
		// 画面全体に描画するRenderTargetのリサイズ
		m_mainWorld.Resize(width, height);
		m_gameView.Resize(width, height);

		// スクリーンサイズに依存するコンポーネントに通知
		for (auto i : m_componentRegister->GetScreenSizeDependents())
		{
			i->OnWindowSizeChanged(width, height);
		}
	}

	void Scene::PrepareRender()
	{
		// リセット
		m_renderContexts.clear();

		m_updatePipeline->GetCameraManager()->ReflectReserves();

		// 全カメラを取得
		for (auto& camera : m_updatePipeline->GetCameraManager()->GetObjects())
		{
			auto target = camera->GetRenderTarget();

			// RenderTargetが設定されていれば
			if (target != ERROR_HANDLE<RenderTargetAsset>)
			{
				// アセット本体を取得
				auto pRenderTargetAsset = m_assetManager.Get(target);
				if (!pRenderTargetAsset) continue;

				// 設定の反映
				pRenderTargetAsset->ApplySettings(m_graphicsManager.GetDeviceResources()->GetD3DDevice());

				// RenderContextを作成
				RenderContext& ctx = m_renderContexts.emplace_back();

				ctx.cameraData = camera->CreateCameraData();
				ctx.target = pRenderTargetAsset->GetRenderTarget();
				ctx.clearTarget = true;
				ctx.backColor = camera->GetBackColor();
			}
		}

		// メインカメラの取得
		auto mainCamera = m_updatePipeline->GetCameraManager()->GetMainCamera();

		if (mainCamera)
		{
			// RenderContextを作成
			RenderContext& ctx = m_renderContexts.emplace_back();

			ctx.cameraData = mainCamera->CreateCameraData();
			ctx.target = &m_mainWorld;
			ctx.clearTarget = true;
			ctx.backColor = mainCamera->GetBackColor();

			m_mainMaterial = mainCamera->GetMaterial();
		}

		// 影データの更新
		// @TODO : 複数ライト、スポットライト・ポイントライトへの対応
		// 初期実装は平行光源の0番目の身を扱います
		auto lightManager = m_updatePipeline->GetLightManager();
		LightComponent* dLight = lightManager->GetLight(LightType::Directional);

		// シャドウ描画用コンテキストの作成
		SceneCameraData camData = mainCamera ? mainCamera->CreateCameraData() : SceneCameraData{};
		m_sceneData.shadowData.lightCameraData = lightManager->GetLightData(camData, dLight, 2048.0f);
		m_sceneData.shadowData.shadowBias = 0.001f;	// @TODO : マジックナンバーの解消
	}

	void Scene::Render(Renderer& renderer, ShadowRenderer& shadowRenderer)
	{
		ID3D11DeviceContext* pContext = m_graphicsManager.GetDeviceResources()->GetD3DDeviceContext();

		// シャドウパスの描画
		{
			// シャドウ描画用コンテキストの作成
			ShadowRenderContext shadowCtx{};
			shadowCtx.cameraData = m_sceneData.shadowData.lightCameraData;
			shadowCtx.pShadowMap = &m_shadowMap;

			// シャドウパスの描画
			m_sceneRenderer->DrawShadowPass(pContext, shadowCtx, shadowRenderer);
		}

		// Test: シャドウマップ用スロットにバインド
		auto shadowMapSRV = m_shadowMap.GetSRV();
		pContext->PSSetShaderResources(10, 1, &shadowMapSRV);

		auto& sampler = m_graphicsManager.GetSamplerList().GetSampler(SamplerType::PointWrap);
		pContext->PSSetSamplers(10, 1, sampler.GetAddressOf());

		// 描画の開始
		renderer.Begin(m_sceneData);

		// ワールドパスの描画
		for (auto& ctx : m_renderContexts)
		{
			m_sceneRenderer->DrawWorldPass(pContext, ctx, renderer);
		}

		// Test: シャドウマップ用スロットをアンバインド
		ID3D11ShaderResourceView* nullSRV = nullptr;
		pContext->PSSetShaderResources(10, 1, &nullSRV);

		// メインカメラをフルスクリーン描画するcommandを発行
		renderer.SetMaterial(m_mainMaterial);
		renderer.Draw().Sprite().DrawFullScreen(m_mainWorld.GetShaderResourceView());
		renderer.SetMaterial(ERROR_HANDLE<MaterialAsset>);

		// 実行
		//renderer.ExecuteCommands();

		// UIパスの描画
		RenderContext ctx{};

		ctx.backColor = { 0, 0, 0, 0 };
		ctx.target = &m_gameView;
		ctx.clearTarget = true;
		ctx.cameraData = {};

		m_sceneRenderer->DrawUIPass(pContext, ctx, renderer);
	}

	void Scene::DrawOnceCamera(const RenderContext& data, Renderer& renderer, bool useShadow, GameObject* pSelected)
	{
		ID3D11DeviceContext* pContext = m_graphicsManager.GetDeviceResources()->GetD3DDeviceContext();

		if (useShadow)
		{
			// Test: シャドウマップ用スロットにバインド
			auto shadowMapSRV = m_shadowMap.GetSRV();
			pContext->PSSetShaderResources(10, 1, &shadowMapSRV);

			auto& sampler = m_graphicsManager.GetSamplerList().GetSampler(SamplerType::PointWrap);
			pContext->PSSetSamplers(10, 1, sampler.GetAddressOf());
		}

		// WorldPassの描画
		m_sceneRenderer->DrawWorldPass(pContext, data, renderer);

		// 選択中のオブジェクトをデバッグ描画
		m_sceneRenderer->DrawDebug(pContext, data, pSelected, renderer);

		if (useShadow)
		{
			// Test: シャドウマップ用スロットをアンバインド
			ID3D11ShaderResourceView* nullSRV = nullptr;
			pContext->PSSetShaderResources(10, 1, &nullSRV);
		}
	}

	/// <summary>
	/// 基底終了関数
	/// </summary>
	void Scene::Finalize(SceneResetMode type)
	{
		m_updatePipeline->Finalize(type);

		m_waitingRefBases.clear();
	}

	void Scene::RegisterComponent(ComponentBase* component)
	{
		// 各マネージャーへ通知
		m_componentRegister->RegisterComponent(component);

		// コンポーネントがアセットに依存するなら
		if (auto c = dynamic_cast<IAssetDependent*>(component))
		{
			// AssetManagerを渡す
			c->ReceiveAssetManager(m_assetManager);
		}
	}

	void Scene::UnRegsisterComponent(ComponentBase* component)
	{
		// 各マネージャーへ通知
		m_componentRegister->UnRegisterComponent(component);

		// 参照レジストリに通知
		m_referenceRegistry->RemoveObj(component);
	}

	void Scene::OnGameObjectDestroy(GameObject* obj)
	{
		// 参照レジストリに通知
		m_referenceRegistry->RemoveObj(obj);
	}

	// Rayの衝突を調べる
	bool Scene::RayCast(Ray& ray, float max, RaycastHit* hit, uint64_t layerMask)
	{
		return
			RaySystem::RayCast(
				m_updatePipeline->GetPhysicsManager()->GetCollideManager()->GetObjects(),
				ray, max, hit, layerMask
			);
	}

	bool Scene::ResolveRef(RefBase* ref)
	{
		// Componentを探索
		PropertyObject* obj = m_componentRegister->GetComponentFromUUID<ComponentBase>(ref->GetUUID());

		// 見つからなければGameObjectを探索
		if (!obj) obj = m_objectFinder->FindWithUUID(ref->GetUUID());

		// どちらかが見つかった場合
		if (obj)
		{
			// オブジェクトをセット
			if (!ref->SetObj(obj)) 
			{
				// 失敗したらfalse
				return false;
			}

			// 成功したらレジストリに登録
			m_referenceRegistry->AddPair(ref, obj);

			return true;
		}

		return false;
	}

	void Scene::RegisterLateResolve(RefBase* ref)
	{
		m_waitingRefBases.push_back(ref);
	}

	// オブジェクトマネージャーの取得関数
	ObjectManager* Scene::GetObjectManager() const
	{
		return m_updatePipeline->GetObjectManager();
	}
}	// namespace RHEngine
