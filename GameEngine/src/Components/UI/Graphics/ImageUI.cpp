/**
 * @file    ImageUI.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/05/23
 */

#include "pch.h"
#include "Components/UI/Graphics/ImageUI.h"

#include "Renderer/Renderer.h"
#include "Assets/Managers/AssetManager.h"
#include "Components/UI/RectTransform/RectTransform.h"

namespace RHEngine
{
	void ImageUI::Draw(Renderer& renderer)
	{
		// AssetManagerがなければ何もしない
		if (!m_pAssetManager) return;

		ID3D11ShaderResourceView* pSrv = nullptr;

		switch (m_textureType)
		{
		case RHEngine::ImageUI::TextureType::Texture:
		{
			// ハンドルからTextureを取得
			Texture* texture = m_pAssetManager->Get<Texture>(m_texture);

			// なければ何もしない
			if (texture) pSrv = texture->Get();
		}
			break;
		case RHEngine::ImageUI::TextureType::RenderTarget:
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

		RectTransform* pRectTransform = GetRectTransform();

		// ピボットのピクセル座標
		DirectX::SimpleMath::Vector2 pivotPixelPos = pRectTransform->GetPivotPixelPos();

		DirectX::SimpleMath::Vector2 pivot = pRectTransform->GetPivot();
		DirectX::SimpleMath::Vector2 disPivot = DirectX::SimpleMath::Vector2{ 1 - pivot.x, 1 - pivot.y };

		DirectX::SimpleMath::Vector2 size = pRectTransform->GetSize();

		// 有効なハンドルならセットする
		if (m_material.IsValid())
		{
			renderer.SetMaterial(m_material);
		}

		renderer.Draw().Sprite().Draw(
			pSrv,
			pivotPixelPos - size * pivot,
			pivotPixelPos + size * disPivot,
			pRectTransform->GetWorldScale(), 
			pRectTransform->GetWorldRotation(),
			pivot,
			GetColor() * GetMulColor()
		);

		// マテリアルのリセット
		renderer.SetMaterial(ERROR_HANDLE<MaterialAsset>);
	}

	std::vector<Property> ImageUI::GetProperties()
	{
		// デフォルトのプロパティを取得
		std::vector<Property> properties = PropertyObject::GetProperties();

		switch (m_textureType)
		{
		case RHEngine::ImageUI::TextureType::None:
			properties.push_back(CREATE_PROPERTY(m_texture));
			properties.push_back(CREATE_PROPERTY(m_renderTarget));
			break;
		case RHEngine::ImageUI::TextureType::Texture:
			properties.push_back(CREATE_PROPERTY(m_texture));
			break;
		case RHEngine::ImageUI::TextureType::RenderTarget:
			properties.push_back(CREATE_PROPERTY(m_renderTarget));
			break;
		default:
			break;
		}

		return properties;
	}
}	// namespace RHEngine
