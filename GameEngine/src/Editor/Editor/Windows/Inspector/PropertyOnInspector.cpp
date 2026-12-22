/**
 * @file    PropertyOnInspector.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/07/17
 */

#include "pch.h"

#ifdef RH_EDITOR

#include "PropertyOnInspector.h"
#include "Assets/Managers/AssetManager.h"
#include "GameObject/GameObject.h"
#include "Scene/Scene.h"

#include "ThirdParty/imgui/imgui.h"
#include "ThirdParty/imgui/imgui_stdlib.h"

#include "Editor/Editor/HandlePayload.h"
#include "Common/ObjectReference.h"
#include "Math/Range.h"

namespace RHEngine
{
	bool PropertyOnInspector::DrawPropertyObject(PropertyObject* pObject, bool readOnly)
	{
		// 変更フラグ
		bool changed = false;

		ImGui::BeginDisabled(readOnly);

		// 全プロパティを表示
		for(auto& p : pObject->GetProperties())
		{
			if (DrawProperty(&p)) changed = true;
		}

		ImGui::EndDisabled();

		// 変更時関数を呼び出す
		if (changed)
			pObject->OnValidate();

		return changed;
	}

	bool PropertyOnInspector::DrawProperty(Property* pProperty)
	{
		if (!pProperty || !pProperty->visible) return false;

		// 名前を取得
		std::string name = pProperty->name;

		// 空時の例外処理
		if (name.empty()) name = "Property";

		// 変更フラグ
		bool changed = false;

		ImGui::PushID(pProperty->value);

		// タイプによって分岐
		switch (pProperty->type)
		{
			// int
		case PropertyType::Int:
			changed = ImGui::DragInt(name.c_str(), static_cast<int*>(pProperty->value));
			break;

			// float
		case PropertyType::Float:
			changed = ImGui::DragFloat(name.c_str(), static_cast<float*>(pProperty->value), 0.1f);
			break;

			// bool
		case PropertyType::Bool:
			changed = ImGui::Checkbox(name.c_str(), static_cast<bool*>(pProperty->value));
			break;

			// std::string
		case PropertyType::String:
			changed = ImGui::InputText(name.c_str(), static_cast<std::string*>(pProperty->value)
			);
			break;

			// Vector2
		case PropertyType::Vector2:
			changed = ImGui::DragFloat2(name.c_str(), &static_cast<DirectX::SimpleMath::Vector2*>(pProperty->value)->x, 0.1f);
			break;

			// Vector3
		case PropertyType::Vector3:
			changed = ImGui::DragFloat3(name.c_str(), &static_cast<DirectX::SimpleMath::Vector3*>(pProperty->value)->x, 0.1f);
			break;

			// Vector4
		case PropertyType::Vector4:
			changed = ImGui::DragFloat4(name.c_str(), &static_cast<DirectX::SimpleMath::Vector4*>(pProperty->value)->x, 0.1f);
			break;

			// Quaternion 
		case PropertyType::Quaternion: 
			changed = DrawQuaternion(pProperty);
			break;

			// Color
		case PropertyType::Color:
			changed = ImGui::ColorEdit4(name.c_str(), &static_cast<DirectX::SimpleMath::Color*>(pProperty->value)->x);
			break;

			// PropertyObject派生
		case PropertyType::Object:
			changed = DrawObject(pProperty);
			break;

			// 列挙型
		case PropertyType::Enum: 
			changed = DrawEnum(pProperty);
			break;

			// AssetHandle
		case PropertyType::AssetHandle: 
			changed = DrawAssetHandle(pProperty);
			break;

			// 参照型
		case PropertyType::ObjectRef:		
			changed = DrawReference(pProperty);
			break;

			// 配列
		case PropertyType::Array:
			changed = DrawArray(pProperty);
			break;

			// 範囲
		case PropertyType::Range:
			changed = DrawRange(pProperty);
			break;

			// ヘッダ
		case PropertyType::Header:
			ImGui::Spacing();
			ImGui::SeparatorText(pProperty->name.c_str());
			break;

			// variant
		case PropertyType::Variant:
			changed = DrawVariant(pProperty);
			break;

		default:
			break;
		}

		ImGui::PopID();

		return changed;
	}

	bool PropertyOnInspector::DrawQuaternion(Property* pProperty)
	{
		bool changed = false;

		// クォータニオンポインタに変換
		DirectX::SimpleMath::Quaternion* pQuarternion = static_cast<DirectX::SimpleMath::Quaternion*>(pProperty->value);

		// キャッシュされているオイラー角を取得
		DirectX::SimpleMath::Vector3 euler = m_quaternionCache;

		// 編集中でなければ新たにオイラー角を生成
		if (!m_quaternionEditing) euler = pQuarternion->ToEuler();

		// 表示
		changed = ImGui::DragFloat3(pProperty->name.c_str(), &euler.x, DirectX::XM_PI / 128);

		// クリックされたフレームならキャッシュを初期化
		if (ImGui::IsItemActivated()) m_quaternionCache = pQuarternion->ToEuler();

		// それ以外ならキャッシュを更新
		else m_quaternionCache = euler;

		// 編集中フラグの更新
		m_quaternionEditing = ImGui::IsItemActive();

		// 変更時
		if (changed)
		{
			// 変更
			*pQuarternion = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(euler.y, euler.x, euler.z);
		}

		return changed;
	}

