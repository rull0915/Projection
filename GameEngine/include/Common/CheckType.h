/**
 * @file    CheckType.h
 * @author  Hoshino Ryunosuke
 * @date    2026/09/03
 *
 * @brief   型を調べる
 */

#pragma once

#include <vector>
#include <variant>
#include <type_traits>

namespace RHEngine
{
	template <typename T>
	struct is_vector : std::false_type {};

	template <typename U, typename Alloc>
	struct is_vector<std::vector<U, Alloc>> : std::true_type {};

	template <typename T>
	struct is_variant : std::false_type {};

	template <typename... Ts>
	struct is_variant<std::variant<Ts...>> : std::true_type {};
}
