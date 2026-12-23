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
#include <utility>

#include "Common/CheckType.h"
#include "ThirdParty/nameof/nameof.hpp"
#include "Property.h"
#include "PropertyTypeIndex.h"

namespace RHEngine
{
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
			std::function<void(void*, size_t)> setIndex;	///< 型のインデックス指定で型のデフォルト値に置き換える
			std::function<Property(void*)> getProperty;
		};

		/** @brief 型指定で情報を取得するマップ */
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
			// Variant型でなければ
			if constexpr (!is_variant<VariantType>::value) return;

			// タイプインデックスを取得
			auto idx = std::type_index(typeid(VariantType));

			// 既に登録されている型なら何もしない
			if (m_infos.contains(idx)) return;

			Info info{};

			info.names = GetTypeNames<VariantType>(std::make_index_sequence<std::variant_size_v<VariantType>>{});

			info.getIndex = [](const void* p) { return static_cast<const VariantType*>(p)->index(); };

			info.setIndex = [](void* p, size_t i)
				{
					Emplace(*static_cast<VariantType*>(p), i, std::make_index_sequence<std::variant_size_v<VariantType>>{});
				};

			info.getProperty = [](void* p)
				{
					// variant型に変換
					VariantType& v = *static_cast<VariantType*>(p);

					// プロパティを作成
					Property prop{};
					prop.name = "Value";
					prop.type = GetTypePropertyTypes<VariantType>(std::make_index_sequence<std::variant_size_v<VariantType>>{})[v.index()];
					std::visit([&](auto& x)
						{
							using T = std::decay_t<decltype(x)>;
							prop.typeIndex = PropertyTypeIndex::GetTypeIndex<T>();
							prop.value = ToPropertyAddress(&x);
						}, v);

					return prop;
				};

			m_infos[idx] = info;
		}

		const std::vector<std::string>& GetNames(std::type_index idx) const { return m_infos.at(idx).names; }

		std::string GetCurrentName(std::type_index idx, const void* p) const
		{
			const Info& info = m_infos.at(idx);
			return info.names[info.getIndex(p)];
		}

		bool SetByName(std::type_index idx, void* p, const std::string& name) const
		{
			const Info& info = m_infos.at(idx);

			// 指定された名前を検索
			auto it = std::find(info.names.begin(), info.names.end(), name);
			if (it == info.names.end()) return false;	// なければセット不可

			// 同じ型なら置き換えない
			size_t i = static_cast<size_t>(it - info.names.begin());
			if (i != info.getIndex(p)) info.setIndex(p, i);
			return true;
		}

		Property GetProperty(std::type_index idx, void* p) const { return m_infos.at(idx).getProperty(p); }

	private:

		/**
		 * @brief インデックス指定で要素の型を置き換える関数
		 * @tparam V variant型
		 * @tparam ...I インデックス列を構成する各インデックス
		 * @param v 置き換え対象のvariant変数
		 * @param index 置き換える型のインデックス
		 * @param  variantの各型に対応するインデックス列
		 */
		template<class V, size_t... I>
		static void Emplace(V& v, size_t index, std::index_sequence<I...>)
		{
			// 畳み込み式を使用し各インデックスに対する処理を展開
			(
				[&]()
				{
					// 指定されたインデックスなら
					if (index == I)
					{
						// 置き換え
						// @details vの型がテンプレート引数Vに依存するため、
						//			emplaceがテンプレートメンバ関数であることをtemplateキーワードで明示
						v.template emplace<I>();
					}
				}(),
					...
					);
		}

		template <typename V, size_t... Is>
		static const std::vector<std::string>& GetTypeNames(std::index_sequence<Is...>)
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

		template <typename V, size_t... Is>
		static const std::vector<PropertyType>& GetTypePropertyTypes(std::index_sequence<Is...>)
		{
			// 再生成を防ぐため関数内staticで保持
			static const auto s_result = []()
				{
					// 格納用変数を用意
					std::vector<PropertyType> r{};

					// 対応型の数分確保
					r.reserve(sizeof...(Is));

					// 畳み込み式を使用し全要素を追加
					(r.emplace_back(
						::RHEngine::GetPropertyType<std::variant_alternative_t<Is, V>>()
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
		static std::string VariantTypeName()
		{
			if constexpr (std::is_same_v<T, std::string>) return "string";
			else if constexpr (is_handle_v<T>) return "Handle<" + VariantTypeName<typename T::value_type>() + ">";
			else if constexpr (is_vector<T>::value) return "Array<" + VariantTypeName<typename T::value_type>() + ">";
			else if constexpr (is_ref_v<T>) return std::string(nameof::nameof_type<T>());
			else return std::string(nameof::nameof_short_type<T>());
		}

	};
}
