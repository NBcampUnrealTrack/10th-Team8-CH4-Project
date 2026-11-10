//MiccionActor.cpp

#include "MissionActor.h"
#include "Net/UnrealNetwork.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerState.h"
#include "FrameWork/QTPlayerState.h"
#include "MissionDataTable.h"



AMissionActor::AMissionActor()
{
	//루트 컴포넌트
	USceneComponent* missionRoot =
		CreateDefaultSubobject<USceneComponent>(TEXT("MissionRoot"));

	SetRootComponent(missionRoot);

	bReplicates = true;
}

void AMissionActor::BeginPlay()
{
	Super::BeginPlay();

	//서버에서 미션 데이터 설정
	if(!HasAuthority())
	{
		return;
	}

	//데이터에이블 또는 RowName이 지정되지않으면 종료
	if (!missionDataRow.DataTable ||
		missionDataRow.RowName.IsNone())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("미션 데이터가 설정되지 않았습니다!"));
		return;
	}

	//지정한 행 미션 데이터 가져오기
	const FMissionDataTable*missionData =
		missionDataRow.GetRow<FMissionDataTable>(
			TEXT("MissionActor")
		);

	//데이터를 찾지 못하면 종료
	if(!missionData)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("미션 데이터 행을 찾지 못했습니다!"));
		return;
	}

	// DataTable 값 ->미션 변수에 적용
	missionName = missionData->missionName;
	missionType = missionData->missionType;
	rewardScore = missionData->rewardScore;
	bRequiresItem = missionData->bRequiresItem;
	UE_LOG(LogTemp, Log, TEXT("미션 아이템 필요 여부: %s"),
		bRequiresItem ? TEXT("true") : TEXT("false"));
	cooldownTime = missionData->cooldownTime;
	holdDuration = missionData->holdDuration;
	mashRequiredCount = missionData->mashRequiredCount;
	mashDecayDelay = missionData->mashDecayDelay;
	mashDecayInterval = missionData->mashDecayInterval;

	UE_LOG(LogTemp, Log, TEXT("미션 데이터 적용: %s | 보상: %d점"),
		*missionName. ToString(),
		rewardScore);
}

void AMissionActor::startMission(APlayerState* playerState)//	미션 시작 함수
{
	if (!IsValid(playerState))//	플레이어 상태가 유효하지 않으면 종료
	{
		UE_LOG(LogTemp, Warning, TEXT("유효하지 않은 플레이어!"));
		return;
	}

	if (!HasAuthority())//	서버에서만 실행
	{
		return;
	}

	// 아이템이 필요한 미션은 보유 검증전까진 시작 차단(임시차단)
	if (bRequiresItem)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("아이템 필요미션! 인벤토리 검사 기능 연결 전"))
			return;
	}

	if (isMissionStarted == false && isOnCooldown == false)
	{
		/** 미션 수행자 저장 */
		currentMissionPlayer = playerState;

		/** Mash 미션이면 입력 횟수 초기화 */
		if (missionType == EMissionType::Mash)
		{
			mashPressCount = 0;
		}

		isMissionStarted = true;

		UE_LOG(LogTemp, Log, TEXT("미션 시작!"));

		if (missionType == EMissionType::Press)//	Press 타입이면 바로 미션 완료
		{
			completeMission();
		}
		else if (missionType == EMissionType::Hold)
		{
			//필요 시간이 0초 이하면 즉시 완료
			if (holdDuration <= 0.0f)
			{
				completeMission();
			}
			else
			{
				//지정된 시간이 지나 완료 함수 실행
				GetWorldTimerManager().SetTimer(
					holdTimerHandle,
					this,
					&AMissionActor::completeMission,
					holdDuration,
					false
				);
				
				UE_LOG(LogTemp, Log,
					TEXT("Hold 미션 시작! %.1f초 필요"),
					holdDuration);
			}
		}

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
	
	//진행중인 미션인지를 확인
	if (isMissionStarted == false)
	{
		UE_LOG(LogTemp, Log, TEXT("진행중인 미션이 아닙니다!"));
		return;
	}
	//	미션 수행자의 PlayerState를 확인
	AQTPlayerState* playerState = 
				Cast<AQTPlayerState>(currentMissionPlayer.Get());

	if (!IsValid(playerState))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("미션 수행자의 PlayerState가 유효하지 않습니다!"));
		return;
	}

	//남아있는 hold 타이머 정리
	GetWorldTimerManager().ClearTimer(holdTimerHandle);

	//mash 감소 타이머 정리
	GetWorldTimerManager().ClearTimer(mashDecayTimerHandle);

	//	미션 완료 처리
		isMissionStarted = false;

		UE_LOG(LogTemp, Log, TEXT("미션 완료!"));

		/**미션 보상 받기 전 분노 게이지*/
		const int32 beforeGauge = playerState->get_anger_gauge();

		/**분노 게이지에 보상 점수 추가*/
		playerState->auth_add_anger_gauge(rewardScore);

		/**미션 보상 받은 후 분노 게이지*/
		const int32 afterGauge = playerState->get_anger_gauge();

		// 완료한 플레이어 분노 게이지 증가
		UE_LOG(LogTemp, Log,
			TEXT("분노 게이지: %d -> %d || 미션 보상: %d점"),
			beforeGauge,
			afterGauge,
			rewardScore);

		// 미션 수행자 정보 초기화 시킴
		currentMissionPlayer.Reset();
		
		//쿨타임이 없으면 즉시 재사용 가능하게
		if (cooldownTime <= 0.0f)
		{
			isOnCooldown = false;
			return;
		}

		//쿨타임 시작
		isOnCooldown = true;

		GetWorldTimerManager().SetTimer(
			cooldownTimerHandle, 
			this,
			&AMissionActor::endCooldown,
			cooldownTime,
			false
		);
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
	DOREPLIFETIME(AMissionActor, mashPressCount);

	// DataTable에서 불러오는 미션 설정 
	DOREPLIFETIME(AMissionActor, missionName);
	DOREPLIFETIME(AMissionActor, missionType);
	DOREPLIFETIME(AMissionActor, rewardScore);
	DOREPLIFETIME(AMissionActor, cooldownTime);
	DOREPLIFETIME(AMissionActor, holdDuration);
	DOREPLIFETIME(AMissionActor, mashRequiredCount);
	DOREPLIFETIME(AMissionActor, mashDecayDelay);
	DOREPLIFETIME(AMissionActor, mashDecayInterval);
	DOREPLIFETIME(AMissionActor, bRequiresItem);
}

