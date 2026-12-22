/**
 * @file    ImageUI.h
 * @author  Hoshino Ryunosuke
 * @date    2026/05/23
 *
 * @brief   画像描画コンポーネント
 */

#pragma once

#include "Components/UI/Graphics/UIGraphicBase.h"
#include "Components/Interface/IAssetDependent.h"
#include "Assets/Objects/Handle.h"
#include "Assets/Types/Texture.h"
#include "Assets/Types/RenderTargetAsset.h"
#include "Assets/Types/Material/MaterialAsset.h"

namespace RHEngine
{
	class IComponentOwner;
	class AssetManager;
	class Renderer;

	/**
	 * @brief 画像描画コンポーネント
	 */
	class ImageUI : public UIGraphicBase, public IAssetDependent
	{
		enum class TextureType
		{
			Texture,
			RenderTarget,
		};

	public:
		DECLARE_COMPONENT_TYPE(UIGraphicBase);

	private:

		/** @brief 描画するテクスチャの種類 */
		TextureType m_textureType;

		/** @brief 描画するテクスチャアセットのハンドル */
		Handle<Texture> m_texture;

		/** @brief 描画時に使用するマテリアルアセットのハンドル */
		Handle<MaterialAsset> m_material;

		/** @brief 描画先のRenderTargetアセットのハンドル */
		Handle<RenderTargetAsset> m_renderTarget;

		/** @brief Rayと衝突するかどうか */
		bool m_raycastTarget;

		/** @brief アセットマネージャーのポインタ */
		AssetManager* m_pAssetManager;

	public:

		/// @name ライフサイクル
		/// @{

		/**
		 * @param owner 所有者のポインタ
		 */
		ImageUI(IComponentOwner* pOwner)
			: UIGraphicBase(pOwner)
			, m_textureType{ TextureType::Texture }
			, m_texture{}
			, m_material{}
			, m_raycastTarget{ true }
			, m_pAssetManager{ nullptr }
		{
			ADD_PROPERTY(ImageUI, m_textureType);
			ADD_PROPERTY(ImageUI, m_material);
			ADD_PROPERTY(ImageUI, m_raycastTarget);
			ADD_PROPERTY_IF(ImageUI, m_texture, [](const ImageUI& c) { return c.m_textureType == TextureType::Texture; });
			ADD_PROPERTY_IF(ImageUI, m_renderTarget, [](const ImageUI& c) { return c.m_textureType == TextureType::RenderTarget; });
		}

		~ImageUI() = default;

		/// @}

		/**
		 * @brief 画像の描画を行う
		 */
		void Draw(Renderer& renderer) override;

		/**
		 * @brief アセットマネージャーを受け取る
		 */
		void ReceiveAssetManager(AssetManager& assetManager) override
		{
			m_pAssetManager = &assetManager;
		}

		/// @name ゲッター
		//

		/** @brief Rayに衝突するかどうか */
		bool IsRaycastTarget() const { return m_raycastTarget; }

		/// @}

		/// @name セッター
		/// @{
		
		/** @brief テクスチャハンドル */
		void SetTexture(Handle<Texture> handle) { m_texture = handle; }

		/** @brief Rayに衝突するかどうか */
		void SetRaycastTarget(bool f) { m_raycastTarget = f; }

		/// @}
	};
} // namespace RHEngine
