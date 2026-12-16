/**
 * @file    TestPlayManager.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/16
 *
 * @brief   シーンエディタ上でのテストプレイを管理する
 */

#pragma once

#ifdef ENGINE_GUI

#include "ThirdParty/nlohmann/json.hpp"
#include "Assets/Managers/AssetManager.h"
#include "Scene/Scene.h"

namespace RHEngine
{
	/**
	 * @brief シーンエディタ上でのテストプレイを管理する
	 */
	class TestPlayManager
	{
	private:

		/** @brief テストプレイ実行時のシーンデータ (復元用) */
		nlohmann::json m_data;

		/** @brief アセットマネージャー */
		AssetManager& m_assetManager;

		/** @brief 実行中フラグ */
		bool m_isPlaying;

	public:

		/// @name ライフサイクル
		/// @{
		
		explicit TestPlayManager(AssetManager& assetManager);

		/// @}

		/**
		 * @brief テストプレイの開始
		 * @param pScene 対象のシーン
		 */
		void Play(Scene* pScene);

		/**
		 * @brief テストプレイの停止
		 * @param pScene 対象のシーン
		 */
		void Stop(Scene* pScene);

		/**
		 * @brief シーンのリセット
		 */
		void Reset(Scene* pScene);

		/**
		 * @brief プレイ中かどうかの取得
		 */
		bool IsPlaying() const { return m_isPlaying; }
	};
}	// namespace RHEngine

#endif // ENGINE_GUI
