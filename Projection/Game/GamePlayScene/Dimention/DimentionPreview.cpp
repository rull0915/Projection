/**
 * @file    DimentionPreview.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/12/29
 */

#include "pch.h"
#include "DimentionPreview.h"

#include "Input/PadInput.h"

DimentionPreview::DimentionPreview()
	: m_previewDialog{}
	, m_acceptButton{}
	, m_cancelButton{}
	, m_onAccept{}
	, m_onCancel{}
	, m_acceptEventToken{}
	, m_cancelEventToken{}
	, m_isActive{ false }
{
	ADD_PROPERTY(DimentionPreview, m_previewDialog);
	ADD_PROPERTY(DimentionPreview, m_acceptButton);
	ADD_PROPERTY(DimentionPreview, m_cancelButton);
}

void DimentionPreview::Initialize()
{
	// ボタンを無効化しておく
	ChangeButtonsActive(false);

	if (m_acceptButton)
	{
		// 承諾ボタン押下時のイベントを登録
		m_acceptEventToken = m_acceptButton->AddOnClicked(
			[this]()
			{
				OnAccept();
			}
		);
	}

	if (m_cancelButton)
	{
		// キャンセルボタン押下時のイベントを登録
		m_cancelEventToken = m_cancelButton->AddOnClicked(
			[this]()
			{
				OnCancel();
			}
		);
	}
}

void DimentionPreview::Update()
{
	using Pad = RHEngine::Input::Pad;

	// コントローラー接続時かつプレビュー表示時
	if (RHEngine::Input::Pad::IsConnected() && m_isActive)
	{
		// Bボタンで承諾
		if (Pad::GetDown(Pad::Button::B))
		{
			OnAccept();
		}
		else if (Pad::GetDown(Pad::Button::A))
		{
			OnCancel();
		}
	}
}

void DimentionPreview::Finalize()
{
	// 各イベントをボタンから削除

	if (m_acceptButton)
	{
		m_acceptButton->RemoveOnClicked(m_acceptEventToken);
	}
	
	if (m_cancelButton)
	{
		m_cancelButton->RemoveOnClicked(m_cancelEventToken);
	}
}

void DimentionPreview::RequestChangeDimention()
{
	// プレビューダイアログを表示
	if (m_previewDialog)
	{
		m_previewDialog->Show();
	}

	// 各ボタンを有効化
	ChangeButtonsActive(true);

	m_isActive = true;
}

void DimentionPreview::ChangeButtonsActive(bool active)
{
	if (m_acceptButton)
	{
		m_acceptButton->SetActive(active);
	}
	if (m_cancelButton)
	{
		m_cancelButton->SetActive(active);
	}
}

void DimentionPreview::OnAccept()
{
	// コールバックの呼び出し
	if (m_onAccept)
	{
		m_onAccept();
	}

	// プレビューダイアログを閉じる
	if (m_previewDialog)
	{
		m_previewDialog->Hide();
	}

	// 各ボタンを無効化
	ChangeButtonsActive(false);

	m_isActive = false;
}

void DimentionPreview::OnCancel()
{
	// プレビューダイアログを閉じる
	if (m_previewDialog)
	{
		m_previewDialog->Hide();
	}

	// コールバックの呼び出し
	if (m_onCancel)
	{
		m_onCancel();
	}

	// 各ボタンを無効化
	ChangeButtonsActive(false);

	m_isActive = false;
}
