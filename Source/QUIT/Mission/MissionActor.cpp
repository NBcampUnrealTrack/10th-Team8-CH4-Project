//MiccionActor.cpp

#include "MissionActor.h"
#include "Net/UnrealNetwork.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerState.h"
#include "FrameWork/QTPlayerState.h"
#include "MissionDataTable.h"
#include "Components/SphereComponent.h"
#include "Character/QUITCharacter.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"



AMissionActor::AMissionActor()
{
	//루트 컴포넌트
	USceneComponent* missionRoot =
		CreateDefaultSubobject<USceneComponent>(TEXT("MissionRoot"));

	SetRootComponent(missionRoot);

	// 플레이어 상호작용 범위 생성
	interactionSphere =
		CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));

	//미션 액터의 루트에 부착
	interactionSphere->SetupAttachment(missionRoot);

	// 상호작용 범위:  100cm
	interactionSphere->InitSphereRadius(100.0f);

	// 겹침만 검사. 충돌은 없음
	interactionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	interactionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	interactionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	interactionSphere->SetGenerateOverlapEvents(true);

	bReplicates = true;
}

void AMissionActor::BeginPlay()
{
	Super::BeginPlay();

#if WITH_EDITOR
	// 게임 실행 중 미션 상호작용 범위를 분홍색 구로 표시(임시 확인용)
	DrawDebugSphere(
		GetWorld(),
		interactionSphere->GetComponentLocation(),
		interactionSphere->GetScaledSphereRadius(),
		8,
		FColor(255, 105, 180),
		true,
		-1.0f,
		0,
		2.0f
	);
#endif

	//서버에서 미션 데이터 설정
	if (!HasAuthority())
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
	requiredItemId = missionData->requiredItemId;
	UE_LOG(LogTemp, Log, TEXT("미션 아이템 필요 여부: %s"),
		bRequiresItem ? TEXT("true") : TEXT("false"));
	cooldownTime = missionData->cooldownTime;
	holdDuration = missionData->holdDuration;
	mashRequiredCount = missionData->mashRequiredCount;
	mashDecayDelay = missionData->mashDecayDelay;
	mashDecayInterval = missionData->mashDecayInterval;

	UE_LOG(LogTemp, Warning,
		TEXT("실제 미션 데이터: Table=%s | Row=%s | DataDelay=%.1f | ActorDelay=%.1f"),
		*missionDataRow.DataTable->GetPathName(),
		*missionDataRow.RowName.ToString(),
		missionData->mashDecayDelay,
		mashDecayDelay);

	UE_LOG(LogTemp, Log, TEXT("미션 데이터 적용: %s | 보상: %d점"),
		*missionName. ToString(),
		rewardScore);
	// 미션 범위 진입 및 이탈 이벤트 연결
	interactionSphere->OnComponentBeginOverlap.AddDynamic(
		this,
		&AMissionActor::onInteractionBeginOverlap
	);

	interactionSphere->OnComponentEndOverlap.AddDynamic(
		this,
		&AMissionActor::onInteractionEndOverlap
	);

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

	// 아이템이 필요한 미션은 플레이어의 보유 여부를 확인
	if (bRequiresItem)
	{
		const AQTPlayerState* qtPlayerState = Cast<AQTPlayerState>(playerState);

		if (!qtPlayerState || !qtPlayerState->has_mission_item(requiredItemId))
		{
			UE_LOG(LogTemp, Warning, TEXT("필요한 미션 아이템이 없습니다!"));
			return;
		}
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

	// Mash 미션 완료 시 진행도 초기화
	if (missionType == EMissionType::Mash)
	{
		mashPressCount = 0;
	}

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

	UE_LOG(LogTemp, Warning,
		TEXT("Mash 설정 확인: Delay=%.1f / Interval=%.1f"),
		mashDecayDelay,
		mashDecayInterval);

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
//미션 범위에 플레이어가 들어왔을때
void AMissionActor::onInteractionBeginOverlap(
	UPrimitiveComponent* overlappedComponent,
	AActor* otherActor, 
	UPrimitiveComponent* otherComp,
	int32 otherBodyIndex,
	bool bFromSweep,
	const FHitResult& sweepResult
) 
{
	if (!HasAuthority())
	{
		return;
	}

	//플레이어 캐릭터인지 확인
	AQUITCharacter* character = Cast<AQUITCharacter>(otherActor);

	if (!IsValid(character))
	{
		return;
	}

	// 해당 캐릭터의 E키 입력 신호 연결
	character->OnInteractPressed.AddUniqueDynamic(
		this, &AMissionActor::onInteractPressed
	);

	// 해당 캐릭터가 스턴에 걸리면 알림받기
	character->OnStunned.AddUniqueDynamic(
		this, &AMissionActor::onMissionPlayerStunned
	);

	character->OnInteractReleased.AddUniqueDynamic(
		this, &AMissionActor::onInteractReleased
	);

	//매션 범위에 들어온 플레이어 로그 확인
	UE_LOG(LogTemp, Log,
		TEXT("미션 상호작용 범위 진입!: %s"),
		*character->GetName());
	}

	// 미션 범위에서 플레이어가 나갔을 때
	void AMissionActor::onInteractionEndOverlap(
		UPrimitiveComponent * overlappedComponent,
		AActor * otherActor,
		UPrimitiveComponent * otherComp,
		int32 otherBodyIndex
	)
	{
		if (!HasAuthority())
		{
			return;
		}

		AQUITCharacter* character = Cast<AQUITCharacter>(otherActor);

		if (!IsValid(character))
		{
			return;
		}

		// 다른 컴포넌트가 아직 범위 안에 있다면 유지
		if (interactionSphere->IsOverlappingActor(character))
		{
			return;
		}

		// 범위를 벗어난 플레이어의 진행 중 미션 취소
		cancelMission(character->GetPlayerState());

		// 해당 캐릭터의 E키 입력 신호 연결 해제
		character->OnInteractPressed.RemoveDynamic(
			this, &AMissionActor::onInteractPressed
		);

		character->OnInteractReleased.RemoveDynamic(
			this, &AMissionActor::onInteractReleased
		);

		// 범위에서 나갔으므로 스턴 신호 연결 해제
		character->OnStunned.RemoveDynamic(
			this, &AMissionActor::onMissionPlayerStunned
		);
	}

	// E키를 눌렀을 때 바라보는 미션 하나만 실행
	void AMissionActor::onInteractPressed(AQUITCharacter * character)
	{
		// 서버에서만 실행, 캐릭터 유효성 확인
		if (!HasAuthority() || !IsValid(character))
		{
			return;
		}

		// 현재 미션의 상호작용 범위 안에 있는지 확인
		if (!interactionSphere->IsOverlappingActor(character))
		{
			return;
		}

		// 플레이어가 바라보는 방향 (수평 방향만 사용)
		const FVector lookDirection =
			character->GetControlRotation().Vector().GetSafeNormal2D();

		if (lookDirection.IsNearlyZero())
		{
			return;
		}

		// 바라보는 방향에 가장 가까운 미션을 저장할 변수
		AMissionActor* bestMission = nullptr;
		float bestDot = -1.0f;
		float bestDistanceSquared = 0.0f;

		// 최소 방향 일치 기준: 약 26도 이내
		const float minLookDot = 0.9f;

		// 맵에 있는 모든 미션 액터 확인
		for (TActorIterator<AMissionActor> it(GetWorld()); it; ++it)
		{
			AMissionActor* candidate = *it;

			if (!IsValid(candidate) ||
				!IsValid(candidate->interactionSphere))
			{
				continue;
			}

			// 범위 밖 미션은 제외
			if (!candidate->interactionSphere->IsOverlappingActor(character))
			{
				continue;
			}

			// 캐릭터에서 해당 미션으로 향하는 방향
			const FVector toMission =
				candidate->GetActorLocation() - character->GetActorLocation();

			const FVector missionDirection =
				toMission.GetSafeNormal2D();

			if (missionDirection.IsNearlyZero())
			{
				continue;
			}

			// 바라보는 방향과 미션 방향이 얼마나 일치하는지 계산
			const float dot =
				FVector::DotProduct(lookDirection, missionDirection);

			// 바라보는 방향에서 벗어나면 제외
			if (dot < minLookDot)
			{
				continue;
			}

			// 두 미션의 방향이 비슷할 때는 더 가까운 미션 선택
			const float distanceSquared = toMission.SizeSquared2D();

			if (!bestMission ||
				dot > bestDot + 0.001f ||
				(FMath::IsNearlyEqual(dot, bestDot, 0.001f) &&
					distanceSquared < bestDistanceSquared))
			{
				bestMission = candidate;
				bestDot = dot;
				bestDistanceSquared = distanceSquared;
			}
		}

		// 다른 미션이 선택됐거나 선택된 미션이 없으면 종료
		if (bestMission != this)
		{
			return;
		}

		APlayerState* playerState = character->GetPlayerState();

		if (!IsValid(playerState))
		{
			return;
		}

		UE_LOG(LogTemp, Log,
			TEXT("선택된 미션: %s"),
			*missionName.ToString());

		// Mash 미션: 첫 입력으로 시작한 뒤 연타 횟수 증가
		if (missionType == EMissionType::Mash)
		{
			if (!isMissionStarted)
			{
				startMission(playerState);

				if (!isMissionStarted)
				{
					return;
				}
			}

			addMashPress(playerState);
			return;
		}

		// Press 또는 Hold 미션 시작
		startMission(playerState);
	}

	// E키를 뗐을 때
	void AMissionActor::onInteractReleased(AQUITCharacter * character)
	{
		if (!HasAuthority() || !IsValid(character))
		{
			return;
		}

		// Hold 미션에서 키를 놓으면 취소
		if (missionType == EMissionType::Hold)
		{
			cancelMission(character->GetPlayerState());
		}
	}


	/** 미션 수행자가 스턴에 걸렸을 때 Hold 미션 취소 */
	void AMissionActor::onMissionPlayerStunned(AQUITCharacter* character)
	{
		// 서버에서만 실행하고 캐릭터 유효성 확인
		if (!HasAuthority() || !IsValid(character))
		{
			return;
		}

		// Hold 미션이 진행 중일 때만 처리
		if (missionType != EMissionType::Hold || !isMissionStarted)
		{
			return;
		}

		// 스턴에 걸린 캐릭터의 PlayerState 확인
		APlayerState* playerState = character->GetPlayerState();

		if (!IsValid(playerState))
		{
			return;
		}

		// 스턴에 걸린 사람이 현재 미션 수행자인지 확인
		if (currentMissionPlayer.Get() != playerState)
		{
			return;
		}

		UE_LOG(LogTemp, Warning,
			TEXT("미션 수행자가 스턴에 걸려 Hold 미션 취소!"));

		// 기존 미션 취소 함수 호출
		cancelMission(playerState);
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