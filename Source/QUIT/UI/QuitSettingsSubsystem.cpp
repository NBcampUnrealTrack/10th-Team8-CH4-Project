// QuitSettingsSubsystem.cpp
#include "UI/QuitSettingsSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

// 이 파일 안에서만 쓰는 값
namespace
{
	// 저장 위치: GameUserSettings.ini의 [QuitSettings] (메인 메뉴의 닉네임 · IP가 들어 있는 파일과 같은 파일)
	const TCHAR* SettingsConfigSection = TEXT("QuitSettings");

	// 배경음 Sound Class. 배경음 소리의 Sound Class를 이것으로 바꾸면 배경음 슬라이더를 따른다.
	const TCHAR* MusicSoundClassPath = TEXT("/Game/LSH/Audio/SC_BGM.SC_BGM");

	// 프로젝트 기본 Sound Class를 못 읽었을 때 쓰는 엔진 기본값
	const TCHAR* EngineMasterSoundClassPath = TEXT("/Engine/EngineSounds/Master.Master");

	// ini에 저장할 때 쓰는 이름
	const TCHAR* VolumeKey(EQuitSoundChannel Channel)
	{
		switch (Channel)
		{
		case EQuitSoundChannel::Music:
			return TEXT("MusicVolume");
		case EQuitSoundChannel::Effects:
			return TEXT("EffectsVolume");
		default:
			return TEXT("MasterVolume");
		}
	}
}

void UQuitSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadVolumes();

	// 효과음 = 프로젝트 기본 Sound Class. 새로 만든 소리는 저절로 이 Sound Class가 된다.
	if (const UAudioSettings* AudioSettings = GetDefault<UAudioSettings>())
	{
		EffectsSoundClass = Cast<USoundClass>(AudioSettings->DefaultSoundClassName.TryLoad());
	}
	if (!EffectsSoundClass)
	{
		EffectsSoundClass = LoadObject<USoundClass>(nullptr, EngineMasterSoundClassPath);
	}

	// 배경음 = SC_BGM. 아직 안 만들었으면 조용히 넘어간다. (LOAD_NoWarn | LOAD_Quiet: 못 찾아도 경고 로그를 남기지 않음)
	MusicSoundClass = LoadObject<USoundClass>(nullptr, MusicSoundClassPath, nullptr, LOAD_NoWarn | LOAD_Quiet);

	// 맵이 열릴 때마다(메인 메뉴 → 게임 맵) 볼륨을 다시 건다.
	WorldInitHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UQuitSettingsSubsystem::HandleWorldInitializedActors);
}

void UQuitSettingsSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitHandle);
	SaveVolumes();

	Super::Deinitialize();
}

float UQuitSettingsSubsystem::GetVolume(EQuitSoundChannel Channel) const
{
	switch (Channel)
	{
	case EQuitSoundChannel::Music:
		return MusicVolume;
	case EQuitSoundChannel::Effects:
		return EffectsVolume;
	default:
		return MasterVolume;
	}
}

void UQuitSettingsSubsystem::SetVolume(EQuitSoundChannel Channel, float Volume)
{
	const float NewVolume = FMath::Clamp(Volume, 0.f, 1.f);
	float& Target = VolumeRef(Channel);
	if (FMath::IsNearlyEqual(Target, NewVolume))
	{
		return;
	}

	Target = NewVolume;
	bVolumesDirty = true;

	// 슬라이더를 움직이는 동안 바로 들리게 지금 맵에 건다.
	ApplyVolumes();
}

void UQuitSettingsSubsystem::ResetVolumes()
{
	SetVolume(EQuitSoundChannel::Master, GetDefaultVolume(EQuitSoundChannel::Master));
	SetVolume(EQuitSoundChannel::Music, GetDefaultVolume(EQuitSoundChannel::Music));
	SetVolume(EQuitSoundChannel::Effects, GetDefaultVolume(EQuitSoundChannel::Effects));
}

