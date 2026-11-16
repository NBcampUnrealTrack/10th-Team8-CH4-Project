// QuitSettingsSubsystem.h
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/World.h"                   // UWorld::FActorsInitializedParams (맵이 열릴 때 소리 설정을 다시 걸려고)
#include "QuitSettingsSubsystem.generated.h"

class USoundMix;
class USoundClass;

/** 볼륨 종류 (설정 창의 슬라이더 세 개) */
UENUM(BlueprintType)
enum class EQuitSoundChannel : uint8
{
	/** 전체 볼륨. 배경음 · 효과음 둘 다에 곱해진다. */
	Master	UMETA(DisplayName = "전체 볼륨"),

	/** 배경음: Sound Class가 SC_BGM인 소리 */
	Music	UMETA(DisplayName = "배경음"),

	/** 효과음: Sound Class를 따로 정하지 않은 모든 소리 (프로젝트 기본 Sound Class) */
	Effects	UMETA(DisplayName = "효과음"),
};

/**
 * 소리 설정(볼륨)을 들고 있고 실제 소리에 거는 곳 (담당: UI 파트)
 * - GameInstance에 붙어 있어서 맵이 바뀌어도 남는다. 따로 설정하지 않아도 엔진이 알아서 만든다.
 * - 볼륨 세 개(전체 · 배경음 · 효과음, 0 ~ 1)를 GameUserSettings.ini의 [QuitSettings]에 저장하고, 켤 때 읽어 온다.
 * - 소리에 거는 방법: 이 컴퓨터에서만 쓰는 Sound Mix 하나에 Sound Class별 볼륨을 넣고 켜 둔다.
 *     효과음 = 프로젝트 기본 Sound Class (Project Settings → Audio → Default Sound Class).
 *              새로 만든 소리는 저절로 이 Sound Class가 돼서, 따로 정하지 않은 소리는 모두 효과음 슬라이더를 따른다.
 *     배경음 = /Game/LSH/Audio/SC_BGM. 배경음 소리의 Sound Class를 이것으로 바꾸면 배경음 슬라이더를 따른다.
 *     둘 다 전체 볼륨이 곱해진다. (효과음 소리의 볼륨 = 전체 × 효과음)
 *   → 다른 사람의 소리 에셋을 고치지 않아도 전체 · 효과음 슬라이더가 먹는다.
 * - 맵이 열릴 때마다(메인 메뉴 → 게임 맵) 저절로 다시 건다.
 * - 설정 창(UQuitSettingsWidget)이 슬라이더를 움직일 때마다 SetVolume으로 바로 바꾸고, 손을 떼거나 창을 닫을 때 SaveVolumes로 저장한다.
 */
UCLASS()
class QUIT_API UQuitSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** 저장해 둔 볼륨을 읽고, 맵이 열릴 때마다 볼륨을 걸도록 연결한다. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 저장 안 한 볼륨이 있으면 저장하고 연결을 끊는다. (게임을 끌 때) */
	virtual void Deinitialize() override;

	/** 지금 볼륨 (0 ~ 1) */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	float GetVolume(EQuitSoundChannel Channel) const;

	/** 볼륨을 바꾸고 바로 소리에 건다. (0 ~ 1로 자름) 저장은 SaveVolumes가 한다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetVolume(EQuitSoundChannel Channel, float Volume);

	/** 세 볼륨을 기본값으로 되돌리고 바로 소리에 건다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ResetVolumes();

	/** 저장 안 한 볼륨이 있으면 GameUserSettings.ini에 저장한다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SaveVolumes();

	/** 볼륨 기본값. 전체 · 효과음 1, 배경음 0.7 (계속 깔리는 소리라 조금 작게) */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	static float GetDefaultVolume(EQuitSoundChannel Channel);

	/** 지금 볼륨을 지금 맵의 소리에 건다. 맵이 열릴 때는 저절로 불린다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ApplyVolumes();

private:
	/** 맵의 액터가 다 준비됐을 때: 내 GameInstance의 맵이면 볼륨을 다시 건다. */
	void HandleWorldInitializedActors(const UWorld::FActorsInitializedParams& Params);

	/** World의 소리에 볼륨을 건다. */
	void ApplyVolumesToWorld(UWorld* World);

	/** GameUserSettings.ini에서 볼륨을 읽는다. 저장된 게 없으면 기본값 */
	void LoadVolumes();

	/** 이름으로 볼륨 변수를 고른다. */
	float& VolumeRef(EQuitSoundChannel Channel);

	float MasterVolume = 1.f;
	float MusicVolume = 0.7f;
	float EffectsVolume = 1.f;

	/** 바꿨는데 아직 저장 안 한 볼륨이 있는지 */
	bool bVolumesDirty = false;

	/** 볼륨을 넣어 둔 Sound Mix (코드로 만든 것. 에셋이 아니고 이 컴퓨터에만 있다) */
	UPROPERTY(Transient)
	TObjectPtr<USoundMix> VolumeMix;

	/** 효과음 Sound Class = 프로젝트 기본 Sound Class */
	UPROPERTY(Transient)
	TObjectPtr<USoundClass> EffectsSoundClass;

	/** 배경음 Sound Class = SC_BGM. 에셋이 없으면 비어 있다. (그러면 배경음 슬라이더가 아무 소리에도 안 먹음) */
	UPROPERTY(Transient)
	TObjectPtr<USoundClass> MusicSoundClass;

	/** Sound Mix를 켜 둔 맵. 맵이 바뀌면 새 맵에서 다시 켠다. */
	TWeakObjectPtr<UWorld> MixWorld;

	/** 맵 준비 알림 연결. 끊을 때 쓴다. */
	FDelegateHandle WorldInitHandle;
};
