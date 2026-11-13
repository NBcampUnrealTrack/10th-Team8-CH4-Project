#include "UI/QuitHUD.h"
#include "UI/QuitHUDWidget.h"
#include "UI/QuitNameplateComponent.h"
#include "UI/QuitNameplateWidget.h"
#include "FrameWork/QTGameState.h"
#include "FrameWork/QTPlayerState.h"
#include "Character/QUITCharacter.h"          // 명찰 스턴 표시에 IsStunned를 쓰려고 (캐릭터 파트)
#include "Item/ItemDefinition.h"              // 인벤토리 칸에 아이템 아이콘 · 이름을 넣으려고 (아이템 파트)
#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// 이 파일 안에서만 쓰는 도우미
namespace
{
	// 층 번호를 글자로 바꾼다. (0 → "지하 1층", 2 → "2층")
	FString FloorText(int32 FloorIndex)
	{
		return FloorIndex == 0 ? FString(TEXT("지하 1층")) : FString::Printf(TEXT("%d층"), FloorIndex);
	}
}

AQuitHUD::AQuitHUD()
{
	// MainMap 층별 바닥 가운데 (층 루트 위치 + 바닥 메시 가운데, 배열 0번 = B1 ~ 3번 = 3층)
	// 층이 Y축으로 나란히 놓여 있어서 Y만 다르다. 맵에서 층을 옮기면 BP_QuitHUD에서 고친다.
	FloorCenters = {
		FVector(-8.0, -9078.0, 0.0),
		FVector(-8.0, -2888.0, 0.0),
		FVector(-8.0, 3164.0, 0.0),
		FVector(-8.0, 9504.0, 0.0)
	};

	// 1 ~ 4번 자리 색 (시안 로비 사원증)
	SeatColors = {
		FLinearColor(FColor(61, 123, 240)),     // 1번 파랑 #3D7BF0
		FLinearColor(FColor(232, 116, 42)),     // 2번 주황 #E8742A
		FLinearColor(FColor(154, 99, 240)),     // 3번 보라 #9A63F0
		FLinearColor(FColor(31, 168, 152))      // 4번 청록 #1FA898
	};
}

void AQuitHUD::BeginPlay()
{
	Super::BeginPlay();

	// 이 HUD를 가진 플레이어 컨트롤러
	APlayerController* PC = GetOwningPlayerController();

	// HUD는 원래 로컬 플레이어에게만 생기지만,
	// 리슨 서버에서 다른 플레이어 몫의 위젯이 생기지 않도록 한 번 더 막는다.
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	// BP_QuitHUD에 WBP_HUD를 안 넣었으면 로그로 알리고 끝낸다.
	if (!HUDWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: HUDWidgetClass is empty. Set it in BP_QuitHUD."));
		return;
	}

	// 위젯을 만들어 화면에 붙인다. 위젯의 주인은 내 플레이어 컨트롤러.
	HUDWidget = CreateWidget<UQuitHUDWidget>(PC, HUDWidgetClass);
	if (!HUDWidget)
	{
		return;
	}
	HUDWidget->AddToViewport();

	// 게임은 게임 조작 모드로 시작한다.
	SetGameInputMode();

	// 게임 값을 RefreshInterval마다 읽어서 HUD에 넣는다. 처음 한 번은 바로 읽는다.
	GetWorldTimerManager().SetTimer(RefreshTimer, this, &AQuitHUD::RefreshFromGame, RefreshInterval, true);
	RefreshFromGame();
}

void AQuitHUD::SetGameInputMode()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 게임에만 보내고, 커서는 숨긴다.
	PC->SetInputMode(FInputModeGameOnly());
	PC->SetShowMouseCursor(false);
}

void AQuitHUD::SetUIInputMode()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 게임과 UI 둘 다 받고, 커서는 보인다.
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 마우스를 게임 창 안에 가두지 않음
	InputMode.SetHideCursorDuringCapture(false);                        // 클릭하는 동안에도 커서를 숨기지 않음
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
}

void AQuitHUD::SetUIOnlyInputMode(UWidget* FocusWidget)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 UI에만 보낸다. 게임은 키보드 · 마우스를 못 받아서 캐릭터 이동 · 시점이 멈춘다. 커서는 보인다.
	// 키보드는 FocusWidget이 받는다. (메신저 창의 Esc · 1 · 2 · 3)
	FInputModeUIOnly InputMode;
	if (FocusWidget)
	{
		InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 마우스를 게임 창 안에 가두지 않음
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
}

