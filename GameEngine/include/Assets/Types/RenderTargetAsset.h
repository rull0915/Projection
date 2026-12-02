/**
 * @file    RenderTargetAsset.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/02
 *
 * @brief   レンダーターゲットをアセットとして扱うためのクラス
 */

#pragma once

#include <memory>
#include <dxgiformat.h>

#include "Common/Property/PropertyObject.h"
#include "Assets/Objects/AssetBase.h"

namespace RHEngine
{
	class RenderTarget;

	/**
	 * @brief レンダーターゲットの設定
	 */
	struct RenderTargetDesc : public PropertyObject
	{
		int width = 256;		///< スクリーンの幅

		int height = 256;	///< スクリーンの高さ

		bool useDepth = true;			///< 深度バッファを使用するか

		DXGI_FORMAT colorFormat = DXGI_FORMAT_R8G8B8A8_UNORM;		///< カラーチャンネルのフォーマット

		DXGI_FORMAT depthFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;	///< 深度バッファのフォーマット

		/// @name ライフサイクル
		/// @{
		
		RenderTargetDesc()
		{
			ADD_PROPERTY(RenderTargetDesc, width);
			ADD_PROPERTY(RenderTargetDesc, height);
			ADD_PROPERTY(RenderTargetDesc, useDepth);
			ADD_PROPERTY(RenderTargetDesc, colorFormat);
			ADD_PROPERTY(RenderTargetDesc, depthFormat);
		}

		/// @}
	};

	/**
	 * @brief レンダーターゲットアセット
	 */
	class RenderTargetAsset : public AssetBase
	{
	public:
		static constexpr int MAX_WIDTH = 8192;	///< 最大幅
		static constexpr int MAX_HEIGHT = 8192;	///< 最大高さ

	private:

		/** @brief RenderTarget本体 */
		std::unique_ptr<RenderTarget> m_renderTarget;

		/** @brief 設定項目 */
		RenderTargetDesc m_desc;

		/** @brief 設定が変更されたかどうか */
		bool m_isDirty = true;

	public:

		/// @name ライフサイクル
		/// @}

		RenderTargetAsset();

		/// @}

		/**
		 * @brief GUI上での値変更時処理
		 */
		void OnValidate() override;

		/**
		 * @brief 設定をRenderTargetに反映さえる
		 * @param pDevice デバイスポインタ
		 */
		void ApplySettings(ID3D11Device* pDevice);

		/// @name ゲッター
		/// @{
	
		const RenderTargetDesc& GetDesc() const { return m_desc; }

		RenderTarget* GetRenderTarget() const { return m_renderTarget.get(); }

		ID3D11ShaderResourceView* GetShaderResourceView() const;

		bool IsDrawing() const;

		float GetAspect() const
		{
			return static_cast<float>(m_desc.width) / m_desc.height;
		}

		/// @}	
	};
}
