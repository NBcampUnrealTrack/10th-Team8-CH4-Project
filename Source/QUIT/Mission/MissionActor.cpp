//MiccionActor.cpp

#include "MissionActor.h"
#include "Net/UnrealNetwork.h"


AMissionActor::AMissionActor()
{
	bReplicates = true;
}

void AMissionActor::startMission()//	미션 시작 함수
{
	if (!HasAuthority())//	서버에서만 실행
	{
		return;
	}

	if (isMissionStarted == false && isOnCooldown == false)
	{
		isMissionStarted = true;
		UE_LOG(LogTemp, Log, TEXT("미션 시작!"));
		return;
	}
	else if(isMissionStarted == false && isOnCooldown == true)
	{
		UE_LOG(LogTemp, Warning, TEXT("쿨타임 중!"));
		return;
	}
	else if (isMissionStarted == true)
	{
		UE_LOG(LogTemp, Warning, TEXT("미션 진행중!"));
		return;
	}
}

void AMissionActor::completeMission()//	미션 완료 함수
{
	if (!HasAuthority())//	서버에서만 실행
	{
		return;
	}

	if (isMissionStarted == false)
	{
		UE_LOG(LogTemp, Log, TEXT("미션 시작전!"));
		return;
	}
	else if (isMissionStarted == true)
	{
		isMissionStarted = false;
		isOnCooldown = true;
		UE_LOG(LogTemp, Log, TEXT("미션 완료!"));

		//미션 완료 시 쿨타임	시작
		GetWorldTimerManager().SetTimer(
			cooldownTimerHandle, 
			this,
			&AMissionActor::endCooldown,
			cooldownTime,
			false
		);
	}
}



void AMissionActor::endCooldown()//	쿨타임 종료 함수
{
	if (!HasAuthority())//	서버에서만 실행
	{
		return;
	}

	isOnCooldown = false;
	UE_LOG(LogTemp, Log, TEXT("쿨타임 종료!"));
}

void AMissionActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//복제할 변수 등록
	DOREPLIFETIME(AMissionActor, isMissionStarted);
	DOREPLIFETIME(AMissionActor, isOnCooldown);
}