void AQuitHUD::RefreshFromGame()
{
	if (!HUDWidget)
	{
		return;
	}

	// 부장 경고는 GameState가 없어도 본다. (QT 게임 모드가 아닌 테스트 맵에서도 QuitBoss 태그 액터로 확인할 수 있게)
	RefreshBossWarning();

	UWorld* World = GetWorld();
	const AQTGameState* GameState = World ? World->GetGameState<AQTGameState>() : nullptr;

	// GameState가 아직 복제되지 않았거나(클라이언트 접속 직후), QT 게임 모드가 아닌 맵(테스트 키 맵)이면 넘어간다.
	if (!GameState)
	{
		return;
	}

	// 순서가 중요하다.
	// 1. 시간 먼저: 게임 로그 시각이 마지막으로 넣은 시간으로 찍힌다.
	// 2. 분노 게이지를 사직서보다 먼저: 둘이 같은 순간에 바뀌어도 배너가 맞는 문장으로 뜬다.
	RefreshMatch(GameState);
	RefreshMyFloor();

	// 머리 위 명찰은 "나"가 누군지 몰라도 된다. (내 명찰은 명찰 컴포넌트가 알아서 숨김) 그래서 내 PlayerState를 기다리기 전에 한다.
	RefreshNameplates(GameState);

	// 내 PlayerState는 클라이언트에서 조금 늦게 올 수 있다. 와야 "나"인지 알 수 있어서 그때까지 기다린다.
	const APlayerController* PC = GetOwningPlayerController();
	const AQTPlayerState* MyPlayerState = PC ? PC->GetPlayerState<AQTPlayerState>() : nullptr;
	if (!MyPlayerState)
	{
		return;
	}

	RefreshPlayers(GameState, MyPlayerState);
	RefreshLetter(GameState, MyPlayerState);
	RefreshInventory(MyPlayerState);

	// 처음 한 번 다 읽은 뒤부터 로그를 남긴다.
	bSnapshotReady = true;
}

void AQuitHUD::RefreshMatch(const AQTGameState* GameState)
{
	const EQTMatchPhase Phase = GameState->get_match_phase();

	// 시계: 시작 전에는 정해 둔 시간(12:00), 시작한 뒤에는 서버 시계 기준 남은 시간
	const double RemainingSeconds = (Phase == EQTMatchPhase::WaitingToStart) ? WaitingTimeSeconds : GameState->get_remaining_time();
	HUDWidget->SetRemainingTime(static_cast<float>(RemainingSeconds));

	// 매치가 막 시작됐으면
	if (Phase == EQTMatchPhase::Playing && LastPhase == EQTMatchPhase::WaitingToStart)
	{
		AddGameLog(EQuitLogType::System, FText::GetEmpty(), FText::FromString(TEXT("근무 시작! 분노 게이지 100 + 사직서를 들고 정문으로")));
	}

	// 끝났으면 한 번만. 결과는 상태보다 늦게 복제될 수 있어서, 끝난 이유가 올 때까지 기다린다.
	if (Phase == EQTMatchPhase::Ended && !bEndLogged)
	{
		const FQTMatchResult Result = GameState->get_match_result();
		if (Result.end_reason == EQTMatchEndReason::TimeUp)
		{
			AddGameLog(EQuitLogType::System, FText::GetEmpty(), FText::FromString(TEXT("퇴근 시간 · 아무도 퇴사하지 못했어요")));
			bEndLogged = true;
		}
		else if (Result.end_reason == EQTMatchEndReason::Quit)
		{
			// 이긴 사람을 PlayerId로 찾는다.
			for (APlayerState* PlayerState : GameState->PlayerArray)
			{
				if (PlayerState && PlayerState->GetPlayerId() == Result.winner_player_id)
				{
					AddGameLog(EQuitLogType::Letter, GetDisplayName(GameState, PlayerState), FText::FromString(TEXT("퇴사 성공!")));
				}
			}
			bEndLogged = true;
		}
	}

	LastPhase = Phase;
}

void AQuitHUD::RefreshMyFloor()
{
	// 층 위치를 안 넣었으면(FloorCenters가 비어 있음) 층은 테스트 키에 맡긴다.
	const APawn* MyPawn = GetOwningPawn();
	if (FloorCenters.Num() == 0 || !MyPawn)
	{
		return;
	}

	// 층이 바뀌었을 때만 넣는다. (엘리베이터 창 "현재 층" · 내가 든 사직서 층도 같이 바뀐다)
	const int32 Floor = GetFloorAt(MyPawn->GetActorLocation());
	if (Floor != LastMyFloor)
	{
		LastMyFloor = Floor;
		HUDWidget->SetCurrentFloor(Floor);
	}
}

