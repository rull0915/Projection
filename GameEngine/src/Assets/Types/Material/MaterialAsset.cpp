/**
 * @file    MaterialAsset.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/08/05
 */

#include "pch.h"
#include "Assets/Types/Material/MaterialAsset.h"

#include "Assets/Managers/AssetManager.h"
#include "System/Render/GraphicsManager.h"
#include "Assets/EngineDefaultAssets.h"

namespace RHEngine
{
	MaterialAsset::MaterialAsset()
		: m_pixelShader{}
		, m_vertexShader{}
		, m_oldPixelShader{}
		, m_oldVertexShader{}
		, m_constantBuffers{}
		, m_isDirty{ true }
		, m_pAssetManager{ nullptr }
	{
		ADD_PROPERTY(MaterialAsset, m_vertexShader);
		ADD_PROPERTY(MaterialAsset, m_pixelShader);
	}

	// 定数バッファを更新する関数
	void MaterialAsset::UpdateConstantBuffers(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
	{
		// 再構築のチェック
		CheckAndDoRebuild();

		// 1つのステージのバッファを更新するラムダ
		auto updateStage = [&](ShaderAsset* pAsset, ShaderType type)
			{
				// nullptrなら何もしない
				if (!pAsset) return;

				// バッファをループ
				for (auto& cBuffer : pAsset->GetBuffers())
				{
					// マップのキーを生成
					auto key = std::make_pair(type, cBuffer.slot);

					// まだ存在しなければ
					if (!m_constantBuffers.contains(key))
					{
						// 新たに生成
						D3D11_BUFFER_DESC bd{};
						ZeroMemory(&bd, sizeof(bd));	// 0で埋める
						bd.Usage = D3D11_USAGE_DYNAMIC;		// 頻繁に更新されるためDYNAMIC
						bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
						bd.ByteWidth = cBuffer.size;		// バッファ全体のサイズを渡す
						bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;	// 定数バッファとしてバインド

						// 作成
						pDevice->CreateBuffer(&bd, nullptr, m_constantBuffers[key].GetAddressOf());	// バッファのComPtrのアドレスを渡す
					}

					// バッファが変更されていなければ何もしない
					if (!m_isDirty) continue;

					// バッファの更新

					// バッファを格納する配列
					std::vector<uint8_t> buf(cBuffer.size, 0);	// 1byteで1つの領域とするため8bit整数型を使用

					const auto& map = m_params[type];

					// 全パラメータを調べる
					for (auto& [name, value] : map)
					{
						// 対応するパラメータをShaderから取得
						const ShaderParam* p = pAsset->FindParam(name);

						// 対応不可のパラメータの場合
						if (!p || p->slot != cBuffer.slot || !IsCBufferParamType(p->type)) continue;

						// visitでどの型でも処理する
						std::visit([&](auto&& v) {

							// decay_tを使用して参照を外した素の型を取得
							using V = std::decay_t<decltype(v)>;

							// 定数バッファなら
							if constexpr (!std::is_same_v<V, Handle<Texture>> && !std::is_same_v<V, SamplerType>)
							{
								// データを配列内のメモリにコピーする
								// vのアドレスからサイズまでの領域を
								// バッファの先頭アドレスからオフセット分ずらしたメモリ領域にコピーします
								std::memcpy(buf.data() + p->offset, &v, p->size);
							}
						}, value.value);
					}

					// DYNAMICなのでmapで書き換える
					D3D11_MAPPED_SUBRESOURCE mapped;

					// CPUがアクセスできる領域を取得
					pContext->Map(
						m_constantBuffers[key].Get(), // 書き換え対象のバッファ
						0,	// SubResource番号 Bufferの場合は0
						D3D11_MAP_WRITE_DISCARD,	// 既存の内容を破棄し新しい領域を確保
						0, &mapped
					);

					// メモリを書き換える
					std::memcpy(mapped.pData, buf.data(), buf.size());

					// アクセス終了を通知
					pContext->Unmap(m_constantBuffers[key].Get(), 0);
				}
			};

		// アセットマネージャーが設定されていなければ更新不可
		if (!m_pAssetManager) return;

		// 各ステージを更新
		updateStage(m_pAssetManager->Get<ShaderAsset>(m_pixelShader), ShaderType::Pixel);
		updateStage(m_pAssetManager->Get<ShaderAsset>(m_vertexShader), ShaderType::Vertex);

		// 変更済みフラグをリセット
		m_isDirty = false;
	}

	const std::unordered_map<std::string, MaterialAsset::Parameter>& MaterialAsset::GetParams(ShaderType type) const
	{
		// エラー用static変数
		static std::unordered_map<std::string, Parameter> s_error{};

		// 検索
		auto it = m_params.find(type);

		// 見つかれば
		if (it != m_params.end()) return it->second;

		// なければエラー値
		return s_error;
	}

	std::unordered_map<std::string, MaterialAsset::Parameter>& MaterialAsset::GetPendingParams(ShaderType type)
	{
		// エラー用static変数
		static std::unordered_map<std::string, Parameter> s_error{};

		// 検索
		auto it = m_pendingParams.find(type);

		// 見つかれば
		if (it != m_pendingParams.end()) return it->second;

		// なければエラー値
		return s_error;
	}

	bool MaterialAsset::Apply(ID3D11DeviceContext* pContext, const SamplerList& samplerList)
	{
		// アセットマネージャがなければ解決不可
		if (!m_pAssetManager) return false;

		bool vsBind = true;

		// 頂点シェーダー
		if (!BindShader(pContext, samplerList, ShaderType::Vertex))
		{
			// 失敗した場合リセット
			pContext->VSSetShader(nullptr, nullptr, 0);

			// vsがない場合不可
			vsBind = false;
		}

		// ピクセルシェーダー
		if (!BindShader(pContext, samplerList, ShaderType::Pixel))
		{
			pContext->PSSetShader(nullptr, nullptr, 0);	
		}

		return vsBind;
	}

	bool MaterialAsset::BindShader(ID3D11DeviceContext* pContext, const SamplerList& samplerList, ShaderType type)
	{
		// シェーダーを取得
		auto* pShader = GetShaderAsset(type);

		// なければ失敗
		if (!pShader || pShader->GetStatus() != LoadStatus::Loaded)
		{
			return false;
		}

		// バインド
		pShader->Bind(pContext);

		// 全定数バッファを走査
		for (auto& [key, buf] : m_constantBuffers)
		{
			// ステージごとに処理
			switch (key.first)
			{
				// 頂点シェーダ
			case ShaderType::Vertex:
				pContext->VSSetConstantBuffers(key.second, 1, buf.GetAddressOf());
				break;
			case ShaderType::Pixel:
				pContext->PSSetConstantBuffers(key.second, 1, buf.GetAddressOf());
				break;
			default:
				break;
			}
		}

		// リソースのバインド
		for (auto& [name, value] : m_params[type])
		{
			// なければ次へ
			if (!pShader) continue;

			// variantとして取得
			if (auto* t = std::get_if<TextureVariant>(&value.value))
			{
				// 型によって処理を変更
				std::visit([&](auto&& v) {

					// decay_tを使用して参照を外した素の型を取得
					using V = std::decay_t<decltype(v)>;

					if constexpr (std::is_same_v<V, Handle<Texture>>)
					{
						// テクスチャを取得
						auto* pTex = m_pAssetManager->Get<Texture>(v);

						// バインド
						BindTexture(pContext, pShader, pTex, name, type);
					}
					else if constexpr (std::is_same_v<V, Handle<RenderTargetAsset>>)
					{
						// テクスチャを取得
						auto* pTex = m_pAssetManager->Get<RenderTargetAsset>(v);

						// バインド
						BindRenderTarget(pContext, pShader, pTex, name, type);
					}
					}, *t
				);
			}
			// SamplerTypeとして取得
			else if (auto* pSampler = std::get_if<SamplerType>(&value.value))
			{
				// サンプラーを取得
				auto& sampler = samplerList.GetSampler(*pSampler);

				// バインド
				BindSampler(pContext, samplerList, pShader, sampler, name, type);
			}
		}

		// 成功
		return true;
	}

	void MaterialAsset::SetShader(Handle<ShaderAsset> shader, ShaderType type)
	{
		switch (type)
		{
		case RHEngine::ShaderType::Vertex:
			m_vertexShader = shader;
			break;
		case RHEngine::ShaderType::Pixel:
			m_pixelShader = shader;
			break;
		default:
			break;
		}
	}

	std::vector<Property> MaterialAsset::GetProperties()
	{
		// 再構築のチェック
		CheckAndDoRebuild();

		// デフォルトのプロパティを取得
		std::vector<Property> properties = PropertyObject::GetProperties();

		// ヘッダー装飾を追加する関数
		auto addHeader = [&](const std::string& name)
			{
				Property prop{};
				prop.name = name;
				prop.type = PropertyType::Header;

				properties.push_back(prop);
			};

		// 各ステージの全パラメータを追加するラムダ式
		auto addParams = [&](ShaderType type)
			{
				// パラメータを取得
				if (!m_params.contains(type)) return;

				auto& params = m_params[type];

				for (auto& param : params)
				{
					properties.push_back(CreatePropertyFromParameter(param.first, param.second));
				}
			};

		// VS
		addHeader("VertexShader");
		addParams(ShaderType::Vertex);

		// PS
		addHeader("PixelShader");
		addParams(ShaderType::Pixel);

		return properties;
	}

	void MaterialAsset::BindTexture(ID3D11DeviceContext* pContext, ShaderAsset* pShader, RHEngine::Texture* pTexture, const std::string& name, ShaderType type)
	{
		// パラメータを取得
		auto* param = pShader->FindParam(name);

		// テクスチャパラメータではない場合処理しない
		if (!param || !IsTextureParamType(param->type)) return;

		// 指定スロットへ SRV をセットするラムダ(nullptr ならクリア)
		auto setSRV = [&](ID3D11ShaderResourceView* const* ppSrv)
			{
				switch (type)
				{
				case ShaderType::Pixel:  pContext->PSSetShaderResources(param->slot, 1, ppSrv); break;
				case ShaderType::Vertex: pContext->VSSetShaderResources(param->slot, 1, ppSrv); break;
				default: break;
				}
			};

		// リセット用の静的なnullSRV
		static ID3D11ShaderResourceView* const s_nullSRV = nullptr;

		// テクスチャがない場合
		if (!pTexture)
		{
			// Texture2Dならデフォルトテクスチャを使用
			if (param->type == ShaderParamType::Texture2D)
				pTexture = m_pAssetManager->GetAssetFromUUID<Texture>(DefaultAsset::DEFAULT_SPRITE);

			// @TODO TextureCubeの場合のデフォルトテクスチャを用意
		}

		// テクスチャの次元とパラメータの次元が一致しているか調べる
		bool isSameDimention =
			pTexture && (
			(param->type == ShaderParamType::Texture2D && pTexture->GetDimention() == D3D_SRV_DIMENSION::D3D11_SRV_DIMENSION_TEXTURE2D) ||
			(param->type == ShaderParamType::TextureCube && pTexture->GetDimention() == D3D_SRV_DIMENSION::D3D11_SRV_DIMENSION_TEXTURECUBE));

		// バインドする条件を満たさない場合リセットし終了
		if (!pTexture || pTexture->GetStatus() != LoadStatus::Loaded || !isSameDimention)
		{
			setSRV(&s_nullSRV);

			return;
		}

		setSRV(pTexture->GetAddressOf());
	}

	void MaterialAsset::BindRenderTarget(ID3D11DeviceContext* pContext, ShaderAsset* pShader, RHEngine::RenderTargetAsset* pTexture, const std::string& name, ShaderType type)
	{
		// パラメータを取得
		auto* param = pShader->FindParam(name);

		// テクスチャパラメータではない場合処理しない
		// 次元は2Dのみ対応する
		if (!param || !(param->type == ShaderParamType::Texture2D)) return;

		// 指定スロットへ SRV をセットするラムダ(nullptr ならクリア)
		auto setSRV = [&](ID3D11ShaderResourceView* const* ppSrv)
			{
				switch (type)
				{
				case ShaderType::Pixel:  pContext->PSSetShaderResources(param->slot, 1, ppSrv); break;
				case ShaderType::Vertex: pContext->VSSetShaderResources(param->slot, 1, ppSrv); break;
				default: break;
				}
			};

		// リセット用の静的なnullSRV
		static ID3D11ShaderResourceView* const s_nullSRV = nullptr;

		// テクスチャがない場合
		if (!pTexture)
		{
			// @TODO デフォルトテクスチャを用意
		}

		// バインドする条件を満たさない場合リセットし終了
		if (!pTexture || pTexture->GetStatus() != LoadStatus::Loaded)
		{
			setSRV(&s_nullSRV);
			return;
		}

		auto srv = pTexture->GetShaderResourceView();
		setSRV(&srv);
	}

	void MaterialAsset::BindSampler(ID3D11DeviceContext* pContext, const SamplerList& samplerList, ShaderAsset* pShader, Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler, const std::string& name, ShaderType type)
	{
		// サンプラーがなければリニアラップを使用
		if (!sampler)
		{
			sampler = samplerList.GetSampler(SamplerType::LinearWrap).Get();
		}

		// パラメータを取得
		auto* param = pShader->FindParam(name);

		// 対応していなければ何もしない
		if (!param || !IsSamplerParamType(param->type)) return;

		// 取得できたら対応するステージを調べる
		switch (type)
		{
			// PS
		case ShaderType::Pixel:
		{
			pContext->PSSetSamplers(param->slot, 1, sampler.GetAddressOf());
			break;
		}
			// VS
		case ShaderType::Vertex:
		{
			pContext->VSSetSamplers(param->slot, 1, sampler.GetAddressOf());
			break;
		}
		default:
			break;
		}
	}

	void MaterialAsset::RebuildParams()
	{
		// 新しいパラメータマップを用意
		std::unordered_map<ShaderType, std::unordered_map<std::string, Parameter>> newParams;

		// 1つのステージを作り直すラムダ式
		auto processShader = [&](ShaderAsset* pShader, ShaderType stage)
			{
				if (!pShader) return;

				auto& oldParams = m_params[stage];
				auto& pending = m_pendingParams[stage]; // ローダーで設定された未解決のパラメータを取得

				auto& newOnceParams = newParams[stage];

				for (const auto& param : pShader->GetParams())
				{
					// 未解決パラメータに存在していれば優先して取得
					if (pending.contains(param.name))
					{
						newOnceParams[param.name] = pending[param.name];
					}
					// すでに旧パラメータに存在していればその値を引き継ぐ
					else if (oldParams.contains(param.name))
					{
						newOnceParams[param.name] = oldParams[param.name];
					}
					// 新しいパラメータなら型に応じたデフォルト値を設定
					else
					{
						newOnceParams[param.name] = { param.type, MaterialParams::GetDefaultParam(param.type) };
					}
				}
			};

		// 全シェーダーから最新パラメータを作り直す
		if (m_pAssetManager)
		{
			processShader(m_pAssetManager->Get(m_vertexShader), ShaderType::Vertex);
			processShader(m_pAssetManager->Get(m_pixelShader), ShaderType::Pixel);
		}

		// 古いパラメータを新しいパラメータで上書き
		m_params = std::move(newParams);

		// 未解決パラメータをクリア
		m_pendingParams.clear();

		// プロパティ変更
		m_isDirty = true;
	}

	Property MaterialAsset::CreatePropertyFromParameter(const std::string& name, Parameter& parameter)
	{
		// variantの中身のアドレスを取得
		return std::visit([&](auto&& val) { return CreateProperty(name, &val); }, parameter.value);
	}

	void MaterialAsset::CheckAndDoRebuild()
	{
		// アセットマネージャーがなければ再構築不可
		if (!m_pAssetManager) return;

		// 再構築の必要があるか調べる
		bool needRebuild =
			m_vertexShader != m_oldVertexShader ||
			m_pixelShader != m_oldPixelShader;

		if (!needRebuild) return;

		// 各ステージのシェーダーを取得
		auto* pVs = m_pAssetManager->Get(m_vertexShader);
		auto* pPs = m_pAssetManager->Get(m_pixelShader);

		// VSが存在し、かつロードが終わっているかチェック
		bool vsReady = !m_vertexShader.IsValid() || (pVs && pVs->GetStatus() == LoadStatus::Loaded);

		// PSは設定されていないか、設定されている場合はロードが終わっているかチェック
		bool psReady = !m_pixelShader.IsValid() || (pPs && pPs->GetStatus() == LoadStatus::Loaded);

		// 両方問題がなければ
		if (vsReady && psReady) {
			RebuildParams();		// 再構築

			m_oldPixelShader = m_pixelShader;
			m_oldVertexShader = m_vertexShader;
		}
	}

	ShaderAsset* MaterialAsset::GetShaderAsset(ShaderType type)
	{
		switch (type)
		{
			// 頂点シェーダ
		case RHEngine::ShaderType::Vertex:
			return m_pAssetManager->Get<ShaderAsset>(m_vertexShader);
			// ピクセルシェーダ
		case RHEngine::ShaderType::Pixel:
			return m_pAssetManager->Get<ShaderAsset>(m_pixelShader);
		default:
			return nullptr;
		}
	}
}	// namespace RHEngine