void UQuitSettingsSubsystem::SaveVolumes()
{
	if (!bVolumesDirty || !GConfig)
	{
		return;
	}

	GConfig->SetFloat(SettingsConfigSection, VolumeKey(EQuitSoundChannel::Master), MasterVolume, GGameUserSettingsIni);
	GConfig->SetFloat(SettingsConfigSection, VolumeKey(EQuitSoundChannel::Music), MusicVolume, GGameUserSettingsIni);
	GConfig->SetFloat(SettingsConfigSection, VolumeKey(EQuitSoundChannel::Effects), EffectsVolume, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);   // 바로 파일에 쓴다. (게임이 갑자기 꺼져도 남게)

	bVolumesDirty = false;
}

float UQuitSettingsSubsystem::GetDefaultVolume(EQuitSoundChannel Channel)
{
	return Channel == EQuitSoundChannel::Music ? 0.7f : 1.f;
}

void UQuitSettingsSubsystem::ApplyVolumes()
{
	const UGameInstance* GameInstance = GetGameInstance();
	ApplyVolumesToWorld(GameInstance ? GameInstance->GetWorld() : nullptr);
}

void UQuitSettingsSubsystem::HandleWorldInitializedActors(const UWorld::FActorsInitializedParams& Params)
{
	// PIE로 창을 여러 개 띄우면 창마다 GameInstance가 따로다. 내 GameInstance의 맵일 때만 건다.
	if (Params.World && Params.World->GetGameInstance() == GetGameInstance())
	{
		ApplyVolumesToWorld(Params.World);
	}
}

void UQuitSettingsSubsystem::ApplyVolumesToWorld(UWorld* World)
{
	if (!World)
	{
		return;
	}

	// Sound Mix는 처음 한 번만 코드로 만든다. 에셋으로 만들지 않아도 되고, 다른 사람 화면에는 영향이 없다.
	if (!VolumeMix)
	{
		VolumeMix = NewObject<USoundMix>(this, TEXT("QuitVolumeMix"));
		VolumeMix->FadeInTime = 0.f;    // 켜자마자 그 볼륨으로
		VolumeMix->FadeOutTime = 0.f;
		VolumeMix->Duration = -1.f;     // 끄기 전까지 계속
	}

	// Sound Class별 볼륨을 덮어쓴다. 0초 만에 바꾸고, 그 밑의 자식 Sound Class에도 같이 건다.
	if (EffectsSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, VolumeMix, EffectsSoundClass, MasterVolume * EffectsVolume, 1.f, 0.f, true);
	}
	if (MusicSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, VolumeMix, MusicSoundClass, MasterVolume * MusicVolume, 1.f, 0.f, true);
	}

	// Sound Mix를 켠다. 맵마다 한 번만 켜고, 그 뒤로는 위의 덮어쓰기만으로 볼륨이 바뀐다.
	if (MixWorld.Get() != World)
	{
		UGameplayStatics::PushSoundMixModifier(World, VolumeMix);
		MixWorld = World;
	}
}

void UQuitSettingsSubsystem::LoadVolumes()
{
	MasterVolume = GetDefaultVolume(EQuitSoundChannel::Master);
	MusicVolume = GetDefaultVolume(EQuitSoundChannel::Music);
	EffectsVolume = GetDefaultVolume(EQuitSoundChannel::Effects);
	bVolumesDirty = false;

	if (!GConfig)
	{
		return;
	}

	const EQuitSoundChannel Channels[] = { EQuitSoundChannel::Master, EQuitSoundChannel::Music, EQuitSoundChannel::Effects };
	for (const EQuitSoundChannel Channel : Channels)
	{
		float Saved = 0.f;
		if (GConfig->GetFloat(SettingsConfigSection, VolumeKey(Channel), Saved, GGameUserSettingsIni))
		{
			VolumeRef(Channel) = FMath::Clamp(Saved, 0.f, 1.f);
		}
	}
}

float& UQuitSettingsSubsystem::VolumeRef(EQuitSoundChannel Channel)
{
	switch (Channel)
	{
	case EQuitSoundChannel::Music:
		return MusicVolume;
	case EQuitSoundChannel::Effects:
		return EffectsVolume;
	default:
		return MasterVolume;
	}
}
