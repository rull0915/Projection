/**
 * @file    Property.h
 * @author  Hoshino Ryunosuke
 * @date    2026/07/21
 *
 * @brief   プロパティに関する情報を宣言したヘッダ
 */

#pragma once

#include <functional>
#include <typeindex>
#include <string>
#include <type_traits>

#include "Common/CheckType.h"
#include "Assets/Objects/Handle.h"
#include "Common/ObjectReference.h"
#include "Math/Range.h"

namespace RHEngine
{
	/**
	 * @brief プロパティとして扱うことが出来るタイプの列挙型
	 */
	enum class PropertyType
	{
		/// @name 変数
		/// @{

		None,
		Int,		///< int
		Float,		///< float
		Bool,		///< bool
		String,		///< std::string
		Vector2,	///< DirectX::SimpleMath::Vector2
		Vector3,	///< DirectX::SimpleMath::Vector3
		Vector4,	///< DirectX::SimpleMath::Vector4
		Quaternion,	///< DirectX::SimpleMath::Quaternion
		Color,		///< DirectX::SimpleMath::Color
		Object,		///< PropertyObject派生クラス
		Enum,		///< 列挙型
		AssetHandle,///< アセットハンドル
		ObjectRef,	///< オブジェクト参照
		Array,		///< 配列
		Range,		///< 範囲

		Variant,	///< 複合型

		/// @}

		/// @name 装飾
		/// @{

		Header,		///< ヘッダー

		/// @}
	};

	/**
	 * @brief プロパティ
	 */
	struct Property
	{
		std::string name = "";	///< プロパティ名

		PropertyType type = PropertyType::None;	///< プロパティタイプ

		void* value = nullptr;	///< 本体のアドレス

		std::type_index typeIndex = std::type_index(typeid(void));	///< プロパティ型のtype_index

		bool visible = true;	///< GUI上に表示するかどうか
	};

	class PropertyObject;

	/**
	 * @brief メンバ変数ポインタから実アドレスを取得するプロパティのディスクリプタ
	 */
	struct PropertyDiscripter
	{
		std::string name = "";	///< プロパティ名

		PropertyType type = PropertyType::None;	///< プロパティタイプ

		std::type_index typeIndex = std::type_index(typeid(void));	///< プロパティ型のタイプインデックス

		std::function<void* (PropertyObject*)> getAddress;	///< インスタンスを渡して実アドレスを取得する関数オブジェクト

		std::function<bool(const PropertyObject&)> isVisible = nullptr;	///< プロパティをGUI上に表示するかどうかを返す関数

		/**
		 * @brief プロパティ型へ解決する
		 * @param obj 所有者のポインタ
		 * @return 解決済みプロパティ
		 */
		Property Resolve(PropertyObject* obj) const
		{
			return Property
			{
				name,
				type,
				getAddress ? getAddress(obj) : nullptr,
				typeIndex,
				isVisible ? isVisible(*obj) : true
			};
		}
	};

	/**
	 * @brief 型からプロパティタイプを取得する
	 * @tparam T 調べる型
	 * @return 対応するプロパティタイプ
	 */
	template<typename T>
	PropertyType GetPropertyType()
	{
		// bool
		if constexpr (std::is_same_v<T, bool>) return PropertyType::Bool;
		// int
		else if constexpr (std::is_same_v<T, int>) return PropertyType::Int;
		// float
		else if constexpr (std::is_same_v<T, float>) return PropertyType::Float;
		// string
		else if constexpr (std::is_same_v<T, std::string>) return PropertyType::String;
		// Vector2
		else if constexpr (std::is_same_v<T, DirectX::SimpleMath::Vector2>) return PropertyType::Vector2;
		// Vector3
		else if constexpr (std::is_same_v<T, DirectX::SimpleMath::Vector3>) return PropertyType::Vector3;
		// Vector4
		else if constexpr (std::is_same_v<T, DirectX::SimpleMath::Vector4>) return PropertyType::Vector4;
		// Quaternion
		else if constexpr (std::is_same_v<T, DirectX::SimpleMath::Quaternion>) return PropertyType::Quaternion;
		// Color
		else if constexpr (std::is_same_v<T, DirectX::SimpleMath::Color>) return PropertyType::Color;
		// PropertyObject派生
		else if constexpr (std::is_base_of_v<PropertyObject, T>) return PropertyType::Object;
		// 列挙型
		else if constexpr (std::is_enum_v<T>) return PropertyType::Enum;
		// Handle
		else if constexpr (is_handle_v<T>) return PropertyType::AssetHandle;
		// Ref
		else if constexpr (is_ref_v<T>) return PropertyType::ObjectRef;
		// vector
		else if constexpr (is_vector<T>::value) return PropertyType::Array;
		// Range
		else if constexpr (std::is_same_v<T, Range>) return PropertyType::Range;
		// variant
		else if constexpr (is_variant<T>::value) return PropertyType::Variant;

		// その他
		else return PropertyType::None;
	}

	/**
	 * @brief 実アドレスをプロパティ用のvoid*に変換する
	 * @tparam T 型
	 * @param p 変換対象のアドレス
	 * @return 変換後のvoid*
	 */
	template<class T>
	void* ToPropertyAddress(T* p)
	{
		if constexpr (std::is_base_of_v<PropertyObject, T>) return static_cast<PropertyObject*>(p);
		else if constexpr (std::is_base_of_v<RefBase, T>) return static_cast<RefBase*>(p);
		else return p;
	}
}	// namespace RHEngine