void AQuitHUD::RefreshPlayers(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState)
{
	const AQTPlayerState* Holder = GameState->get_letter_holder();
	TArray<FQuitRankingEntry> Ranking;

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		const AQTPlayerState* QTPlayerState = Cast<AQTPlayerState>(PlayerState);
		if (!QTPlayerState)
		{
			continue;
		}

		const TWeakObjectPtr<APlayerState> Key(PlayerState);
		const int32 Anger = QTPlayerState->get_anger_gauge();
		const FText Name = GetDisplayName(GameState, PlayerState);

		if (int32* LastAnger = LastAngers.Find(Key))
		{
			// 게이지가 올랐으면 "미션 완료 +10"
			if (bLogAngerGain && Anger > *LastAnger)
			{
				AddGameLog(EQuitLogType::Mission, Name, FText::FromString(FString::Printf(TEXT("미션 완료 +%d"), Anger - *LastAnger)));
			}
			*LastAnger = Anger;
		}
		else
		{
			// 처음 보는 플레이어는 지금 값만 기억한다. (들어오기 전 일은 로그로 남기지 않음)
			LastAngers.Add(Key, Anger);
		}

		// 처음으로 100이 됐으면 "분노 게이지 100 · 퇴사 가능"
		if (QTPlayerState->is_quit_ready() && !QuitReadyPlayers.Contains(Key))
		{
			QuitReadyPlayers.Add(Key);
			AddGameLog(EQuitLogType::System, Name, FText::FromString(TEXT("분노 게이지 100 · 퇴사 가능")));
		}

		// 순위 한 줄. 정렬은 순위 칸이 게이지 순으로 한다.
		FQuitRankingEntry Entry;
		Entry.PlayerName = Name;
		Entry.Anger = Anger;
		Entry.SeatColor = GetSeatColor(GetSeatNumber(GameState, PlayerState));
		Entry.bIsMe = (QTPlayerState == MyPlayerState);
		Entry.bHasLetter = (QTPlayerState == Holder);
		Ranking.Add(Entry);
	}

	// 순위: 바뀌었을 때만 다시 그린다.
	if (!IsSameRanking(Ranking, LastRanking))
	{
		LastRanking = Ranking;
		HUDWidget->SetRanking(Ranking);
	}

	// 내 분노 게이지 (사직서를 든 채로 100이 되면 HUD가 "퇴사 가능!" 배너를 띄운다)
	const int32 MyAnger = MyPlayerState->get_anger_gauge();
	if (MyAnger != LastMyAnger)
	{
		LastMyAnger = MyAnger;
		HUDWidget->SetAnger(MyAnger);
	}

	// 내 사원증: 이름이나 자리 번호가 바뀌었을 때만
	const int32 Seat = GetSeatNumber(GameState, MyPlayerState);
	const FText Name = GetDisplayName(GameState, MyPlayerState);
	if (Seat != LastIdCardSeat || !Name.EqualTo(LastIdCardName))
	{
		LastIdCardSeat = Seat;
		LastIdCardName = Name;
		HUDWidget->SetMyIdCard(Name, Seat, GetSeatColor(Seat));
	}
}

