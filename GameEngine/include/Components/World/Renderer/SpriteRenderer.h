/**
 * @file    SpriteRenderer.h
 * @author  Hoshino Ryunosuke
 * @date    2026/11/10
 *
 * @brief   ワールド空間に画像を描画する
 */

#pragma once

#include "RendererBase.h"

#include "Assets/Objects/Handle.h"
#include "Assets/Types/Texture.h"
#include "Assets/Types/RenderTargetAsset.h"
#include "Assets/Types/Material/MaterialAsset.h"
#include "Assets/Types/Model/Mesh.h"
#include "Components/Interface/IAssetDependent.h"

namespace RHEngine
{
	class IComponentOwner;
	class Renderer;
	class AssetManager;

	/**
	 * @brief 描画を行うコンポーネントの基底
	 */
	class SpriteRenderer : public RendererBase, public IAssetDependent
	{
	public:
		DECLARE_COMPONENT_TYPE(RendererBase);
		
		/**
		 * @brief 描画モード
		 */
		enum class RenderMode
		{
			World,
			Billboard,
			ConstrainedBillboard
		};

		/**
		 * @brief テクスチャの種類
		 */
		enum class TextureType
		{
			None,
			Texture,
			RenderTarget
		};

	private:

		/** @brief アセットマネージャーポインタ */
		AssetManager* m_pAssetManager;

		/** @brief 使うテクスチャの種類 */
		TextureType m_textureType;
		
		/** @brief 使うマテリアルハンドル */
		Handle<MaterialAsset> m_material;

		/** @brief 使うテクスチャハンドル */
		Handle<Texture> m_texture;

		/** @brief 使うターゲットハンドル */
		Handle<RenderTargetAsset> m_renderTarget;

		/** @brief 乗算色 */
		DirectX::SimpleMath::Color m_color;

		/** @brief 描画する範囲の最小値 */
		DirectX::SimpleMath::Vector2 m_minUvRect;

		/** @brief 描画する範囲の最大値 */
		DirectX::SimpleMath::Vector2 m_maxUvRect;

		/** @brief 描画のモード */
		RenderMode m_mode;

		/** @brief 使うメッシュ */
		Mesh* m_pMesh;

		/** @brief ConstrainedBillboard時に使用する固定軸ベクトル */
		DirectX::SimpleMath::Vector3 m_fixedAxis;

	public:

		/// @name ライフサイクル
		/// @{

		/**
		 * @param own 所有者のポインタ
		 */
		SpriteRenderer(IComponentOwner* pOwner);

		~SpriteRenderer() = default;

		/// @}

		void OnValidate() override;

		/**
		 * @brief プロパティを取得する
		 * @details テクスチャタイプに応じてGUI表示を変えるため実装
		 * @return 
		 */
		std::vector<Property> GetProperties() override;

		/**
		 * @brief アセットマネージャーを受け取る
		 */
		void ReceiveAssetManager(AssetManager& assetManager) override
		{
			m_pAssetManager = &assetManager;
		}

		/**
		 * @brief 描画を行う
		 */
		virtual void Draw(Renderer& renderer);
	};
} // namespace RHEngine
