/**
 * @file    SpriteRenderer.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/11/10
 */

#include "pch.h"
#include "Components/World/Renderer/SpriteRenderer.h"

#include "Assets/Types/Model/DefaultMeshManager.h"
#include "Renderer/Renderer.h"
#include "Assets/Managers/AssetManager.h"

namespace RHEngine
{
	SpriteRenderer::SpriteRenderer(IComponentOwner* pOwner)
		: RendererBase(pOwner)
		, m_textureType{ TextureType::None }
		, m_material{}
		, m_texture{}
		, m_renderTarget{}
		, m_color{ 1.0f, 1.0f, 1.0f, 1.0f }
		, m_minUvRect{ 0.0f, 0.0f }
		, m_maxUvRect{ 1.0f, 1.0f }
		, m_mode{ RenderMode::World }
		, m_pMesh{ nullptr }
		, m_fixedAxis{ 0.0f, 1.0f, 0.0f }
		, m_pAssetManager{ nullptr }
	{
		// Quadメッシュを取得
		m_pMesh = DefaultMeshManager::Instance().GetMesh(DefaultMeshType::Quad);

		ADD_PROPERTY(SpriteRenderer, m_material);
		ADD_PROPERTY(SpriteRenderer, m_textureType);
		ADD_PROPERTY(SpriteRenderer, m_color);
		ADD_PROPERTY(SpriteRenderer, m_minUvRect);
		ADD_PROPERTY(SpriteRenderer, m_maxUvRect);
		ADD_PROPERTY(SpriteRenderer, m_mode);
		ADD_PROPERTY(SpriteRenderer, m_fixedAxis);
	}

	void SpriteRenderer::OnValidate()
	{
		// 最小UVと最大UVの関係になるように補正
		m_minUvRect.x = std::clamp(m_minUvRect.x, 0.0f, 0.999f);
		m_maxUvRect.x = std::clamp(m_maxUvRect.x, 0.001f, 1.0f);
		if (m_minUvRect.x > m_maxUvRect.x) m_minUvRect.x = m_maxUvRect.x - 0.001f;
		
		m_minUvRect.y = std::clamp(m_minUvRect.y, 0.0f, 0.999f);
		m_maxUvRect.y = std::clamp(m_maxUvRect.y, 0.001f, 1.0f);
		if (m_minUvRect.y > m_maxUvRect.y) m_minUvRect.y = m_maxUvRect.y - 0.001f;

		// 固定軸を正規化
		m_fixedAxis.Normalize();
	}

	std::vector<Property> SpriteRenderer::GetProperties()
	{	
		// デフォルトのプロパティを取得
		std::vector<Property> properties = PropertyObject::GetProperties();
		
		switch (m_textureType)
		{
		case RHEngine::SpriteRenderer::TextureType::None:
			properties.push_back(CREATE_PROPERTY(m_texture));
			properties.push_back(CREATE_PROPERTY(m_renderTarget));
			break;
		case RHEngine::SpriteRenderer::TextureType::Texture:
			properties.push_back(CREATE_PROPERTY(m_texture));
			break;
		case RHEngine::SpriteRenderer::TextureType::RenderTarget:
			properties.push_back(CREATE_PROPERTY(m_renderTarget));
			break;
		default:
			break;
		}

		return properties;
	}

	void SpriteRenderer::Draw(Renderer& renderer)
	{
		if (!m_pAssetManager) return;

		ID3D11ShaderResourceView* pSrv = nullptr;

		switch (m_textureType)
		{
		case RHEngine::SpriteRenderer::TextureType::Texture:
		{
			// テクスチャを取得する
			auto pTexture = m_pAssetManager->Get(m_texture);

			if (pTexture) pSrv = pTexture->Get();
		}
			break;
		case RHEngine::SpriteRenderer::TextureType::RenderTarget:
		{
			// レンダーターゲットを取得する
			auto pTarget = m_pAssetManager->Get(m_renderTarget);

			if (pTarget)
			{
				// 現在書き込み中なら描画不可
				if (pTarget->IsDrawing()) return;

				pSrv = pTarget->GetShaderResourceView();
			}
		}
			break;
		default:
			break;
		}

		if (!pSrv) return;

		// World行列を作成する
		DirectX::SimpleMath::Matrix world{};

		// モードによって変更
		switch (m_mode)
		{
			// ワールドの場合
		case RHEngine::SpriteRenderer::RenderMode::World:
			world = GetTransform()->GetWorldMatrix();
			break;

			// ビルボードの場合
		case RHEngine::SpriteRenderer::RenderMode::Billboard: {

			// カメラの情報を取得
			auto& cameraData = renderer.GetCurrentCameraInfo();

			auto f = -cameraData.forward;

			world =
				GetTransform()->GetWorldScaleMatrix() *			// 拡縮行列
				DirectX::SimpleMath::Matrix::CreateFromAxisAngle(DirectX::SimpleMath::Vector3::Up, DirectX::XMConvertToRadians(180.0f)) *	// 反転するため180回転 (@TODO 反転の原因解明)
				DirectX::SimpleMath::Matrix::CreateBillboard(	// ビルボード行列 (移動 + 回転)
					GetTransform()->GetWorldPosition(), cameraData.position, cameraData.up
				);
			break;
		}
			// 軸固定ビルボードの場合
		case RHEngine::SpriteRenderer::RenderMode::ConstrainedBillboard: {

			// カメラの情報を取得
			auto& cameraData = renderer.GetCurrentCameraInfo();

			world =
				GetTransform()->GetWorldScaleMatrix() *
				DirectX::SimpleMath::Matrix::CreateFromAxisAngle(DirectX::SimpleMath::Vector3::Up, DirectX::XMConvertToRadians(180.0f)) *
				DirectX::SimpleMath::Matrix::CreateConstrainedBillboard(
					GetTransform()->GetWorldPosition(), cameraData.position, m_fixedAxis, &cameraData.forward
				);
			break;
		}
		default:
			break;
		}

		// マテリアルを変更
		renderer.SetMaterial(m_material);

		// 描画コマンドを発行
		renderer.Draw().Sprite().DrawInWorld(
			pSrv, m_pMesh, world, { m_minUvRect.x, m_minUvRect.y, m_maxUvRect.x, m_maxUvRect.y }, m_color
		);

		// マテリアルをリセット
		renderer.SetMaterial(ERROR_HANDLE<MaterialAsset>);
	};
}	// namespace RHEngine