void AQuitHUD::RefreshLetter(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState)
{
	const bool bReleased = GameState->is_letter_released();
	const EQTLetterState State = GameState->get_letter_state();
	AQTPlayerState* Holder = GameState->get_letter_holder();

	// 상태(Held)와 들고 있는 사람은 따로 복제돼서 잠깐 어긋날 수 있다. 사람이 올 때까지 기다린다.
	if (State == EQTLetterState::Held && !Holder)
	{
		return;
	}

	APlayerState* OldHolder = LastLetterHolder.Get();
	const int32 HolderFloor = Holder ? GetPlayerFloor(Holder) : INDEX_NONE;

	const bool bChanged = (bReleased != bLastLetterReleased) || (State != LastLetterState) || (Holder != OldHolder);

	// 다른 사람이 들고 층을 옮겼으면 알림의 층만 바꾼다. (내가 들고 옮긴 건 HUD의 SetCurrentFloor가 처리)
	const bool bHolderMoved = Holder && Holder != MyPlayerState && HolderFloor != LastHolderFloor;

	// 들고 있는 사람의 층은 매번 기억해 둔다. 떨어뜨리면 이 층에 떨어진 것으로 보여 준다.
	if (Holder)
	{
		LastHolderFloor = HolderFloor;
	}

	if (!bChanged && !bHolderMoved)
	{
		return;
	}

	// 로그: 바뀐 순간에만 (처음 나타남 · 주움 · 빼앗음 · 놓침)
	if (bChanged)
	{
		if (bReleased && !bLastLetterReleased)
		{
			AddGameLog(EQuitLogType::System, FText::GetEmpty(),
				FText::FromString(FString::Printf(TEXT("사직서가 %s 사무실에 나타났어요"), *FloorText(LetterSpawnFloor))));
		}

		if (Holder && Holder != OldHolder)
		{
			const FText HolderName = GetDisplayName(GameState, Holder);
			if (OldHolder)
			{
				// 들고 있던 사람에게서 바로 넘어감 = 빼앗음 (예: "깃충돌러의 사직서를 빼앗음!")
				AddGameLog(EQuitLogType::Letter, HolderName,
					FText::Format(FText::FromString(TEXT("{0}의 사직서를 빼앗음!")), GetDisplayName(GameState, OldHolder)));
			}
			else
			{
				AddGameLog(EQuitLogType::Letter, HolderName, FText::FromString(TEXT("사직서 획득!")));
			}
		}
		else if (!Holder && OldHolder)
		{
			AddGameLog(EQuitLogType::BodySlam, GetDisplayName(GameState, OldHolder), FText::FromString(TEXT("사직서를 놓침")));
		}
	}

	// 화면
	if (!bReleased || State == EQTLetterState::Locked)
	{
		// 아직 안 나옴
		HUDWidget->SetHoldingLetter(false);
		HUDWidget->HideLetterAlert();
	}
	else if (Holder && Holder == MyPlayerState)
	{
		// 내가 들었음: 사직서 든 화면 ("내가 들고 있어요" 알림 · "사직서 획득!" 배너도 HUD가 같이 바꾼다)
		HUDWidget->SetHoldingLetter(true);
	}
	else
	{
		HUDWidget->SetHoldingLetter(false);

		if (Holder)
		{
			// 다른 사람이 들고 있음
			HUDWidget->ShowLetterHolder(GetDisplayName(GameState, Holder), HolderFloor);
		}
		else if (State == EQTLetterState::Dropped)
		{
			// 바닥에 떨어짐: 들고 있던 사람이 마지막으로 있던 층
			HUDWidget->ShowLetterOnFloor(LastHolderFloor);
		}
		else
		{
			// 처음 자리에 있음 (2층 사무실)
			HUDWidget->ShowLetterAppeared(LetterSpawnFloor);
		}
	}

	// 이번 값을 기억해 둔다.
	bLastLetterReleased = bReleased;
	LastLetterState = State;
	LastLetterHolder = Holder;
}

void AQuitHUD::RefreshBossWarning()
{
	// 메신저 창이 닫혀 있으면 볼 필요 없다. (창을 열면 띠는 꺼진 채로 시작하고, 열려 있는 동안만 여기서 켜고 끈다)
	if (!bAutoBossWarning || !HUDWidget->IsMessengerOpen())
	{
		return;
	}

	// 부장을 아직 못 찾았으면 태그로 찾는다. 못 찾으면 다음에 또 찾는다. (부장이 나중에 생겨도 되게)
	if (!BossActor.IsValid())
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsWithTag(this, BossTag, FoundActors);
		if (FoundActors.Num() > 0)
		{
			BossActor = FoundActors[0];
		}
	}

	// 내 캐릭터나 부장이 없으면 경고도 없다.
	const APawn* MyPawn = GetOwningPawn();
	const AActor* Boss = BossActor.Get();
	if (!MyPawn || !Boss)
	{
		HUDWidget->HideMessengerBossWarning();
		return;
	}

	// 부장까지 거리. cm → m
	const double Meters = FVector::Dist(MyPawn->GetActorLocation(), Boss->GetActorLocation()) / 100.0;

	// 가까우면 띠를 켜고 거리를 넣는다. 0.1초마다 넣어도 메신저 창이 숫자가 바뀔 때만 글자를 바꾼다.
	// (바뀐 것만 넣는 다른 값들과 달리 매번 넣는 이유: 창을 닫았다가 바로 다시 열어도 띠가 바로 맞춰지게)
	if (Meters <= BossWarningDistance)
	{
		HUDWidget->ShowMessengerBossWarning(static_cast<float>(Meters));
	}
	else
	{
		HUDWidget->HideMessengerBossWarning();
	}
}