	bool PropertyOnInspector::DrawObject(Property* pProperty)
	{
		bool changed = false;

		// ツリーの開始
		if (ImGui::TreeNode(pProperty->name.c_str()))
		{
			// 表示
			changed = DrawPropertyObject(static_cast<PropertyObject*>(pProperty->value));

			// ツリーの終了
			ImGui::TreePop();
		}

		return changed;
	}

	bool PropertyOnInspector::DrawEnum(Property* pProperty)
	{
		bool changed = false;

		// 列挙型管理クラスを取得
		auto& registry = EnumRegistry::Instance();

		// 列挙子の文字列配列を取得
		std::vector<std::string> names = registry.GetNames(pProperty->typeIndex);

		// 現在の列挙子名を取得
		std::string currentName = registry.GetCurrentName(pProperty->typeIndex, pProperty->value);

		// コンボボックス表示
		if (ImGui::BeginCombo(pProperty->name.c_str(), currentName.c_str()))
		{
			// 開かれたら全列挙子を表示
			for (auto& name : names)
			{
				// 選択中かどうか
				bool selected = (name == currentName);

				// 選択肢を表示
				if (ImGui::Selectable(name.c_str(), selected))
				{
					// 選ばれたらセット
					registry.SetByName(pProperty->typeIndex, pProperty->value, name);

					// フラグをオン
					changed = true;
				}

				// 開かれたときのデフォルトを自分に指定
				if (selected) ImGui::SetItemDefaultFocus();
			}

			// コンボボックスを終了
			ImGui::EndCombo();
		}

		return changed;
	}

	bool PropertyOnInspector::DrawAssetHandle(Property* pProperty)
	{
		bool changed = false;

		// UUIDを取得
		UUID uuid = AssetPropertyRegistry::Instance().GetUUID(pProperty->typeIndex, pProperty->value, m_assetManager);

		// 本体を取得
		AssetBase* asset = m_assetManager.GetFromUnTypeHandle(m_assetManager.GetHandle(uuid));

		// UUIDから名前を取得
		std::string name = (uuid == 0 || !asset) ? "" : asset->GetName();

		ImGui::Text(pProperty->name.c_str());

		ImGui::SameLine();

		// 表示
		ImGui::Selectable(name.c_str(), false);

		// 描画リストを取得
		ImDrawList* pDrawList = ImGui::GetWindowDrawList();

		// Rectを追加
		pDrawList->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(255, 255, 255, 64));

		// ドラッグを受け取る
		if (ImGui::BeginDragDropTarget())
		{
			// ASSETがドロップされたら
			if (const ImGuiPayload* pPayload = ImGui::AcceptDragDropPayload("ASSET"))
			{
				// HandlePayloadに変換
				HandlePayload* pay = static_cast<HandlePayload*>(pPayload->Data);

				// type_indexが一致しなければ何もしない
				if (pay->type == pProperty->typeIndex)
				{
					// ハンドルを変更する
					AssetPropertyRegistry::Instance().Assign(pProperty->typeIndex, pProperty->value, pay->handle);

					changed = true;
				}
			}

			ImGui::EndDragDropTarget();
		}

		// リセットボタン
		if (ImGui::Button("Reset"))
		{
			// ハンドルを変更する
			AssetPropertyRegistry::Instance().Assign(pProperty->typeIndex, pProperty->value, ERROR_UNTYPE_HANDLE);

			changed = true;
		}

