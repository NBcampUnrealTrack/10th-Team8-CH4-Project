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
#include "Engine/DataTable.h"
#include "GameFramework/PlayerController.h"
#include "UI/QuitHUD.h"
#include "UI/QuitHUDWidget.h"
#include "UI/QuitInteractPromptWidget.h"
#include "GameFramework/GameStateBase.h"
#include "FrameWork/QTGameMode.h"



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

//#if WITH_EDITOR
//	// 게임 실행 중 미션 상호작용 범위를 분홍색 구로 표시(임시 확인용)
//	DrawDebugSphere(
//		GetWorld(),
//		interactionSphere->GetComponentLocation(),
//		interactionSphere->GetScaledSphereRadius(),
//		8,
//		FColor(255, 105, 180),
//		true,
//		-1.0f,
//		0,
//		2.0f
//	);
//#endif


	// 미션 범위 진입 및 이탈 이벤트 연결
	interactionSphere->OnComponentBeginOverlap.AddDynamic(
		this,
		&AMissionActor::onInteractionBeginOverlap
	);

	interactionSphere->OnComponentEndOverlap.AddDynamic(
		this,
		&AMissionActor::onInteractionEndOverlap
	);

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

	// 아이템 필요 미션은 보유 여부만 검사
	if (bRequiresItem)
	{
		const AQTPlayerState* qtPlayerState =
			Cast<AQTPlayerState>(playerState);

		if (!qtPlayerState ||
			!qtPlayerState->has_mission_item(requiredItemId))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("필요한 미션 아이템이 없습니다!"));
			return;
		}
	}

	if (isMissionStarted == false && isOnCooldown == false)
	{
		if (missionType == EMissionType::Mash ||
			missionType == EMissionType::Hold)
		{
			APlayerController* playerController =
				playerState->GetPlayerController();

			if (!IsValid(playerController))
			{
				return;
			}

			/** 진행도 표시 대상 플레이어 설정 */
			SetOwner(playerController);
		}

		/** 미션 수행자 저장 */
		currentMissionPlayer = playerState;

		/** Mash 미션이면 입력 횟수 초기화 */
		if (missionType == EMissionType::Mash)
		{
			mashPressCount = 0;
		}

		isMissionStarted = true;

		UE_LOG(LogTemp, Log, TEXT("미션 시작!"));

		// Press와 Special은 조건 충족 시 즉시 완료
		if (missionType == EMissionType::Press ||
			missionType == EMissionType::Special)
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
				// 클라이언트에서도 진행 시간을 계산할 수 있도록 서버 시작 시각 저장
				const AGameStateBase* gameState = GetWorld()->GetGameState();

				if (IsValid(gameState))
				{
					holdStartServerTime = gameState->GetServerWorldTimeSeconds();
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Hold 시작 시각을 가져올 수 없습니다!"));
					cancelMission(playerState);
					return;
				}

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


		else if (missionType == EMissionType::Messenger)
		{
			// 메신저 데이터테이블 확인
			if (!IsValid(messengerDataTable))
			{
				UE_LOG(LogTemp, Warning, TEXT("메신저 데이터테이블이 없습니다!"));
				cancelMission(playerState);
				return;
			}

			// 미션 수행자의 PlayerController 확인
			APlayerController* playerController = playerState->GetPlayerController();

			if (!IsValid(playerController))
			{
				UE_LOG(LogTemp, Warning, TEXT("메신저 수행자의 PlayerController를 찾지 못했습니다!"));
				cancelMission(playerState);
				return;
			}

			// 현재 미션 ID로 메신저 데이터 조회
			const FMessengerDataTable* messengerData =
				messengerDataTable->FindRow<FMessengerDataTable>(
					missionDataRow.RowName,
					TEXT("MessengerMission")
				);

			// 대화 데이터 확인
			if (!messengerData || messengerData->steps.IsEmpty())
			{
				UE_LOG(LogTemp, Warning, TEXT("메신저 대화 데이터가 없습니다!"));
				cancelMission(playerState);
				return;
			}

			// 미션 수행자에게 클라이언트 RPC를 보내기 위한 소유자 설정
			SetOwner(playerController);

			messengerStepIndex = 0;

			// 첫 번째 대화 데이터
			const FMessengerStepData& firstStep = messengerData->steps[0];

			// 답장 3개 준비
			TArray<FText> replies = {
				firstStep.reply0,
				firstStep.reply1,
				firstStep.reply2
			};

			UE_LOG(LogTemp, Log,
				TEXT("메신저 데이터 확인! 상대: %s / 대화 단계: %d"),
				*messengerData->partnerName.ToString(),
				messengerData->steps.Num()
			);

			// 수행자 화면에 첫 대화 표시
			clientOpenMessenger(
				messengerData->partnerName,
				firstStep.message,
				replies,
				messengerData->steps.Num(),
				rewardScore
			);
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

/** 미션 수행자 화면에 메신저 UI 표시 */
void AMissionActor::clientOpenMessenger_Implementation(
	const FText& partnerName,
	const FText& message,
	const TArray<FText>& replies,
	int32 totalSteps,
	int32 reward
)
{
	// 이 RPC를 받은 클라이언트의 플레이어 컨트롤러
	APlayerController* playerController =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	if (!IsValid(playerController))
	{
		return;
	}

	// 플레이어 HUD 가져오기
	AQuitHUD* quitHUD = playerController->GetHUD<AQuitHUD>();

	if (!IsValid(quitHUD))
	{
		UE_LOG(LogTemp, Warning, TEXT("QuitHUD를 찾지 못했습니다!"));
		return;
	}

	UQuitHUDWidget* hudWidget = quitHUD->GetHUDWidget();

	if (!IsValid(hudWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("HUD 위젯을 찾지 못했습니다!"));
		return;
	}

	// 답장 선택 이벤트 연결
	hudWidget->OnMessengerReplySelected.AddUniqueDynamic(
		this,
		&AMissionActor::onMessengerReplySelected
	);

	// Esc 취소 이벤트 연결
	hudWidget->OnMessengerCancelled.AddUniqueDynamic(
		this,
		&AMissionActor::onMessengerCancelled
	);

	// 메신저가 열리면 E키 상호작용 안내 숨기기
	hudWidget->HideInteractPrompt();

	// 메신저 창 열기
	hudWidget->OpenMessenger(partnerName);

	// 상대방 대사 표시
	hudWidget->AddMessengerMessage(message, false);

	// 답장 3개 표시
	hudWidget->SetMessengerReplies(replies);

	// 진행도 표시
	hudWidget->SetMessengerProgress(0, totalSteps, reward);
}


/** 현재 컴퓨터의 HUD 위젯 가져오기 */
UQuitHUDWidget* AMissionActor::getLocalHUDWidget() const
{
	APlayerController* playerController =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	if (!IsValid(playerController))
	{
		return nullptr;
	}

	AQuitHUD* quitHUD = playerController->GetHUD<AQuitHUD>();

	return IsValid(quitHUD) ? quitHUD->GetHUDWidget() : nullptr;
}

/** 클라이언트에서 답장 버튼을 클릭했을 때 */
void AMissionActor::onMessengerReplySelected(int32 replyIndex)
{
	if (missionType != EMissionType::Messenger)
	{
		return;
	}

	// 선택한 답장 번호를 서버로 전달
	serverSelectMessengerReply(replyIndex);
}

/** 클라이언트에서 Esc를 눌렀을 때 */
void AMissionActor::onMessengerCancelled()
{
	if (missionType != EMissionType::Messenger)
	{
		return;
	}

	// 서버에 미션 취소 요청
	serverCancelMessenger();
}

/** 서버에서 답장 선택 처리 */
void AMissionActor::serverSelectMessengerReply_Implementation(
	int32 replyIndex)
{
	if (!HasAuthority() ||
		missionType != EMissionType::Messenger ||
		!isMissionStarted)
	{
		return;
	}

	// 미션 수행자 확인
	APlayerController* playerController =
		Cast<APlayerController>(GetOwner());

	if (!IsValid(playerController) ||
		currentMissionPlayer.Get() != playerController->PlayerState)
	{
		return;
	}

	// 답장 번호 유효성 확인 (0, 1, 2)
	if (replyIndex < 0 || replyIndex > 2)
	{
		return;
	}

	// 메신저 데이터 확인
	if (!IsValid(messengerDataTable))
	{
		cancelMission(playerController->PlayerState);
		return;
	}

	const FMessengerDataTable* messengerData =
		messengerDataTable->FindRow<FMessengerDataTable>(
			missionDataRow.RowName,
			TEXT("MessengerMission")
		);

	if (!messengerData ||
		!messengerData->steps.IsValidIndex(messengerStepIndex))
	{
		cancelMission(playerController->PlayerState);
		return;
	}

	// 실제 존재하는 답장인지 검증
	const FMessengerStepData& currentStep =
		messengerData->steps[messengerStepIndex];

	const FText& selectedReply =
		replyIndex == 0 ? currentStep.reply0 :
		replyIndex == 1 ? currentStep.reply1 :
		currentStep.reply2;

	if (selectedReply.IsEmpty())
	{
		return;
	}

	// 답장 선택 완료: 다음 대화 단계로 이동
	messengerStepIndex++;

	UE_LOG(LogTemp, Log,
		TEXT("메신저 진행: %d / %d"),
		messengerStepIndex,
		messengerData->steps.Num()
	);

	// 모든 단계 완료
	if (messengerStepIndex >= messengerData->steps.Num())
	{
		completeMission();
		return;
	}

	// 다음 대화 데이터
	const FMessengerStepData& nextStep =
		messengerData->steps[messengerStepIndex];

	TArray<FText> replies = {
		nextStep.reply0,
		nextStep.reply1,
		nextStep.reply2
	};

	// 수행자 화면에 다음 대화 전송
	clientShowNextMessengerStep(
		nextStep.message,
		replies,
		messengerStepIndex,
		messengerData->steps.Num(),
		rewardScore
	);
}

/** 서버에서 Esc 취소 요청 처리 */
void AMissionActor::serverCancelMessenger_Implementation()
{
	if (!HasAuthority() ||
		missionType != EMissionType::Messenger ||
		!isMissionStarted)
	{
		return;
	}

	APlayerController* playerController =
		Cast<APlayerController>(GetOwner());

	if (!IsValid(playerController) ||
		currentMissionPlayer.Get() != playerController->PlayerState)
	{
		return;
	}

	cancelMission(playerController->PlayerState);
}

/** 클라이언트에 다음 대화 표시 */
void AMissionActor::clientShowNextMessengerStep_Implementation(
	const FText& message,
	const TArray<FText>& replies,
	int32 completedSteps,
	int32 totalSteps,
	int32 reward)
{
	UQuitHUDWidget* hudWidget = getLocalHUDWidget();

	if (!IsValid(hudWidget) || !hudWidget->IsMessengerOpen())
	{
		return;
	}

	// 고른 답장은 기존 UI에서 자동으로 표시함
	// 다음 상대방 대사만 추가
	hudWidget->AddMessengerMessage(message, false);

	// 다음 선택지 표시
	hudWidget->SetMessengerReplies(replies);

	// 진행도 갱신
	hudWidget->SetMessengerProgress(
		completedSteps,
		totalSteps,
		reward
	);
}

/** 클라이언트에서 메신저 닫기 */
void AMissionActor::clientCloseMessenger_Implementation()
{
	UQuitHUDWidget* hudWidget = getLocalHUDWidget();

	if (!IsValid(hudWidget))
	{
		return;
	}

	// 이벤트 연결 해제
	hudWidget->OnMessengerReplySelected.RemoveDynamic(
		this,
		&AMissionActor::onMessengerReplySelected
	);

	hudWidget->OnMessengerCancelled.RemoveDynamic(
		this,
		&AMissionActor::onMessengerCancelled
	);

	// 메신저 UI 종료
	hudWidget->CloseMessenger();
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

	// 아이템 필요 미션은 소모에 성공해야 완료 처리
	if (bRequiresItem)
	{
		AQTGameMode* gameMode =
			GetWorld()->GetAuthGameMode<AQTGameMode>();

		if (!IsValid(gameMode) ||
			!gameMode->report_mission_item_completed(playerState, requiredItemId))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("미션 아이템 소모 실패! 미션 완료 및 보상 지급 취소"));

			// 진행형 미션은 기존 취소 함수로 상태 정리
			if (missionType == EMissionType::Hold ||
				missionType == EMissionType::Mash ||
				missionType == EMissionType::Messenger)
			{
				cancelMission(playerState);
			}
			else
			{
				// Press, Special 미션 상태 초기화
				isMissionStarted = false;
				currentMissionPlayer.Reset();
			}

			return;
		}

		// 아이템 소모 성공 후 잠금 안내 복구
		const FText lockedHint = FText::FromString(
			requiredItemId.ToString() + TEXT(" 필요")
		);

		multicastShowLockedMissionPrompt(
			playerState,
			missionName,
			lockedHint
		);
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

		// 서버 로컬 화면에서도 Hold/Mash 취소 상태 반영
		if (missionType == EMissionType::Mash ||
			missionType == EMissionType::Hold)
		{
			onRepMissionStarted();
		}

		UE_LOG(LogTemp, Log, TEXT("미션 완료!"));

		// 결과창 통계: 미션 완료 횟수 1 증가
		playerState->auth_record_mission_completed();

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

		// 메신저 미션 완료 시 UI 종료
		if (missionType == EMissionType::Messenger)
		{
			clientCloseMessenger();
			messengerStepIndex = 0;
			SetOwner(nullptr);
		}

		if (missionType == EMissionType::Hold ||
			missionType == EMissionType::Mash)
		{
			SetOwner(nullptr);
		}

		// 미션 수행자 정보 초기화 시킴
		currentMissionPlayer.Reset();
		
		//쿨타임이 없으면 즉시 재사용 가능하게
		if (cooldownTime <= 0.0f)
		{
			isOnCooldown = false;
			return;
		}

		// 서버 기준 쿨타임 종료 시각 설정
		const AGameStateBase* gameState = GetWorld()->GetGameState();

		if (IsValid(gameState))
		{
			cooldownEndServerTime =
				gameState->GetServerWorldTimeSeconds() + cooldownTime;
		}

		//쿨타임 시작
		isOnCooldown = true;
		onRepCooldown();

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
	onRepCooldown();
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
	DOREPLIFETIME(AMissionActor, holdStartServerTime);
	DOREPLIFETIME(AMissionActor, mashRequiredCount);
	DOREPLIFETIME(AMissionActor, mashDecayDelay);
	DOREPLIFETIME(AMissionActor, mashDecayInterval);
	DOREPLIFETIME(AMissionActor, bRequiresItem);
	DOREPLIFETIME(AMissionActor, cooldownEndServerTime);

	DOREPLIFETIME(AMissionActor, requiredItemId);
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
		missionType != EMissionType::Mash&&
		missionType != EMissionType::Messenger)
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

	// Hold 취소 시 수행자에게 UI 초기화 요청
	if (missionType == EMissionType::Hold)
	{
		clientResetHoldProgress();
	}

	// 서버 로컬 화면에서도 Mash 취소 상태 반영
	if (missionType == EMissionType::Mash)
	{
		onRepMissionStarted();
	}

	// 메신저 취소 시 수행자 화면 정리
	if (missionType == EMissionType::Messenger)
	{
		APlayerController* playerController =
			Cast<APlayerController>(GetOwner());

		if (IsValid(playerController) &&
			playerController->PlayerState == playerState)
		{
			clientCloseMessenger();
			SetOwner(nullptr);
		}

		messengerStepIndex = 0;
	}

	/** Hold/Mash 미션 취소 시 소유권 해제 */
	if (missionType == EMissionType::Hold ||
		missionType == EMissionType::Mash)
	{
		SetOwner(nullptr);
	}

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

	// 리슨 서버의 로컬 화면에도 진행도를 갱신
	// 클라이언트는 RepNotify로 자동 갱신됨
	if (GetNetMode() == NM_ListenServer ||
		GetNetMode() == NM_Standalone)
	{
		onRepMashPressCount();
	}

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

	// 리슨 서버의 로컬 화면에도 감소한 진행도를 반영
	if (GetNetMode() == NM_ListenServer ||
		GetNetMode() == NM_Standalone)
	{
		onRepMashPressCount();
	}

	UE_LOG(LogTemp, Log,
		TEXT("Mash 진행 감소: %d / %d"),
		mashPressCount,
		mashRequiredCount);

	/** 연타 횟수가 0이 되면 미션 취소 */
	if (mashPressCount <= 0)
	{
		GetWorldTimerManager().ClearTimer(mashDecayTimerHandle);

		APlayerState* playerState = currentMissionPlayer.Get();

		if (IsValid(playerState))
		{
			cancelMission(playerState);
		}
	}
}


