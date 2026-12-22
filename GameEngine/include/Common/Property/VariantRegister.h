/**
 * @file    VariantRegistry.h
 * @author  Hoshino Ryunosuke
 * @date    2026/12/22
 *
 * @brief   プロパティがVariantを扱えるようにするための補助クラス
 */

#pragma once

#include <vector>
#include <string>
#include <functional>
#include <typeindex>
#include <variant>
#include <unordered_map>

#include "ThirdParty/nameof/nameof.hpp"
#include "Property.h"
#include "PropertyTypeIndex.h"

namespace RHEngine
{
	// Variant型であるかどうかを判別する構造体
	template <typename T>
	struct is_variant : std::false_type {};

	template <typename... Ts>
	struct is_variant<std::variant<Ts...>> : std::true_type {};

	template <typename V, size_t... Is>
	const std::vector<std::string>& GetTypeNames(std::index_sequence<Is...>)
	{
		// 再生成を防ぐため関数内staticで保持
		static const auto s_result = []()
			{
				// 格納用変数を用意
				std::vector<std::string> r{};
				
				// 対応型の数分確保
				r.reserve(sizeof...(Is));

				// 畳み込み式を使用し全要素を追加
				(r.emplace_back(
					::nameof::nameof_type<std::variant_alternative_t<Is, V>>()
				), ...);

				return r;
			}();

		return s_result;
	}

	/**
	 * @brief GUI表示に使用する型名
	 * @tparam T 対象の型
	 * @return 型名
	 */
	template<class T>
	std::string VariantTypeName()
	{
		if constexpr (std::is_same_v<T, std::string>) return "string";
		else if constexpr (is_handle_v<T>) return "Handle<" + VariantTypeName<typename T::value_type>() + ">";
		else if constexpr (is_vector<T>::value) return "Array<" + VariantTypeName<typename T::value_type>() + ">";
		else if constexpr (is_ref_v<T>) return std::string(nameof::nameof_type<T>());
		else return std::string(nameof::nameof_short_type<T>());
	}

	class VariantRegistry
	{
	private:

		/**
		 * @brief 1つの型の情報をまとめた
		 */
		struct Info
		{
			std::vector<std::string> names;		///< 対応する型名の一覧
			std::function<size_t(const void*)> getIndex;	///< 現在代入されている型のインデックスを取得する関数
			std::function<void(void*, size_t)> setIndex;
			std::function<Property(void*)> getProperty;
		};

		std::unordered_map<std::type_index, Info> m_infos;

	private:

		/// @name ライフサイクル
		/// @{

		VariantRegistry() = default;

		/// @}

	public:

		/**
		 * @brief インスタンスを取得する
		 */
		static VariantRegistry& Instance()
		{
			static VariantRegistry instance;
			return instance;
		}

		/**
		 * @brief 型の登録を行う
		 * @tparam Variant型
		 */
		template<typename VariantType>
		void Register()
		{
			// タイプインデックスを取得
			auto idx = std::type_index(typeid(VariantType));

			// 既に登録されている型なら何もしない
			if (m_infos.contains(idx)) return;

			Info info{};

			// Variant型でなければ
			info.names = GetTypeNames<VariantType>(std::make_index_sequence<std::variant_size_v<T>>
		}
	};
}