		return changed;
	}

	bool PropertyOnInspector::DrawReference(Property* pProperty)
	{
		bool changed = false;

		// RefBaseに変換
		RefBase* pRefBase = static_cast<RefBase*>(pProperty->value);

		UUID preID = pRefBase->GetUUID();

		// 変数名を表示
		ImGui::Text(pProperty->name.c_str());

		// 同じライン
		ImGui::SameLine();

		// 表示

		// ObjRefから名前を取得
		PropertyObject* refObj = pRefBase->GetPropertyObject();

		std::string name = "";

		// 設定されているとき
		if (refObj)
		{
			if (GameObject* gameObj = dynamic_cast<GameObject*>(refObj))
			{
				name = gameObj->GetName();
			}
			else if (ComponentBase* compObj = dynamic_cast<ComponentBase*>(refObj))
			{
				name = compObj->GetOwn()->GetName();
			}
		}

		ImGui::Selectable(name.c_str(), false);

		// 描画リストを取得
		ImDrawList* pDrawList = ImGui::GetWindowDrawList();

		// Rectを追加
		pDrawList->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), IM_COL32(255, 255, 255, 64));

		// ドラッグを受け取る
		if (ImGui::BeginDragDropTarget())
		{
			// GAMEOBJECTがドロップされたら
			if (const ImGuiPayload* pPayload = ImGui::AcceptDragDropPayload("GAMEOBJECT"))
			{
				// GameObjectに変換
				GameObject* pObject = static_cast<GameObject*>(pPayload->Data);

				// UUIDをセット
				pRefBase->SetUUID(pObject->GetUUID());

				// シーン経由で参照解決
				changed = m_pScene->ResolveRef(pRefBase);

				// 解決失敗した場合
				if (!changed)
				{
					// コンポーネントをチェック
					for (auto& component : pObject->GetAllComponents())
					{
						// UUIDをセット
						pRefBase->SetUUID(component->GetUUID());

						// シーン経由で参照解決
						// 成功すればその時点で終了
						if (changed = m_pScene->ResolveRef(pRefBase)) break;
					}
				}

				// 全て失敗した場合
				if (!changed)
				{
					// UUIDを戻す
					pRefBase->SetUUID(preID);
				}
			}

			// COMPONENTがドロップされたら
			else if (const ImGuiPayload* pPayload = ImGui::AcceptDragDropPayload("COMPONENT"))
			{
				// Componentに変換
				ComponentBase* pObject = static_cast<ComponentBase*>(pPayload->Data);

				// UUIDをセット
				pRefBase->SetUUID(pObject->GetUUID());

				// シーン経由で参照解決
				changed = m_pScene->ResolveRef(pRefBase);
			}

			ImGui::EndDragDropTarget();
		}

		return changed;
	}

	bool PropertyOnInspector::DrawArray(Property* pProperty)
	{
		bool changed = false;

		// 配列型管理クラスを取得
		auto& registry = ArrayRegistry::Instance();

		std::type_index idx = pProperty->typeIndex;
		void* pValue = pProperty->value;

		// ツリーの開始
		if (ImGui::TreeNode(pProperty->name.c_str()))
		{
			// サイズ分ループ
			for (size_t i = 0; i < registry.GetSize(idx, pValue); ++i)
			{
				// 一時Propertyを作成
				Property tempProperty = registry.GetProperty(idx, pValue, i);

				// 描画
				bool c = DrawProperty(&tempProperty);

				// 変更フラグ更新
				if (c) changed = true;
			}

			// 追加ボタン
			if (ImGui::Button(" + "))
			{
				// 追加
				registry.AddElement(idx, pValue);
				changed = true;
			}

			ImGui::SameLine();

			// 削除ボタン
			if (ImGui::Button(" － "))
			{
				// 削除
				registry.PopBackElement(idx, pValue);
				changed = true;
			}

			// ツリーの終了
			ImGui::TreePop();
		}

		return changed;
	}

	bool PropertyOnInspector::DrawRange(Property* pProperty)
	{
		// Rangeに変換
		Range* pRange = static_cast<Range*>(pProperty->value);

		// 値変更用の変数
		float pValue = *pRange;

		bool changed = ImGui::SliderFloat(pProperty->name.c_str(), &pValue, pRange->GetMin(), pRange->GetMax());

		*pRange = pValue;

		return changed;
	}

	bool PropertyOnInspector::DrawVariant(Property* pProperty)
	{
		bool changed = false;

		// variant型管理クラスを取得
		auto& registry = VariantRegistry::Instance();

		//------ 型選択のコンボボックスを表示 ------//

		// 列挙子の文字列配列を取得
		std::vector<std::string> names = registry.GetNames(pProperty->typeIndex);

		// 現在の列挙子名を取得
		std::string currentName = registry.GetCurrentName(pProperty->typeIndex, pProperty->value);

		// コンボボックス表示
		if (ImGui::BeginCombo(pProperty->name.c_str(), currentName.c_str()))
		{
			// 開かれたら全列挙子を表示
			for (auto& name : names)
			{
				// 選択中かどうか
				bool selected = (name == currentName);

				// 選択肢を表示
				if (ImGui::Selectable(name.c_str(), selected))
				{
					// 選ばれたらセット
					registry.SetByName(pProperty->typeIndex, pProperty->value, name);

					// フラグをオン
					changed = true;
				}

				// 開かれたときのデフォルトを自分に指定
				if (selected) ImGui::SetItemDefaultFocus();
			}

			// コンボボックスを終了
			ImGui::EndCombo();
		}

		ImGui::Indent();
		Property inner = registry.GetProperty(pProperty->typeIndex, pProperty->value);
		if (DrawProperty(&inner)) changed = true;
		ImGui::Unindent();

		return changed;
	}
}	// namespace RHEngine

#endif // RH_EDITOR