/** 플레이어가 미션 상호작용 범위에 들어왔을 때 */
void AMissionActor::onInteractionBeginOverlap(
	UPrimitiveComponent* overlappedComponent,
	AActor* otherActor,
	UPrimitiveComponent* otherComp,
	int32 otherBodyIndex,
	bool bFromSweep,
	const FHitResult& sweepResult)
{
	// 플레이어 캐릭터 확인
	AQUITCharacter* character = Cast<AQUITCharacter>(otherActor);

	if (!IsValid(character))
	{
		return;
	}

	// 이 컴퓨터에서 조작하는 캐릭터인지 확인
	if (character->IsLocallyControlled())
	{
		APlayerController* playerController =
			Cast<APlayerController>(character->GetController());

		if (IsValid(playerController))
		{
			AQuitHUD* quitHUD = playerController->GetHUD<AQuitHUD>();

			if (IsValid(quitHUD))
			{
				UQuitHUDWidget* hudWidget = quitHUD->GetHUDWidget();

				if (IsValid(hudWidget))
				{
					// 미션 종류에 맞는 안내 선택
					EQuitPromptKind promptKind = EQuitPromptKind::Press;

					if (missionType == EMissionType::Hold)
					{
						promptKind = EQuitPromptKind::Hold;
					}
					else if (missionType == EMissionType::Mash)
					{
						promptKind = EQuitPromptKind::Mash;
					}

					// E키 상호작용 안내 표시
					hudWidget->ShowInteractPrompt(
						promptKind,
						missionName,
						FText::GetEmpty()
					);

					if (character->IsLocallyControlled() && isOnCooldown)
					{
						onRepCooldown();
					}

					// Mash 미션은 실제 수행자에게만 진행 횟수 표시
					if (missionType == EMissionType::Mash)
					{
						const bool bIsMyMission =
							isMissionStarted &&
							GetOwner() == playerController;

						hudWidget->SetInteractMashProgress(
							bIsMyMission ? mashPressCount : 0,
							mashRequiredCount
						);
					}

					// Hold 미션은 초기 진행도 0으로 표시하고 갱신 시작
					if (missionType == EMissionType::Hold)
					{
						hudWidget->SetInteractHoldProgress(0.0f);

						// 0.05초마다 진행률 갱신
						GetWorldTimerManager().SetTimer(
							holdUIUpdateTimerHandle,
							this,
							&AMissionActor::updateHoldProgressUI,
							0.05f,
							true
						);
					}
				}
			}
		}
	}

	// 아래 상호작용 이벤트 연결은 서버에서만 수행
	if (!HasAuthority())
	{
		return;
	}
	// 쿨타임 중에도 아이템 보유 여부 확인
	if (bRequiresItem)
	{
		// 범위에 들어온 플레이어의 PlayerState
		const AQTPlayerState* qtPlayerState =
			Cast<AQTPlayerState>(character->GetPlayerState());

		if (IsValid(qtPlayerState) &&
			!qtPlayerState->has_mission_item(requiredItemId))
		{
			// 필요한 아이템 안내 문구
			const FText lockedHint = requiredItemId.IsNone()
				? FText::FromString(TEXT("미션용 아이템 필요"))
				: FText::FromString(
					FString::Printf(
						TEXT("%s 필요"),
						*requiredItemId.ToString()
					)
				);

			// 아이템이 없는 해당 플레이어에게만 안내
			multicastShowLockedMissionPrompt(
				character->GetPlayerState(),
				missionName,
				lockedHint
			);
		}
	}

	character->OnInteractPressed.AddUniqueDynamic(
		this,
		&AMissionActor::onInteractPressed
	);

	character->OnStunned.AddUniqueDynamic(
		this,
		&AMissionActor::onMissionPlayerStunned
	);

	character->OnInteractReleased.AddUniqueDynamic(
		this,
		&AMissionActor::onInteractReleased
	);

	UE_LOG(LogTemp, Log,
		TEXT("미션 상호작용 범위 진입!: %s"),
		*character->GetName());
}



