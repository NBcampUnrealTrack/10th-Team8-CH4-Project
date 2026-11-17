// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuitMissionSoundComponent.generated.h"

class AMissionActor;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;

/** 미션 하나에 쓰는 소리. 비워 둔 칸은 소리를 안 낸다. */
USTRUCT(BlueprintType)
struct FQuitMissionSounds
{
	GENERATED_BODY()

	/** 무슨 미션인지 적어 두는 칸. 에디터에서 알아보기 쉽게 하려는 것이고 게임에서는 안 쓴다. */
	UPROPERTY(EditAnywhere, Category = "Quit|Sound")
	FString Memo;

	/** 하는 동안 (Hold · Mash 미션). 미션 물건에서 나고, 끝내거나 그만두면 줄어들며 멈춘다. 반복은 소리 에셋의 Looping을 따른다. */
	UPROPERTY(EditAnywhere, Category = "Quit|Sound")
	TObjectPtr<USoundBase> DoingSound;

	/** 연타 한 번마다 (Mash 미션) */
	UPROPERTY(EditAnywhere, Category = "Quit|Sound")
	TObjectPtr<USoundBase> PressSound;

	/** 끝낸 순간 (미션 쿨타임이 켜질 때) */
	UPROPERTY(EditAnywhere, Category = "Quit|Sound")
	TObjectPtr<USoundBase> CompleteSound;

	/** 쿨타임이 끝나서 다시 할 수 있게 된 순간 (불이 다시 켜짐 · 전화가 다시 울림) */
	UPROPERTY(EditAnywhere, Category = "Quit|Sound")
	TObjectPtr<USoundBase> ReopenSound;

	/** 켜면 끝낸 소리가 물건 위치가 아니라 맵 어디서나 같은 크기로 난다. (사내 방송 · 비상벨) 그동안 배경음을 줄인다. */
	UPROPERTY(EditAnywhere, Category = "Quit|Sound")
	bool bCompleteEverywhere = false;
};

/**
 * 미션 소리. BP_QuitHUD에 붙어 있다. (HUD가 만든다)
 *
 * - 미션 액터의 복제 값을 보고, 바뀐 순간에 소리를 낸다. 미션 코드 · 서버는 안 고친다. (미션 쪽 값은 읽기만 함)
 *     isMissionStarted 켜짐 → DoingSound 시작,  꺼짐 → DoingSound 멈춤
 *     mashPressCount 늘어남 → PressSound
 *     isOnCooldown 켜짐 → CompleteSound (끝냄),  꺼짐 → ReopenSound (다시 열림)
 * - HUD는 내 컴퓨터에만 있어서 소리도 내 컴퓨터에서만 만든다. 다른 사람도 자기 HUD가 같은 값을 보고 같은 소리를 낸다.
 *   → 소리를 서버에서 보내 주지 않아도 모두에게 들린다.
 * - 소리는 미션 물건 위치에서 나고, 멀어지면 작아진다. (소리 에셋의 Attenuation. 없으면 DefaultAttenuation)
 * - 미션은 데이터 테이블 행 이름으로 찾는다. (DT_Missions의 M001 ~ M023 = 미션 액터의 missionDataRow)
 *   같은 행을 쓰는 물건이 여러 개면(층마다 있는 업무전화 · 엘리베이터) 물건마다 따로 난다.
 */
UCLASS(ClassGroup = (Quit), meta = (BlueprintSpawnableComponent))
class QUIT_API UQuitMissionSoundComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 자주(0.03초마다) 미션 값을 보게 틱을 켠다. */
	UQuitMissionSoundComponent();

	/** 맵의 미션 액터를 돌면서 지난번 값과 비교해 바뀐 미션의 소리를 낸다. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	/** 나가거나 맵이 바뀔 때 켜 둔 "하는 동안" 소리를 끈다. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 미션별 소리. 키 = 미션 데이터 행 이름 (DT_Missions의 M001 ~ M023) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|Sound|Mission")
	TMap<FName, FQuitMissionSounds> MissionSounds;

	/** 소리 에셋에 Attenuation(멀어지면 작아지는 설정)이 없을 때 대신 쓸 것. BP_QuitHUD에서 ATT_Mission을 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|Sound|Mission")
	TObjectPtr<USoundAttenuation> DefaultAttenuation;

	/** 맵 어디서나 나는 소리(bCompleteEverywhere)가 나는 동안 배경음 볼륨 (0 ~ 1) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|Sound|Mission", meta = (ClampMin = "0", ClampMax = "1"))
	float MusicDuckVolume = 0.25f;

	/** "하는 동안" 소리를 멈출 때 줄어드는 시간(초). 0이면 뚝 끊긴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|Sound|Mission", meta = (ClampMin = "0"))
	float DoingFadeOutSeconds = 0.15f;

private:
	/** 미션 하나의 지난번 값. 이번 값과 비교해서 바뀐 순간을 안다. */
	struct FMissionSoundState
	{
		bool bStarted = false;
		bool bOnCooldown = false;
		int32 MashCount = 0;

		/** 지금 나는 "하는 동안" 소리. 소리가 끝나면 엔진이 지워서 약한 포인터로 들고 있는다. */
		TWeakObjectPtr<UAudioComponent> DoingComponent;
	};

	/** 미션 하나: 바뀐 값에 맞는 소리를 내고, 이번 값을 기억한다. */
	void RefreshMission(AMissionActor* Mission, FMissionSoundState& State, const FQuitMissionSounds& Sounds);

	/** 미션 물건 위치에서 한 번 */
	void PlayAt(USoundBase* Sound, const AMissionActor* Mission) const;

	/** 맵 어디서나 같은 크기로 한 번 (2D). 그동안 배경음을 줄인다. */
	void PlayEverywhere(USoundBase* Sound) const;

	/** "하는 동안" 소리를 줄이며 멈춘다. */
	void StopDoing(FMissionSoundState& State) const;

	/** 소리 에셋에 Attenuation이 없을 때만 DefaultAttenuation. (nullptr을 넘기면 에셋 설정을 그대로 쓴다) */
	USoundAttenuation* GetAttenuationFor(const USoundBase* Sound) const;

	/** 미션 액터별 지난번 값 */
	TMap<TWeakObjectPtr<AMissionActor>, FMissionSoundState> States;
};
