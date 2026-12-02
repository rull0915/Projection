/**
 * @file    AudioSource.cpp
 * @author  Hoshino Ryunosuke
 * @date    2026/07/01
 */

#include "pch.h"
#include "Components/Both/Sounds/AudioSource.h"

#include "Assets/Managers/AssetManager.h"

namespace RHEngine
{
	AudioSource::AudioSource(IComponentOwner* pOwner)
		: BothComponentBase(pOwner)
		, m_soundInstance{ nullptr }
		, m_volume{ 1.0f }
		, m_pan{ 0.0f }
		, m_pitch{ 0.0f }
		, m_loop{ false }
		, m_playOnStart{ false }
		, m_use3DAudio{ false }
		, m_pAssetManager{ nullptr }
		, m_pendingPlay{ false }
	{
		ADD_PROPERTY(AudioSource, m_audioClip);
		ADD_PROPERTY(AudioSource, m_volume);
		ADD_PROPERTY(AudioSource, m_pan);
		ADD_PROPERTY(AudioSource, m_pitch);
		ADD_PROPERTY(AudioSource, m_loop);
		ADD_PROPERTY(AudioSource, m_playOnStart);
		ADD_PROPERTY(AudioSource, m_use3DAudio);
	}

	void AudioSource::Load(Handle<AudioClip> handle)
	{
		// AssetManagerがなければ何もしない
		if (!m_pAssetManager) return;

		// ハンドルの切り替え
		m_audioClip = handle;

		RebuildSoundInstance();
	}

	// 最初のUpdate関数の直線に一度呼ばれます
	void AudioSource::Start()
	{
		// 開始時に鳴らすフラグがオンなら
		if (m_playOnStart)
		{
			m_pendingPlay = true;
		}

		// 設定の反映
		ReflectSetting();
	}

	void AudioSource::Update(const GameTimer& timer)
	{
		// インスタンスがなければ生成を試みる
		if (!m_soundInstance)
		{
			RebuildSoundInstance();
		}

		// 再生待ちなら再生
		if (m_pendingPlay && m_soundInstance)
		{
			m_soundInstance->Play(m_loop);
			m_pendingPlay = false;
		}
	}

	void AudioSource::OnValidate()
	{
		// 再読み込み
		Load(m_audioClip);

		// 設定の反映
		ReflectSetting();
	}

	void AudioSource::Play()
	{
		// インスタンスが生成されていなければ再生待ちフラグを立てる
		if (!m_soundInstance)
		{
			m_pendingPlay = true;
			return;
		}

		m_soundInstance->Stop();
		m_soundInstance->Play(m_loop);
	}

	void AudioSource::Stop() const
	{
		m_soundInstance->Stop();
	}

	void AudioSource::ReflectSetting()
	{
		m_volume = std::clamp(m_volume, 0.0f, 1.0f);
		m_pan = std::clamp(m_pan, -1.0f, 1.0f);
		m_pitch = std::clamp(m_pitch, -1.0f, 1.0f);

		if (m_soundInstance) m_soundInstance->SetVolume(m_volume);
		if (m_soundInstance) m_soundInstance->SetPan(m_pan);
		if (m_soundInstance) m_soundInstance->SetPitch(m_pitch);
	}

	void AudioSource::RebuildSoundInstance()
	{
		// AudioClipの取得
		AudioClip* clip = m_pAssetManager->Get<AudioClip>(m_audioClip);

		// インスタンス作成
		if (clip)
		{
			// サウンド
			if (auto* sound = clip->Get())
			{
				// 3Dを使用するなら
				if (m_use3DAudio)
				{
					m_soundInstance = sound->CreateInstance(DirectX::SoundEffectInstance_Use3D);
				}
				// 使わないなら
				else
				{
					m_soundInstance = sound->CreateInstance();
				}
			}
		}
	}
}	// namespace RHEngine