/** 플레이어가 미션 범위에서 나갔을 때 */
void AMissionActor::onInteractionEndOverlap(
	UPrimitiveComponent* overlappedComponent,
	AActor* otherActor,
	UPrimitiveComponent* otherComp,
	int32 otherBodyIndex)
{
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

	// 내 캐릭터가 범위를 벗어났다면 UI 숨기기
	if (character->IsLocallyControlled())
	{
		// 미션 범위를 벗어났으므로 잠금 UI 상태 초기화
		bLockedPromptVisible = false;

		GetWorldTimerManager().ClearTimer(cooldownUIUpdateTimerHandle);
		GetWorldTimerManager().ClearTimer(holdUIUpdateTimerHandle);

		APlayerController* playerController =
			Cast<APlayerController>(character->GetController());

		if (IsValid(playerController))
		{
			AQuitHUD* quitHUD = playerController->GetHUD<AQuitHUD>();

			if (IsValid(quitHUD))
			{
				UQuitHUDWidget* hudWidget = quitHUD->GetHUDWidget();

				if (IsValid(hudWidget))
				{
					hudWidget->HideInteractPrompt();
				}
			}
		}
	}

	// 미션 취소 및 이벤트 해제는 서버에서만 수행
	if (!HasAuthority())
	{
		return;
	}

	// 기존 미션 취소
	cancelMission(character->GetPlayerState());

	// E키 입력 이벤트 해제
	character->OnInteractPressed.RemoveDynamic(
		this,
		&AMissionActor::onInteractPressed
	);

	character->OnInteractReleased.RemoveDynamic(
		this,
		&AMissionActor::onInteractReleased
	);

	// 스턴 이벤트 해제
	character->OnStunned.RemoveDynamic(
		this,
		&AMissionActor::onMissionPlayerStunned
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
		if ((missionType != EMissionType::Hold &&
			missionType != EMissionType::Messenger) ||
			!isMissionStarted)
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

	void AMissionActor::onRepCooldown()
	{
		UE_LOG(LogTemp, Warning,
			TEXT("쿨타임 상태: %s"),
			isOnCooldown ? TEXT("true") : TEXT("false"));

		// 기존 UI 갱신 타이머 정리
		GetWorldTimerManager().ClearTimer(cooldownUIUpdateTimerHandle);

		if (isOnCooldown)
		{
			// 0.2초마다 남은 시간 갱신
			GetWorldTimerManager().SetTimer(
				cooldownUIUpdateTimerHandle,
				this,
				&AMissionActor::updateCooldownPromptUI,
				0.2f,
				true
			);
		}

		// 쿨타임 시작 또는 종료 시 UI 즉시 갱신
		updateCooldownPromptUI();
	}


	/** 미션 시작 상태가 변경됐을 때 UI 갱신 */
	void AMissionActor::onRepMissionStarted()
	{
		UE_LOG(LogTemp, Warning,
			TEXT("미션 시작 상태: %s"),
			isMissionStarted ? TEXT("true") : TEXT("false"));

		// Hold 또는 Mash 미션이 종료됐을 때만 UI 초기화
		if ((missionType != EMissionType::Hold &&
			missionType != EMissionType::Mash) ||
			isMissionStarted)
		{
			return;
		}

		APlayerController* playerController =
			GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

		AQUITCharacter* character = IsValid(playerController)
			? Cast<AQUITCharacter>(playerController->GetPawn())
			: nullptr;

		// 내 캐릭터가 미션 범위 안에 있는지 확인
		if (!IsValid(character) ||
			!IsValid(interactionSphere) ||
			!interactionSphere->IsOverlappingActor(character))
		{
			return;
		}

		if (UQuitHUDWidget* hudWidget = getLocalHUDWidget())
		{
			// Hold 미션 취소 시 진행률 초기화
			if (missionType == EMissionType::Hold)
			{
				hudWidget->SetInteractHoldProgress(0.0f);
			}

			// Mash 미션 취소 시 진행도 초기화
			else if (missionType == EMissionType::Mash)
			{
				hudWidget->SetInteractMashProgress(
					0,
					mashRequiredCount
				);
			}
		}
	}

void AMissionActor::onRepMashPressCount()
{
	UE_LOG(LogTemp, Warning,
		TEXT("Mash 진행도: %d / %d"),
		mashPressCount,
		mashRequiredCount);

	// Mash 미션에서만 UI 갱신
	if (missionType != EMissionType::Mash)
	{
		return;
	}

	// 로컬 플레이어 확인
	APlayerController* playerController =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	// 실제 Mash 수행자만 진행도를 표시
	if (!IsValid(playerController) || GetOwner() != playerController)
	{
		return;
	}

	// 로컬 캐릭터 확인
	AQUITCharacter* character =
		Cast<AQUITCharacter>(playerController->GetPawn());

	if (!IsValid(character) ||
		!IsValid(interactionSphere) ||
		!interactionSphere->IsOverlappingActor(character))
	{
		return;
	}

	// 기존 HUD의 Mash 진행도 표시
	UQuitHUDWidget* hudWidget = getLocalHUDWidget();

	if (IsValid(hudWidget))
	{
		hudWidget->SetInteractMashProgress(
			mashPressCount,
			mashRequiredCount
		);
	}
}


/** Hold 미션의 경과 시간을 계산하여 UI 진행도 갱신 */
void AMissionActor::updateHoldProgressUI()
{
	// Hold 미션을 실제로 진행 중일 때만 진행도 갱신
	if (missionType != EMissionType::Hold || !isMissionStarted)
	{
		return;
	}

	APlayerController* playerController =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	// 로컬 플레이어가 없으면 종료
	if (!IsValid(playerController))
	{
		return;
	}

	// 현재 Hold 미션 수행자가 아니라면 진행률을 표시하지 않음
	if (GetOwner() != playerController)
	{
		if (UQuitHUDWidget* hudWidget = getLocalHUDWidget())
		{
			hudWidget->SetInteractHoldProgress(0.0f);
		}

		return;
	}

	// 실제 미션 수행자 캐릭터 가져오기
	AQUITCharacter* character =
		Cast<AQUITCharacter>(playerController->GetPawn());

	// 미션 범위를 벗어났으면 타이머 종료
	if (!IsValid(character) ||
		!IsValid(interactionSphere) ||
		!interactionSphere->IsOverlappingActor(character))
	{
		GetWorldTimerManager().ClearTimer(holdUIUpdateTimerHandle);
		return;
	}

	UQuitHUDWidget* hudWidget = getLocalHUDWidget();

	if (!IsValid(hudWidget))
	{
		return;
	}

	float progress = 0.0f;

	// Hold 미션 수행 중일 때만 진행률 계산
	if (isMissionStarted &&
		holdDuration > 0.0f &&
		holdStartServerTime > 0.0f)
	{
		const AGameStateBase* gameState =
			GetWorld()->GetGameState();

		if (IsValid(gameState))
		{
			// 서버 기준 경과 시간
			const float elapsedTime =
				gameState->GetServerWorldTimeSeconds()
				- holdStartServerTime;

			// 진행률을 0~1 범위로 제한
			progress = FMath::Clamp(
				elapsedTime / holdDuration,
				0.0f,
				1.0f
			);
		}
	}

	// 링 진행도 갱신
	hudWidget->SetInteractHoldProgress(progress);
}


/** 실제 아이템 미보유 플레이어에게만 Locked UI 표시 */
void AMissionActor::multicastShowLockedMissionPrompt_Implementation(
	APlayerState* targetPlayerState,
	const FText& displayMissionName,
	const FText& lockedHint)
{
	APlayerController* playerController =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	// 해당 컴퓨터의 로컬 플레이어만 처리
	if (!IsValid(playerController) ||
		!playerController->IsLocalController() ||
		!IsValid(targetPlayerState) ||
		playerController->PlayerState != targetPlayerState)
	{
		return;
	}

	AQUITCharacter* character =
		Cast<AQUITCharacter>(playerController->GetPawn());

	// 현재 미션 범위에 있는지 확인
	if (!IsValid(character) ||
		!IsValid(interactionSphere) ||
		!interactionSphere->IsOverlappingActor(character))
	{
		return;
	}

	UQuitHUDWidget* hudWidget = getLocalHUDWidget();

	if (!IsValid(hudWidget))
	{
		return;
	}

	// 잠금 UI가 표시 중임을 기록
	bLockedPromptVisible = true;

	// 해당 플레이어에게만 아이템 필요 안내 표시
	hudWidget->ShowInteractPrompt(
		EQuitPromptKind::Locked,
		displayMissionName,
		lockedHint
	);

	// 쿨타임 중이라면 아이템 필요 + 남은 시간 함께 표시
	if (isOnCooldown)
	{
		updateCooldownPromptUI();
	}
}

/** 로컬 플레이어의 쿨타임 안내 갱신 */
void AMissionActor::updateCooldownPromptUI()
{
	if (!IsValid(interactionSphere))
	{
		return;
	}

	APlayerController* playerController =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	AQUITCharacter* character = IsValid(playerController)
		? Cast<AQUITCharacter>(playerController->GetPawn())
		: nullptr;

	// 내 캐릭터가 범위 안에 있어야만 표시
	if (!IsValid(character) ||
		!character->IsLocallyControlled() ||
		!interactionSphere->IsOverlappingActor(character))
	{
		return;
	}

	UQuitHUDWidget* hudWidget = getLocalHUDWidget();

	if (!IsValid(hudWidget))
	{
		return;
	}

	if (isOnCooldown)
	{
		const AGameStateBase* gameState = GetWorld()->GetGameState();

		if (!IsValid(gameState) || cooldownEndServerTime <= 0.0f)
		{
			return;
		}

		const float remainingTime = FMath::Max(
			0.0f,
			cooldownEndServerTime - gameState->GetServerWorldTimeSeconds()
		);

		const int32 remainingSeconds = FMath::CeilToInt(remainingTime);

		FString hint = FString::Printf(
			TEXT("쿨타임 %d초"),
			remainingSeconds
		);

		// 아이템을 소모했다면 잠금 안내도 함께 유지
		if (bRequiresItem && bLockedPromptVisible)
		{
			hint = FString::Printf(
				TEXT("%s 필요 · 쿨타임 %d초"),
				*requiredItemId.ToString(),
				remainingSeconds
			);
		}

		hudWidget->ShowInteractPrompt(
			EQuitPromptKind::Locked,
			missionName,
			FText::FromString(hint)
		);

		return;
	}

	// 쿨타임 종료 후 아이템이 없다면 잠금 안내 유지
	if (bRequiresItem && bLockedPromptVisible)
	{
		hudWidget->ShowInteractPrompt(
			EQuitPromptKind::Locked,
			missionName,
			FText::FromString(requiredItemId.ToString() + TEXT(" 필요"))
		);

		return;
	}

	// 쿨타임 종료 후 일반 상호작용 안내 복구
	EQuitPromptKind promptKind = EQuitPromptKind::Press;

	if (missionType == EMissionType::Hold)
	{
		promptKind = EQuitPromptKind::Hold;
	}
	else if (missionType == EMissionType::Mash)
	{
		promptKind = EQuitPromptKind::Mash;
	}

	hudWidget->ShowInteractPrompt(
		promptKind,
		missionName,
		FText::GetEmpty()
	);
}

/** Hold 미션 취소 시 수행자의 HUD 진행도를 초기화 */
void AMissionActor::clientResetHoldProgress_Implementation()
{
	if (UQuitHUDWidget* hudWidget = getLocalHUDWidget())
	{
		hudWidget->SetInteractHoldProgress(0.0f);

		UE_LOG(LogTemp, Warning,
			TEXT("[Hold] 클라이언트 UI 진행도 초기화 실행"));
	}
}