void AQuitHUD::RefreshNameplates(const AQTGameState* GameState)
{
	// BP_QuitHUD에 명찰 위젯을 안 넣었으면 명찰은 쓰지 않는다.
	if (!NameplateWidgetClass)
	{
		return;
	}

	const AQTPlayerState* Holder = GameState->get_letter_holder();

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		// 캐릭터가 아직 안 생겼거나 복제되기 전이면 다음 갱신 때 한다.
		APawn* Pawn = PlayerState ? PlayerState->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}

		// 명찰 위젯은 명찰 컴포넌트가 시작할 때 만든다. 아직 없으면 다음 갱신 때 채운다.
		const UQuitNameplateComponent* NameplateComponent = FindOrAddNameplate(Pawn);
		UQuitNameplateWidget* Nameplate = NameplateComponent ? NameplateComponent->GetNameplate() : nullptr;
		if (!Nameplate)
		{
			continue;
		}

		// 0.1초마다 넣지만, 명찰 위젯이 같은 값이면 다시 칠하지 않는다.
		// 이름 · 자리 색은 사원증 · 순위와 같은 규칙(먼저 들어온 순서 = 자리 번호)이라 모든 컴퓨터에서 똑같이 보인다.
		Nameplate->SetPlayerInfo(GetDisplayName(GameState, PlayerState), GetSeatColor(GetSeatNumber(GameState, PlayerState)));

		// 사직서는 GameState의 들고 있는 사람 기준 (순위 · 사직서 알림과 같은 값)
		Nameplate->SetHasLetter(Holder && PlayerState == Holder);

		// 스턴은 캐릭터가 복제해 주는 값 (잔소리 · 몸통 박치기 · 혈당)
		const AQUITCharacter* Character = Cast<AQUITCharacter>(Pawn);
		Nameplate->SetStunned(Character && Character->IsStunned());
	}
}

UQuitNameplateComponent* AQuitHUD::FindOrAddNameplate(APawn* Pawn) const
{
	// 캐릭터 BP에 명찰 컴포넌트를 붙여 뒀거나, 지난번에 붙였으면 그걸 쓴다.
	if (UQuitNameplateComponent* Existing = Pawn->FindComponentByClass<UQuitNameplateComponent>())
	{
		return Existing;
	}

	// 붙일 위젯(BP_QuitHUD의 Nameplate Widget Class)이 없거나 붙일 자리가 없으면 안 붙인다.
	USceneComponent* Root = Pawn->GetRootComponent();
	if (!Root || !NameplateWidgetClass)
	{
		return nullptr;
	}

	// 없으면 붙인다. 이 컴퓨터 화면에만 쓰는 컴포넌트라 네트워크로 복제하지 않는다. (컴퓨터마다 자기 HUD가 따로 붙임)
	// 화면 공간 · 크기 · 기준점(아래 가운데)은 명찰 컴포넌트 생성자가 정해 둔다. 여기서는 위젯 · 높이만 넣는다.
	UQuitNameplateComponent* Nameplate = NewObject<UQuitNameplateComponent>(Pawn);
	Nameplate->SetWidgetClass(NameplateWidgetClass);
	Nameplate->SetupAttachment(Root);
	Nameplate->SetRelativeLocation(FVector(0.f, 0.f, NameplateHeight));

	// 게임 중에 만든 컴포넌트는 등록해야 동작한다. 등록하면 바로 시작(BeginPlay)하면서 명찰 위젯을 만든다.
	Nameplate->RegisterComponent();
	return Nameplate;
}

void AQuitHUD::RefreshInventory(const AQTPlayerState* MyPlayerState)
{
	// 아이템 칸은 서버가 바꾸고 클라이언트로 복제된다. (줍기 · Q 사용 · G 버리기)
	// 바뀌었다는 이벤트가 따로 없어서 다른 값들처럼 0.1초마다 읽고, 바뀐 칸만 다시 채운다.
	const UItemDefinition* GeneralItem = MyPlayerState->get_general_item();
	if (GeneralItem != LastGeneralItem.Get())
	{
		LastGeneralItem = GeneralItem;
		FillInventorySlot(0, GeneralItem, false);
	}

	const UItemDefinition* MissionItem = MyPlayerState->get_mission_item();
	if (MissionItem != LastMissionItem.Get())
	{
		LastMissionItem = MissionItem;
		FillInventorySlot(1, MissionItem, true);
	}
}

