/**
 * @file    RenderTargetAsset.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/02
 */

#include "pch.h"
#include "Assets/Types/RenderTargetAsset.h"

#include "System/Render/RenderTarget.h"

namespace RHEngine
{
	RenderTargetAsset::RenderTargetAsset()
	{
		ADD_PROPERTY(RenderTargetAsset, m_desc);

		// 初期状態のRenderTargetを生成
		m_renderTarget = std::make_unique<RenderTarget>();
	}

	void RenderTargetAsset::OnValidate()
	{
		// サイズをクランプする
		m_desc.m_width = std::clamp(m_desc.m_width, 1, MAX_WIDTH);
		m_desc.m_height = std::clamp(m_desc.m_height, 1, MAX_HEIGHT);

		m_isDirty = true;
	}

	void RenderTargetAsset::ApplySettings(ID3D11Device* pDevice)
	{
		if (!pDevice || !m_isDirty || !m_renderTarget) return;

		m_isDirty = false;

		m_renderTarget->Create(
			pDevice,
			m_desc.m_width,
			m_desc.m_height,
			m_desc.m_useDepth,
			m_desc.m_colorFormat,
			m_desc.m_depthFormat
		);
	}

	ID3D11ShaderResourceView* RenderTargetAsset::GetShaderResourceView() const
	{
		if (!m_renderTarget) return nullptr;

		return m_renderTarget->GetShaderResourceView();
	}

	bool RenderTargetAsset::IsDrawing() const
	{
		if (!m_renderTarget) return false;

		return m_renderTarget->IsDrawing();
	}
}
