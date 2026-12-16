/**
 * @file    SceneTypes.h
 * @brief   シーン関連の共通型
 */

#pragma once

namespace RHEngine
{
    /**
     * @brief シーンのリセット方法
     */
    enum class SceneResetMode
    {
        PreservePersistent, // DontDestroyOnLoadを維持
        All                 // 全オブジェクトを破棄
    };

	/**
	 * @brief 更新モード
	 */
	enum class UpdateMode
	{
		Play,	// 通常時
		Pause,	// ポーズ
		Edit,	// 編集中
	};
}	// namespace RHEngine
