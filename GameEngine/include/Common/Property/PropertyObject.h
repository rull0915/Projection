/**
 * @file    PropertyObject.h
 * @author  Hoshino Ryunosuke
 * @date    2026/07/02
 *
 * @brief   プロパティを所有するクラス
 */

#pragma once

#include <type_traits>
#include <string>
#include <vector>

#include "Property.h"
#include "PropertyTypeIndex.h"

#include "Common/CheckType.h"
#include "Assets/Objects/Handle.h"

#include "EnumRegistry.h"
#include "ArrayRegistry.h"
#include "AssetPropertyRegistry.h"
#include "VariantRegistry.h"

#define ADD_PROPERTY(Class, Property) (AddProperty(#Property, &Class::Property))
#define ADD_PROPERTY_IF(Class, Property, Condition) (AddPropertyIf(#Property, &Class::Property, Condition))
#define CREATE_PROPERTY(Property) (CreateProperty(#Property, &Property))
#define ADD_HEADER(Name) (AddDecoration(Name, RHEngine::PropertyType::Header))

namespace RHEngine
{
	/**
	 * @brief プロパティを扱うオブジェクトの基底となるクラス
	 * @details プロパティディスクリプタを保持し、プロパティの一覧を取得できるようにする
	 */
	class PropertyObject
	{
	private:
		/** @brief プロパティディスクリプタのリスト */
		std::vector<PropertyDiscripter> m_properties;

	protected:
		/// @name ライフサイクル
		/// @{

		PropertyObject() = default;

		virtual ~PropertyObject() = default;

		/// @}

	public:
		/**
		 * @brief プロパティリストを取得する
		 * @return プロパティリスト
		 */
		virtual std::vector<Property> GetProperties()
		{
			std::vector<Property> properties{};

			// DiscripterからPropertyを構築
			for (auto& d : m_properties)
			{
				properties.push_back(d.Resolve(this));
			}

			return properties;
		}

		/**
		 * @brief GUIでの値変更時に呼ばれる
		 */
		virtual void OnValidate() {};

	protected:

		/**
		 * @brief プロパティを追加する
		 * @tparam Class プロパティ本体を所有するクラス
		 * @tparam T プロパティ本体の型
		 * @param name プロパティ名
		 * @param memberPtr プロパティへのメンバ変数ポインタ
		 */
		template<typename Class, typename T>
		void AddProperty(const std::string& name, T Class::* memberPtr)
		{
			PropertyDiscripter prop;
			prop.name = name;
			prop.type = GetPropertyType<T>();
			prop.typeIndex = PropertyTypeIndex::GetTypeIndex<T>();

			// 型の登録
			RegisterType<T>();

			// ラムダ式の登録
			prop.getAddress = [memberPtr](PropertyObject* obj) -> void*
				{
					Class* derived = static_cast<Class*>(obj);
					return static_cast<void*>(&(derived->*memberPtr));
				};

			// 配列に追加
			m_properties.push_back(prop);
		}

		/**
		 * @brief 表示条件付きプロパティを追加する
		 * @tparam Class
		 * @tparam T
		 * @tparam Pred
		 * @param name
		 * @param memberPtr
		 * @param condition
		 */
		template<typename Class, typename T, typename Pred>
		void AddPropertyIf(const std::string& name, T Class::* memberPtr, Pred condition)
		{
			// 戻り値がboolに変換可能なClass引数で呼び出し可能な型のみを扱う
			static_assert(std::is_invocable_r_v<bool, Pred, const Class&>,
				"condition must be callable as bool(const Class&)");

			// 通常通りプロパティを追加
			AddProperty(name, memberPtr);

			// 条件を追加
			m_properties.back().isVisible = [condition](const PropertyObject& obj) -> bool
				{
					return std::invoke(condition, static_cast<const Class&>(obj));
				};
		}

		/**
		 * @brief メンバ変数からプロパティを作成する
		 * @tparam T メンバの型
		 * @param p 本体へのポインタ
		 * @return 作成したプロパティ
		 */
		template<typename T>
		Property CreateProperty(const std::string& name, T* p)
		{
			// 型の登録
			RegisterType<T>();

			Property property{};

			property.name = name;
			property.type = GetPropertyType<T>();
			property.typeIndex = PropertyTypeIndex::GetTypeIndex<T>();
			property.value = static_cast<void*>(p);

			return property;
		}

		/**
		 * @brief 装飾用プロパティを追加する
		 * @param name プロパティ名
		 * @param type プロパティタイプ
		 */
		void AddDecoration(const std::string& name, PropertyType type)
		{
			PropertyDiscripter prop;
			prop.name = name;
			prop.type = type;
			prop.typeIndex = std::type_index(typeid(void));
			prop.getAddress = nullptr;

			// 配列に追加
			m_properties.push_back(prop);
		}

		/**
		 * @brief 型を各レジストリへと登録する
		 * @tparam T 登録対象の型
		 */
		template<typename T>
		void RegisterType()
		{
			// 列挙型なら
			if constexpr (std::is_enum_v<T>)
			{
				// 登録
				EnumRegistry::Instance().Register<T>();
			}
			// AssetHandleなら
			else if constexpr (is_handle_v<T>)
			{
				// 登録
				AssetPropertyRegistry::Instance().Register<typename T::value_type>();
			}
			// vectorなら
			else if constexpr (is_vector<T>::value)
			{
				using VecType = T::value_type;

				// 登録
				ArrayRegistry::Instance().Register<T>();

				// 管理対象の型も登録
				RegisterType<VecType>();
			}
			// variantなら
			else if constexpr (is_variant<T>::value)
			{
				// 登録
				RegisterVariant(std::type_identity<T>{});
			}
		}

	private:
		/**
		 * @brief Variant型を登録する
		 * @tparam ...Ts 型の一覧
		 * @param  
		 */
		template<class... Ts>
		void RegisterVariant(std::type_identity<std::variant<Ts...>>)
		{
		//	// variantが扱う全ての型がPropertyとして対応可能か調べる
		//	static_assert(((GetPropertyType<Ts>() != PropertyType::None) && ...),
		//		"variant contains an unsupported type");

			// 全ての型を登録する
			(RegisterType<Ts>(), ...);

			// Variant本体を登録
			VariantRegistry::Instance().Register<std::variant<Ts...>>();
		}
	};
} // namespace RHEngine