void AMissionActor::cancelMission(APlayerState* playerState)
{
	/**서버에서만 실행*/
	if (!HasAuthority())
	{
		return;
	}
	/**hold 인지 mash 인지 확인*/
	if (missionType != EMissionType::Hold &&
		missionType != EMissionType::Mash)
	{
		return;
	}

	/** 진행 중인지 확인*/
	if (!isMissionStarted)
	{
		return;
	}

	/** 미션 수행자 확인 */
	if (!IsValid(playerState) ||
		currentMissionPlayer.Get() != playerState)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("미션 수행자가 아니므로 취소할 수 없습니다!"));
		return;
	}

	// 미션 취소 시 진행 중인 타이머 정리
	GetWorldTimerManager().ClearTimer(holdTimerHandle);
	GetWorldTimerManager().ClearTimer(mashDecayTimerHandle);

	//mash 진행도 초기화
	mashPressCount = 0;

	/** 미션 상태 초기화 */
	isMissionStarted = false;
	currentMissionPlayer.Reset();

	UE_LOG(LogTemp, Log, TEXT("미션 취소!"));

}

void AMissionActor::addMashPress(APlayerState* playerState)
{
	/**서버에서만 실행*/
	if (!HasAuthority())
	{
		return;
	}

	/**Mash 미션이 진행 중인지 확인*/
	if (missionType != EMissionType::Mash || !isMissionStarted)
	{
		return;
	}
	
	/** 미션을 시작한 플레이어인지 확인*/
	if (!IsValid(playerState) ||
		currentMissionPlayer.Get() != playerState)
	{
		return;
	}

	/** 입력 횟수 증가 */
	mashPressCount++;

	UE_LOG(LogTemp, Log,
		TEXT("Mash 진행: %d / %d"),
		mashPressCount,
		mashRequiredCount);

	/** 입력 횟수를 채우면 미션 완료 */
	if (mashPressCount >= FMath::Max(1, mashRequiredCount))
	{
		completeMission();
		return;
	}

	/**마지막 입력으로 부터 일정 시간 후 진행도 감소 시작*/
	GetWorldTimerManager().SetTimer(
		mashDecayTimerHandle,
		this,
		&AMissionActor::decreaseMashProgress,
		FMath::Max(0.01f, mashDecayInterval),//반복실행 간격
		true,
		FMath::Max(0.01f, mashDecayDelay)//첫 감소까지 대기 시간
	);

}

void AMissionActor::decreaseMashProgress()
{
	/**서버에서만 실행*/
	if (!HasAuthority())
	{
		return;
	}
	/**Mash 미션이 진행 중인지 확인*/
	if (missionType != EMissionType::Mash || !isMissionStarted)
	{
		GetWorldTimerManager().ClearTimer(mashDecayTimerHandle);
		return;
	}
	/** 진행도 1 감소, 최소 0 유지 */
	mashPressCount = FMath::Max(0, mashPressCount - 1);

	UE_LOG(LogTemp, Log,
		TEXT("Mash 진행 감소: %d / %d"),
		mashPressCount,
		mashRequiredCount);

	/** 진행도가 0이면 감소 중지*/
	if (mashPressCount <= 0)
	{
		GetWorldTimerManager().ClearTimer(mashDecayTimerHandle);
	}

}






void AMissionActor::onRepMissionStarted()//로그
{
	UE_LOG(LogTemp, Warning,
		TEXT("미션 시작 상태: %s"),
		isMissionStarted ? TEXT("true") : TEXT("false"));
}

void AMissionActor::onRepMashPressCount()
{
	UE_LOG(LogTemp, Warning,
		TEXT("Mash 진행도: %d / %d"),
		mashPressCount,
		mashRequiredCount);
}

void AMissionActor::onRepCooldown()//로그
{
	UE_LOG(LogTemp, Warning,
		TEXT("쿨타임 상태: %s"),
		isOnCooldown ? TEXT("true") : TEXT("false"));
}



