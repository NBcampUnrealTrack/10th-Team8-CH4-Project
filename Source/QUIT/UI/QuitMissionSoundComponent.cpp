// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/QuitMissionSoundComponent.h"
#include "UI/QuitHUD.h"                       // 맵 전체 소리가 나는 동안 배경음을 줄이려고 (DuckMusic)
#include "Mission/MissionActor.h"             // 미션 진행 · 연타 · 쿨타임 값을 읽으려고 (미션 파트, 읽기만 함)
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"                      // TActorIterator (맵의 미션 액터를 다 돌려고)

namespace
{
	// 맵 어디서나 나는 소리 동안 배경음을 줄이는 최대 시간(초). 반복 소리를 넣어도 배경음이 계속 작아져 있지 않게
	constexpr float MaxDuckSeconds = 30.f;
}

UQuitMissionSoundComponent::UQuitMissionSoundComponent()
{
	// HUD 값 읽기(0.1초)보다 자주 본다. 연타 소리가 손보다 늦게 나면 어색해서
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.03f;
}

void UQuitMissionSoundComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!World || MissionSounds.IsEmpty())
	{
		return;
	}

	for (TActorIterator<AMissionActor> It(World); It; ++It)
	{
		AMissionActor* Mission = *It;
		if (!IsValid(Mission))
		{
			continue;
		}

		// 소리를 넣어 둔 미션만 본다.
		const FQuitMissionSounds* Sounds = MissionSounds.Find(Mission->missionDataRow.RowName);
		if (!Sounds)
		{
			continue;
		}

		// 처음 보는 미션은 지금 값만 적어 두고 소리는 안 낸다.
		// (접속했을 때 이미 쿨타임인 미션이 "방금 끝난 것"처럼 소리 나지 않게)
		const TWeakObjectPtr<AMissionActor> Key(Mission);
		FMissionSoundState* State = States.Find(Key);
		if (!State)
		{
			FMissionSoundState& NewState = States.Add(Key);
			NewState.bStarted = Mission->isMissionStarted;
			NewState.bOnCooldown = Mission->isOnCooldown;
			NewState.MashCount = Mission->mashPressCount;
			continue;
		}

		RefreshMission(Mission, *State, *Sounds);
	}
}

void UQuitMissionSoundComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (TPair<TWeakObjectPtr<AMissionActor>, FMissionSoundState>& Pair : States)
	{
		if (UAudioComponent* Doing = Pair.Value.DoingComponent.Get())
		{
			Doing->Stop();
		}
	}
	States.Empty();

	Super::EndPlay(EndPlayReason);
}

void UQuitMissionSoundComponent::RefreshMission(AMissionActor* Mission, FMissionSoundState& State, const FQuitMissionSounds& Sounds)
{
	// 1. 시작 · 그만둠: "하는 동안" 소리를 켜고 끈다. (Press 미션은 시작과 끝이 서버에서 한 번에 지나가서 여기 안 걸린다)
	if (Mission->isMissionStarted && !State.bStarted)
	{
		StopDoing(State);
		if (Sounds.DoingSound)
		{
			// 물건에 붙여서 튼다. 물건이 없어지면 같이 멈추고(bStopWhenAttachedToDestroyed), 소리가 끝나면 컴포넌트는 저절로 지워진다.
			State.DoingComponent = UGameplayStatics::SpawnSoundAttached(
				Sounds.DoingSound, Mission->GetRootComponent(), NAME_None, FVector::ZeroVector,
				EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, GetAttenuationFor(Sounds.DoingSound));
		}
	}
	else if (!Mission->isMissionStarted && State.bStarted)
	{
		StopDoing(State);
	}

	// 2. 연타: 횟수가 늘어난 순간마다 한 번. (빨리 누르면 두 번이 한 번에 복제될 수 있어서 늘어난 만큼이 아니라 한 번)
	// 줄어드는 건(손을 떼면 진행도가 깎임) 소리를 안 낸다.
	if (Mission->isMissionStarted && Mission->mashPressCount > State.MashCount)
	{
		PlayAt(Sounds.PressSound, Mission);
	}

	// 3. 끝냄 · 다시 열림: 쿨타임이 켜지는 순간 = 미션을 끝낸 순간
	if (Mission->isOnCooldown && !State.bOnCooldown)
	{
		// 진행이 끝난 것과 쿨타임이 같은 번에 복제될 수 있어서 한 번 더 확실히 끈다.
		StopDoing(State);

		if (Sounds.bCompleteEverywhere)
		{
			PlayEverywhere(Sounds.CompleteSound);
		}
		else
		{
			PlayAt(Sounds.CompleteSound, Mission);
		}
	}
	else if (!Mission->isOnCooldown && State.bOnCooldown)
	{
		PlayAt(Sounds.ReopenSound, Mission);
	}

	State.bStarted = Mission->isMissionStarted;
	State.bOnCooldown = Mission->isOnCooldown;
	State.MashCount = Mission->mashPressCount;
}

void UQuitMissionSoundComponent::PlayAt(USoundBase* Sound, const AMissionActor* Mission) const
{
	if (!Sound || !Mission)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(this, Sound, Mission->GetActorLocation(), FRotator::ZeroRotator,
		1.f, 1.f, 0.f, GetAttenuationFor(Sound));
}

void UQuitMissionSoundComponent::PlayEverywhere(USoundBase* Sound) const
{
	if (!Sound)
	{
		return;
	}

	// 2D 소리: 어디에 있든 같은 크기 (건물 전체 방송 · 비상벨)
	UGameplayStatics::PlaySound2D(this, Sound);

	// 그동안 배경음을 줄였다가 소리 길이만큼 지나면 되돌린다. (반복 소리는 길이가 무한이라 최대 MaxDuckSeconds)
	if (AQuitHUD* HUD = Cast<AQuitHUD>(GetOwner()))
	{
		HUD->DuckMusic(FMath::Min(Sound->GetDuration(), MaxDuckSeconds), MusicDuckVolume);
	}
}

void UQuitMissionSoundComponent::StopDoing(FMissionSoundState& State) const
{
	if (UAudioComponent* Doing = State.DoingComponent.Get())
	{
		// 줄어들다가 멈춘다. 멈추면 컴포넌트는 저절로 지워진다. (SpawnSoundAttached의 기본값 bAutoDestroy = true)
		Doing->FadeOut(DoingFadeOutSeconds, 0.f);
	}
	State.DoingComponent.Reset();
}

USoundAttenuation* UQuitMissionSoundComponent::GetAttenuationFor(const USoundBase* Sound) const
{
	// 에셋에 Attenuation이 있으면 nullptr을 넘겨서 에셋 것을 쓰고, 없을 때만 기본값을 쓴다.
	// (Attenuation이 아예 없으면 거리와 상관없이 맵 어디서나 크게 들린다)
	return (Sound && !Sound->AttenuationSettings) ? DefaultAttenuation.Get() : nullptr;
}
