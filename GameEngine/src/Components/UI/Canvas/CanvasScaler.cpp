/**
 * @file    CanvasScaler.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/10/22
 */

#include "pch.h"
#include "Components/UI/Canvas/CanvasScaler.h"

#include "System/WindowManager.h"
#include "Components/UI/RectTransform/RectTransform.h"

namespace RHEngine
{
	// コンストラクタ
	CanvasScaler::CanvasScaler(IComponentOwner* pOwner)
		: UIComponentBase(pOwner)
		, m_pRectTransform{ nullptr }
		, m_mode{ CanvasMode::None }
		, m_scaleFactor{ 1.0f }
		, m_referenceResolution{ 1280.0f, 720.0f }
		, m_screenMatchMode{ ScreenMatchMode::MatchWidthOrHeight }
		, m_matchWidthOrHeight{ 0.0f }
	{
		ADD_PROPERTY(CanvasScaler, m_mode);
		ADD_PROPERTY_IF(CanvasScaler, m_scaleFactor, [](const CanvasScaler& c) { return c.m_mode == CanvasMode::ConstantPixelSize; });
		ADD_PROPERTY_IF(CanvasScaler, m_referenceResolution, [](const CanvasScaler& c) { return c.m_mode == CanvasMode::ScaleWithScreenSize; });
		ADD_PROPERTY_IF(CanvasScaler, m_screenMatchMode, [](const CanvasScaler& c) { return c.m_mode == CanvasMode::ScaleWithScreenSize; });
		ADD_PROPERTY_IF(CanvasScaler, m_matchWidthOrHeight, [](const CanvasScaler& c) { return c.m_mode == CanvasMode::ScaleWithScreenSize && c.m_screenMatchMode == ScreenMatchMode::MatchWidthOrHeight; });

		// 列挙型をレジスタに登録
		EnumRegistry::Instance().Register<ScreenMatchMode>();
	}

	void CanvasScaler::OnValidate()
	{
		// アクティブなら
		if (IsActive())
		{
			CorrectRectTransform();
		}
		// 非アクティブなら
		else
		{
			ResetRectTransform();
		}
	}

	void CanvasScaler::CorrectRectTransform()
	{
		// RectTransformがなかった場合取得
		if (!m_pRectTransform) m_pRectTransform = GetComponent<RectTransform>();

		// 取得もできなかった場合処理しない
		if (!m_pRectTransform) return;

		// ルートじゃない場合対応しない
		if (m_pRectTransform->GetParent()) return;

		// スケールの計算
		float scale = CalcScale();

		// WindowSizeを取得
		DirectX::SimpleMath::Vector2 windowSize = WindowManager::Instance().GetSize();

		// RectTransformに反映
		m_pRectTransform->SetScale({ scale, scale });
		m_pRectTransform->SetSize(windowSize / scale);
	}

	void CanvasScaler::ResetRectTransform()
	{
		// RectTransformがなかった場合取得
		if (!m_pRectTransform) m_pRectTransform = GetComponent<RectTransform>();

		// 取得もできなかった場合処理しない
		if (!m_pRectTransform) return;

		// ルートじゃない場合対応しない
		if (m_pRectTransform->GetParent()) return;

		DirectX::SimpleMath::Vector2 windowSize = WindowManager::Instance().GetSize();

		// RectTransformに反映
		m_pRectTransform->SetScale({ 1.0f, 1.0f });
		m_pRectTransform->SetSize(windowSize);
	}

	float CanvasScaler::CalcScale()
	{
		// WindowSizeを取得
		DirectX::SimpleMath::Vector2 windowSize = WindowManager::Instance().GetSize();

		// モードで処理を変更
		switch (m_mode)
		{
			// ピクセルサイズ固定の場合
		case RHEngine::CanvasScaler::CanvasMode::ConstantPixelSize:

			// 倍率はそのまま
			return m_scaleFactor;

			// 基準解像度使用の場合
		case RHEngine::CanvasScaler::CanvasMode::ScaleWithScreenSize: {

			// 横幅の倍率を取得
			const float widthScale =
				windowSize.x / m_referenceResolution.x;

			// 高さの倍率を取得
			const float heightScale =
				windowSize.y / m_referenceResolution.y;

			// モードで分岐
			switch (m_screenMatchMode)
			{
			case RHEngine::CanvasScaler::ScreenMatchMode::MatchWidthOrHeight:

				return std::expf((1.0f - m_matchWidthOrHeight) * std::logf(widthScale) + m_matchWidthOrHeight * std::logf(heightScale));

			case RHEngine::CanvasScaler::ScreenMatchMode::Expand:

				return std::min(widthScale, heightScale);

			case RHEngine::CanvasScaler::ScreenMatchMode::Shrink:

				return std::max(widthScale, heightScale);

			default:
				break;
			}

			break;
		}
		default:
			break;
		}

		return 1.0f;
	}
}	// namespace RHEngine
