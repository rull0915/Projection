/**
 * @file    DimentionPreview.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/29
 *
 * @brief   次元変更前のプレビュー画像を管理する
 */

#pragma once

#include <functional>

#include "Common/Property/PropertyObject.h"
#include "GameLib/UI/Dialog.h"
#include "Components/UI/Behaviour/ButtonUI.h"

/**
 * @brief クラス概要
 */
class DimentionPreview : public RHEngine::PropertyObject
{
	using Callback = std::function<void()>;

private:

	/** @brief プレビュー画像のダイアログ */
	RHEngine::Ref<Dialog> m_previewDialog;

	/** @brief 承諾ボタン */
	RHEngine::Ref<RHEngine::ButtonUI> m_acceptButton;

	/** @brief キャンセルボタン */
	RHEngine::Ref<RHEngine::ButtonUI> m_cancelButton;

	/** @brief 承諾時コールバック */
	Callback m_onAccept;

	/** @brief キャンセル時コールバック */
	Callback m_onCancel;

	/** @brief 削除時識別用承諾イベントトークン */
	RHEngine::ButtonUI::EventToken m_acceptEventToken;

	/** @brief 削除時識別用キャンセルイベントトークン */
	RHEngine::ButtonUI::EventToken m_cancelEventToken;

	/** @brief プレビューの表示中かどうか */
	bool m_isActive;

public:

	/// @name ライフサイクル
	/// @{
	
	DimentionPreview();
	~DimentionPreview() = default;

	/// @}

	/**
	 * @brief 初期化関数
	 * @details ボタンへイベントの登録を行う
	 */
	void Initialize();

	/**
	 * @brief 更新関数 コントローラー接続時の処理を行う
	 */
	void Update();

	/**
	 * @brief 終了時関数
	 * @details イベントの削除を行う
	 */
	void Finalize();

	/**
	 * @brief 次元変更のリクエストを受ける
	 */
	void RequestChangeDimention();

	void SetOnAccept(const Callback& callback) { m_onAccept = callback; }
	void SetOnCancel(const Callback& callback) { m_onCancel = callback; }

private:

	/**
	 * @brief 各ボタンのアクティブ状況を変更する
	 */
	void ChangeButtonsActive(bool active);

	/**
	 * @brief 承諾時の処理
	 */
	void OnAccept();

	/**
	 * @brief キャンセル時の処理
	 */
	void OnCancel();
};