void AQuitHUD::FillInventorySlot(int32 SlotIndex, const UItemDefinition* Item, bool bIsMissionItem)
{
	// 아이템을 다 썼거나 버렸으면 칸을 비운다.
	if (!Item)
	{
		HUDWidget->ClearInventorySlot(SlotIndex);
		return;
	}

	// Icon은 Soft 참조라서 아직 메모리에 안 올라왔을 수 있다. 그러면 여기서 바로 불러온다.
	// 128px 그림 한 장이라 기다림이 거의 없고, 아이템이 바뀔 때만 불려서 매번 불러오지 않는다.
	UTexture2D* Icon = Item->Icon.LoadSynchronous();
	if (!Icon)
	{
		// DA에 아이콘을 안 넣었으면 대신 그림을 보여 준다. 칸에 None을 넣으면 빈 칸이 돼서 들고 있는지 모르게 된다.
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: %s has no Icon. Showing MissingItemIcon instead."), *Item->GetName());
		Icon = MissingItemIcon;
	}

	HUDWidget->SetInventorySlot(SlotIndex, Icon, Item->DisplayName, bIsMissionItem);
}

void AQuitHUD::AddGameLog(EQuitLogType Type, const FText& PlayerName, const FText& Message)
{
	if (bSnapshotReady && HUDWidget)
	{
		HUDWidget->AddLog(Type, PlayerName, Message);
	}
}

int32 AQuitHUD::GetFloorAt(const FVector& Location) const
{
	// 층 가운데 점 중 가장 가까운 점 (X · Y만 보고 높이는 무시)
	int32 BestFloor = INDEX_NONE;
	double BestDistance = TNumericLimits<double>::Max();

	for (int32 Floor = 0; Floor < FloorCenters.Num(); ++Floor)
	{
		const double Distance = FVector::DistSquared2D(Location, FloorCenters[Floor]);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			BestFloor = Floor;
		}
	}
	return BestFloor;
}

int32 AQuitHUD::GetPlayerFloor(const APlayerState* PlayerState) const
{
	const APawn* Pawn = PlayerState ? PlayerState->GetPawn() : nullptr;
	return Pawn ? GetFloorAt(Pawn->GetActorLocation()) : INDEX_NONE;
}

FLinearColor AQuitHUD::GetSeatColor(int32 SeatNumber) const
{
	return SeatColors.IsValidIndex(SeatNumber - 1) ? SeatColors[SeatNumber - 1] : FLinearColor::White;
}

int32 AQuitHUD::GetSeatNumber(const AQTGameState* GameState, const APlayerState* PlayerState)
{
	if (!GameState || !PlayerState)
	{
		return 0;
	}

	// 나보다 먼저 들어온 사람(PlayerId가 더 작은 사람) 수 + 1
	// PlayerArray 순서는 컴퓨터마다 다를 수 있지만, PlayerId는 서버가 정해서 복제하니까 어디서나 같다.
	int32 Seat = 1;
	for (const APlayerState* Other : GameState->PlayerArray)
	{
		if (Other && Other != PlayerState && Other->GetPlayerId() < PlayerState->GetPlayerId())
		{
			++Seat;
		}
	}
	return Seat;
}

FText AQuitHUD::GetDisplayName(const AQTGameState* GameState, const APlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return FText::GetEmpty();
	}

	const FString Name = PlayerState->GetPlayerName();
	if (!Name.IsEmpty())
	{
		return FText::FromString(Name);
	}

	// 이름이 아직 복제되지 않았으면 자리 번호로
	return FText::FromString(FString::Printf(TEXT("회사원 %d"), GetSeatNumber(GameState, PlayerState)));
}

bool AQuitHUD::IsSameRanking(const TArray<FQuitRankingEntry>& A, const TArray<FQuitRankingEntry>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}

	for (int32 Index = 0; Index < A.Num(); ++Index)
	{
		const FQuitRankingEntry& X = A[Index];
		const FQuitRankingEntry& Y = B[Index];
		if (!X.PlayerName.EqualTo(Y.PlayerName) || X.Anger != Y.Anger || !X.SeatColor.Equals(Y.SeatColor)
			|| X.bIsMe != Y.bIsMe || X.bHasLetter != Y.bHasLetter || X.bIsStunned != Y.bIsStunned)
		{
			return false;
		}
	}
	return true;
}
