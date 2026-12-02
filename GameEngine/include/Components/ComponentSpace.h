/**
 * @file    ComponentSpace.h
 * @author  Hoshino Ryunosuke
 * @date    2026/06/26
 *
 * @brief   コンポーネントの情報をまとめたヘッダ
 */

#pragma once

namespace RHEngine
{
	/**
	 * @brief コンポーネントが所属する空間
	 */
	enum class ComponentSpace : unsigned char
	{
		None,
		World,
		UI,
		Both,
	};
} // namespace RHEngine
