// QuitHUDWidget.cpp
#include "UI/QuitHUDWidget.h"
#include "UI/QuitTimerWidget.h"
#include "UI/QuitFloorWidget.h"
#include "UI/QuitLetterAlertWidget.h"
#include "UI/QuitAngerGaugeWidget.h"
#include "UI/QuitRankingWidget.h"
#include "UI/QuitInventoryWidget.h"
#include "UI/QuitSkillSlotWidget.h"
#include "UI/QuitIdCardWidget.h"
#include "UI/QuitGameLogWidget.h"
#include "UI/QuitPostItWidget.h"
#include "UI/QuitInteractPromptWidget.h"
#include "UI/QuitBannerWidget.h"
#include "UI/QuitGateMarkerWidget.h"
#include "UI/QuitElevatorWidget.h"
#include "UI/QuitElevatorTransitionWidget.h"
#include "UI/QuitMessengerWidget.h"
#include "UI/QuitHUD.h"
#include "GameFramework/PlayerController.h"

// 아래 함수들은 대부분 같은 방식이다.
// 실제 표시는 각 칸 위젯이 하고, HUD는 받은 값을 넘겨주기만 한다.

void UQuitHUDWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너: Preview Skills Locked를 켜면 사직서가 나오기 전 화면(몸통 박치기 잠김)을 미리 본다. 끄면 스킬이 풀린 화면.
	// 게임: 기억해 둔 값을 그대로 쓴다. (처음엔 잠김. 사직서가 나오면 HUD 매니저가 풀어 준다)
	if (IsDesignTime())
	{
		bSkillsUnlocked = !bPreviewSkillsLocked;
	}

	// 디자이너: Preview Holding Letter로 사직서를 든 화면을 미리 본다.
	// 게임: 기억해 둔 상태(처음엔 사직서 없음)로 맞춘다. → 시작하면 구르기 칸이 숨고, 몸통 박치기 칸은 사직서가 나올 때까지 잠긴다.
	SetHoldingLetter(IsDesignTime() ? bPreviewHoldingLetter : bHoldingLetter);

	// 게임: 포스트잇 접힘을 Tab 상태에 맞춘다. (처음엔 안 펼침 → 접힌 채로 시작. 소리 · 움직임 없이)
	// 디자이너에서는 포스트잇의 Preview Folded를 그대로 둔다.
	if (!IsDesignTime() && PostItWidget)
	{
		PostItWidget->SetFolded(!bTabInfoShown, false);
	}
}

void UQuitHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 엘리베이터 창에서 층을 고르면 HandleElevatorFloorSelected가 불리게 연결한다.
	if (ElevatorWidget)
	{
		ElevatorWidget->OnFloorSelected.AddDynamic(this, &UQuitHUDWidget::HandleElevatorFloorSelected);
	}

	// 이동 연출에서 화면이 다 어두워지면 HandleElevatorScreenDark가 불리게 연결한다.
	// (C++ 전용 델리게이트라 AddDynamic 대신 BindUObject. UFUNCTION이 아니어도 된다)
	if (ElevatorTransition)
	{
		ElevatorTransition->OnScreenDark.BindUObject(this, &UQuitHUDWidget::HandleElevatorScreenDark);
	}

	// 메신저 창에서 Esc를 누르면 HandleMessengerCancelRequested가 불리게 연결한다.
	if (MessengerWidget)
	{
		MessengerWidget->OnCancelRequested.AddDynamic(this, &UQuitHUDWidget::HandleMessengerCancelRequested);

		// 메신저 창에서 답장을 고르면 HandleMessengerReplySelected가 불리게 연결한다.
		MessengerWidget->OnReplySelected.AddDynamic(this, &UQuitHUDWidget::HandleMessengerReplySelected);
	}

	// 결과 화면의 나가기 · 로비로 돌아가기 버튼이 눌리면 HandleResult…Clicked가 불리게 연결한다.
	if (ResultWidget)
	{
		ResultWidget->OnLeaveClicked.AddDynamic(this, &UQuitHUDWidget::HandleResultLeaveClicked);
		ResultWidget->OnLobbyClicked.AddDynamic(this, &UQuitHUDWidget::HandleResultLobbyClicked);
	}

	// 로비의 준비 · 나가기 버튼이 눌리면 HandleLobby…Clicked, 채팅 칸에서 Enter를 치면 HandleLobbyChatSubmitted가 불리게 연결한다.
	if (LobbyWidget)
	{
		LobbyWidget->OnReadyClicked.AddDynamic(this, &UQuitHUDWidget::HandleLobbyReadyClicked);
		LobbyWidget->OnLeaveClicked.AddDynamic(this, &UQuitHUDWidget::HandleLobbyLeaveClicked);
		LobbyWidget->OnChatSubmitted.AddDynamic(this, &UQuitHUDWidget::HandleLobbyChatSubmitted);
	}

	// Esc 메뉴의 계속하기 · Esc, 방 나가기 확인이 오면 HandleMenu…가 불리게 연결한다.
	if (MenuWidget)
	{
		MenuWidget->OnCloseRequested.AddDynamic(this, &UQuitHUDWidget::HandleMenuCloseRequested);
		MenuWidget->OnLeaveRequested.AddDynamic(this, &UQuitHUDWidget::HandleMenuLeaveRequested);
	}
}

void UQuitHUDWidget::SetRemainingTime(float RemainingSeconds)
{
	// 게임 로그 시각을 찍을 때 쓰려고 마지막 값을 기억해 둔다.
	LastRemainingSeconds = RemainingSeconds;

	if (TimerWidget)
	{
		TimerWidget->SetRemainingTime(RemainingSeconds);
	}

	// Esc 메뉴의 "남은 근무 시간"도 같이 (떠 있을 때만. 열 때는 OpenMenu가 마지막 값을 넣는다)
	if (MenuWidget && MenuWidget->IsOpen())
	{
		MenuWidget->SetRemainingTime(RemainingSeconds);
	}
}

void UQuitHUDWidget::SetCurrentFloor(int32 FloorIndex)
{
	// 엘리베이터로 이동하던 중에 층이 바뀌었으면 = 도착. 밝아지면서 도착 층 카드를 보여 준다.
	// (텔레포트가 어떤 방식이든 캐릭터가 옮겨지면 HUD 매니저가 층을 다시 계산해서 여기를 부른다)
	if (FloorIndex != CurrentFloor && ElevatorTransition && ElevatorTransition->IsMoving())
	{
		ElevatorTransition->NotifyArrived(FloorIndex);
	}

	// 엘리베이터 창 "현재 층"에 쓰려고 기억해 둔다.
	CurrentFloor = FloorIndex;

	// 사직서를 내가 들고 있으면 사직서도 나와 같이 이 층으로 온다.
	if (bLetterWithMe)
	{
		LetterFloor = FloorIndex;
	}
	RefreshElevatorFloors();

	if (FloorWidget)
	{
		FloorWidget->SetFloor(FloorIndex);
	}
}

void UQuitHUDWidget::ShowLetterAppeared(int32 FloorIndex)
{
	// 엘리베이터 창 "사직서" 꼬리표에 쓰려고 기억해 둔다. (아래 네 함수도 같음)
	bLetterWithMe = false;
	SetLetterFloor(FloorIndex);

	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowLetterAppeared(FloorIndex);
	}
}

void UQuitHUDWidget::ShowLetterOnFloor(int32 FloorIndex)
{
	bLetterWithMe = false;
	SetLetterFloor(FloorIndex);

	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowLetterOnFloor(FloorIndex);
	}
}

void UQuitHUDWidget::ShowLetterHolder(const FText& HolderName, int32 FloorIndex)
{
	bLetterWithMe = false;
	SetLetterFloor(FloorIndex);

	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowLetterHolder(HolderName, FloorIndex);
	}
}

void UQuitHUDWidget::ShowMyLetter()
{
	// 내가 들고 있으면 사직서는 내가 있는 층
	bLetterWithMe = true;
	SetLetterFloor(CurrentFloor);

	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowMyLetter();
	}
}

void UQuitHUDWidget::HideLetterAlert()
{
	// 사직서가 아직 안 나왔으면 꼬리표도 없다.
	bLetterWithMe = false;
	SetLetterFloor(INDEX_NONE);

	if (LetterAlertWidget)
	{
		LetterAlertWidget->HideWidget();
	}
}

void UQuitHUDWidget::SetAnger(int32 NewAnger)
{
	// 사직서를 든 채로 게이지가 막 100이 된 순간인지 (탈출 조건이 이제 막 갖춰짐)
	const bool bJustReady = bHoldingLetter && LastAnger < QuitAnger && NewAnger >= QuitAnger;

	// 사직서 배너 아래 줄 · 정문 위치 표시를 정할 때 쓰려고 마지막 값을 기억해 둔다.
	LastAnger = NewAnger;

	if (AngerWidget)
	{
		AngerWidget->SetAnger(NewAnger);
	}

	// 포스트잇 탈출 체크리스트: 100 이상이면 "분노 게이지 100 채우기"에 줄을 긋는다. (안 든 동안에도 기억해 둔다)
	if (PostItWidget)
	{
		PostItWidget->SetAngerFull(NewAnger >= QuitAnger);
	}

	// 정문 위치 표시: 들고 있고 100이 됐으면 이제 켠다.
	RefreshGateMarker();

	// 막 갖춰졌으면 "퇴사 가능! · 분노 게이지 100 · 정문으로 달려요!" 배너. 디자이너 미리보기에서는 띄우지 않는다.
	if (bJustReady && BannerWidget && !IsDesignTime())
	{
		BannerWidget->ShowBanner(QuitReadyBannerTitle, LetterBannerReadyText);
	}
}

void UQuitHUDWidget::SetRanking(const TArray<FQuitRankingEntry>& Entries)
{
	// 숨어 있어도 값은 넣어 둔다. (Tab으로 켜는 순간 최신 순위가 보이게)
	if (RankingWidget)
	{
		RankingWidget->SetRanking(Entries);
	}

	// 값이 하나도 없으면 빈 판을 띄우지 않는다. 켜져 있다가 비면 순위 칸만 닫는다. (포스트잇은 Tab 상태 그대로)
	// 펼친 상태에서 값이 처음 들어오면 그때 순위 칸을 띄운다.
	bHasRankingEntries = Entries.Num() > 0;
	if (RankingWidget)
	{
		if (!bHasRankingEntries)
		{
			RankingWidget->HideWidget();
		}
		else if (bTabInfoShown && !IsRankingShown())
		{
			RankingWidget->ShowWidget();
		}
	}
}

bool UQuitHUDWidget::ToggleRanking()
{
	// 순위 칸이 실제로 떠 있는지가 아니라 Tab으로 펼친 상태인지로 정한다. (순위 값이 없는 테스트 맵에서도 포스트잇이 접히고 펴지게)
	if (bTabInfoShown)
	{
		HideRanking();
		return false;
	}

	ShowRanking();
	return true;
}

void UQuitHUDWidget::ShowRanking()
{
	bTabInfoShown = true;

	// 순위 값이 하나도 없으면(테스트 맵에서 아직 안 넣었을 때) 빈 판을 띄우지 않는다.
	if (RankingWidget && bHasRankingEntries)
	{
		RankingWidget->ShowWidget();
	}

	// 포스트잇 "오늘의 할 일"도 같이 편다. (Tab = 순위 · 할 일 같이 보기)
	if (PostItWidget)
	{
		PostItWidget->SetFolded(false);
	}
}

void UQuitHUDWidget::HideRanking()
{
	bTabInfoShown = false;

	if (RankingWidget)
	{
		RankingWidget->HideWidget();
	}

	// 포스트잇도 같이 접는다. 제목 · 층 탭과 "Tab: 펼치기 · 순위"만 남는다.
	if (PostItWidget)
	{
		PostItWidget->SetFolded(true);
	}
}

bool UQuitHUDWidget::IsRankingShown() const
{
	if (!RankingWidget)
	{
		return false;
	}

	const ESlateVisibility Current = RankingWidget->GetVisibility();
	return Current != ESlateVisibility::Collapsed && Current != ESlateVisibility::Hidden;
}

void UQuitHUDWidget::SetInventorySlot(int32 SlotIndex, UTexture2D* Icon, const FText& ItemName, bool bIsMissionItem)
{
	if (InventoryWidget)
	{
		InventoryWidget->SetSlotItem(SlotIndex, Icon, ItemName, bIsMissionItem);
	}
}

void UQuitHUDWidget::ClearInventorySlot(int32 SlotIndex)
{
	if (InventoryWidget)
	{
		InventoryWidget->ClearSlot(SlotIndex);
	}
}

void UQuitHUDWidget::StartBodySlamCooldown(float Duration)
{
	if (BodySlamSlot)
	{
		BodySlamSlot->StartCooldown(Duration);
	}
}

void UQuitHUDWidget::StartRollCooldown(float Duration)
{
	if (RollSlot)
	{
		RollSlot->StartCooldown(Duration);
	}
}

void UQuitHUDWidget::SetMyIdCard(const FText& PlayerName, int32 SeatNumber, FLinearColor SeatColor)
{
	if (IdCardWidget)
	{
		IdCardWidget->SetPlayerInfo(PlayerName, SeatNumber, SeatColor);
	}
}

void UQuitHUDWidget::ShowMyStun(const FText& StunName, float Seconds)
{
	if (IdCardWidget)
	{
		IdCardWidget->ShowStun(StunName, Seconds);
	}

	// 메신저 창이 열린 채로 스턴에 걸리면(부장에게 걸림 · 몸통 박치기에 맞음) 창을 닫고 미션 취소로 알린다. Esc로 닫은 것과 같다.
	// 그래서 미션 쪽은 OnMessengerCancelled 하나만 받으면 되고, 스턴은 따로 몰라도 된다. (창이 닫혀 있으면 아무 일 없음)
	CancelMessenger();
}

void UQuitHUDWidget::ClearMyStun()
{
	if (IdCardWidget)
	{
		IdCardWidget->ClearStun();
	}
}

void UQuitHUDWidget::AddLog(EQuitLogType Type, const FText& PlayerName, const FText& Message)
{
	if (!GameLogWidget)
	{
		return;
	}

	FQuitLogEntry Entry;
	Entry.Type = Type;
	Entry.PlayerName = PlayerName;
	Entry.Message = Message;

	// 시각: 지금 남은 근무 시간을 타이머와 같은 "MM:SS"로 (소수점 올림)
	const int32 TotalSeconds = FMath::Max(0, FMath::CeilToInt(LastRemainingSeconds));
	Entry.TimeText = FText::FromString(FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60));

	GameLogWidget->AddLog(Entry);
}

void UQuitHUDWidget::ClearLog()
{
	if (GameLogWidget)
	{
		GameLogWidget->ClearLog();
	}
}

void UQuitHUDWidget::SetTodoList(int32 FloorIndex, const TArray<FQuitTodoEntry>& Entries)
{
	if (PostItWidget)
	{
		PostItWidget->SetTodoList(FloorIndex, Entries);
	}
}

void UQuitHUDWidget::ShowInteractPrompt(EQuitPromptKind Kind, const FText& MissionName, const FText& LockedHint)
{
	if (InteractWidget)
	{
		InteractWidget->ShowPrompt(Kind, MissionName, LockedHint);
	}
}

void UQuitHUDWidget::SetInteractHoldProgress(float Progress)
{
	if (InteractWidget)
	{
		InteractWidget->SetHoldProgress(Progress);
	}
}

void UQuitHUDWidget::SetInteractMashProgress(int32 Count, int32 MaxCount)
{
	if (InteractWidget)
	{
		InteractWidget->SetMashProgress(Count, MaxCount);
	}
}

void UQuitHUDWidget::HideInteractPrompt()
{
	if (InteractWidget)
	{
		InteractWidget->HidePrompt();
	}
}

void UQuitHUDWidget::SetHoldingLetter(bool bHolding)
{
	// 안 든 상태에서 든 상태로 바뀌는 순간인지 (같은 값으로 다시 부르면 false)
	const bool bJustPickedUp = bHolding && !bHoldingLetter;
	bHoldingLetter = bHolding;

	// 사직서를 든 동안: 몸통 박치기는 잠그고, 구르기 칸을 보여 준다.
	// 몸통 박치기는 사직서가 나오기 전에도 잠겨 있어야 해서, 잠김은 RefreshBodySlamLock 한 곳에서 정한다.
	RefreshBodySlamLock();
	if (RollSlot)
	{
		if (bHolding)
		{
			RollSlot->ShowWidget();
		}
		else
		{
			RollSlot->HideWidget();
		}
	}

	// 포스트잇: 든 동안은 미션 목록 대신 탈출 체크리스트("분노 게이지 100 채우기" · "사직서 들고 정문으로!")를 보여 준다.
	if (PostItWidget)
	{
		PostItWidget->SetHoldingLetter(bHolding);
	}

	// 사직서 알림: 내가 들었으면 "내가 들고 있어요".
	// 놓았을 때는 사직서가 어디로 갔는지(바닥 · 다른 사람) 여기서 알 수 없으니, 다른 함수에 맡긴다.
	if (bHolding)
	{
		ShowMyLetter();
	}
	else
	{
		// 놓았으면 사직서는 더 이상 나를 따라 층을 옮기지 않는다. (놓은 층에 남음)
		bLetterWithMe = false;
	}

	// 정문 위치 표시: 사직서를 들었고 분노 게이지도 100일 때만 켠다. (못 나가는데 정문으로 보내지 않게)
	RefreshGateMarker();

	// 사직서를 막 들었으면 "사직서 획득!" 배너. 디자이너 미리보기에서는 띄우지 않는다.
	if (bJustPickedUp && !IsDesignTime())
	{
		ShowLetterBanner();
	}
}

bool UQuitHUDWidget::IsHoldingLetter() const
{
	return bHoldingLetter;
}

void UQuitHUDWidget::SetSkillsUnlocked(bool bUnlocked)
{
	bSkillsUnlocked = bUnlocked;
	RefreshBodySlamLock();
}

void UQuitHUDWidget::RefreshBodySlamLock()
{
	if (!BodySlamSlot)
	{
		return;
	}

	// 든 동안을 먼저 본다. 사직서를 들었으면 이미 나온 것이고, 지금 못 쓰는 진짜 이유도 "들고 있어서"라서.
	if (bHoldingLetter)
	{
		// 칸의 Details에 적어 둔 이유: "사직서를 든 동안 사용 불가"
		BodySlamSlot->SetLocked(true);
	}
	else if (!bSkillsUnlocked)
	{
		// 사직서가 나오기 전: "사직서가 나오면 사용 가능" (언제 풀리는지 알려 준다)
		BodySlamSlot->SetLockedWithReason(SkillsLockedReason);
	}
	else
	{
		BodySlamSlot->SetLocked(false);
	}
}

void UQuitHUDWidget::ShowLetterBanner()
{
	if (BannerWidget)
	{
		// 분노 게이지가 이미 100이면 바로 정문으로, 아니면 게이지부터 채우라고 알려 준다.
		const FText& Subtitle = (LastAnger >= QuitAnger) ? LetterBannerReadyText : LetterBannerNotReadyText;
		BannerWidget->ShowBanner(LetterBannerTitle, Subtitle);
	}
}

void UQuitHUDWidget::OpenElevatorPanel()
{
	if (!ElevatorWidget)
	{
		return;
	}

	// 이동 중에는 열지 않는다. 도착한 자리가 그 층 엘리베이터 트리거 안이어도
	// 어두운 화면 위로 창 · 커서가 다시 튀어나오지 않게.
	if (ElevatorTransition && ElevatorTransition->IsMoving())
	{
		return;
	}

	// 도착 카드가 아직 떠 있으면 지운다. 창에 현재 층(금색)이 나오니까, 카드가 창 위를 가릴 이유가 없다.
	if (ElevatorTransition)
	{
		ElevatorTransition->HideArrival();
	}

	// 기억해 둔 지금 층 · 사직서 층을 넣고 연다.
	ElevatorWidget->SetFloors(CurrentFloor, LetterFloor);
	ElevatorWidget->OpenPanel();

	// 층을 마우스로 고를 수 있게 커서를 보인다.
	SetCursorMode(true);
}

void UQuitHUDWidget::CloseElevatorPanel()
{
	// 이미 닫혀 있으면 아무것도 안 한다. (다른 창이 커서를 쓰고 있을 수 있어서 커서도 건드리지 않음)
	if (!ElevatorWidget || !ElevatorWidget->IsOpen())
	{
		return;
	}

	ElevatorWidget->ClosePanel();
	SetCursorMode(false);
}

bool UQuitHUDWidget::IsElevatorPanelOpen() const
{
	return ElevatorWidget && ElevatorWidget->IsOpen();
}

void UQuitHUDWidget::SetElevatorLocked(const FText& HolderName, float Seconds)
{
	// 잠김 상태와 남은 초는 엘리베이터 창이 기억하고 센다. (창이 닫혀 있어도)
	if (ElevatorWidget)
	{
		ElevatorWidget->SetLocked(HolderName, Seconds);
	}
}

void UQuitHUDWidget::ClearElevatorLock()
{
	if (ElevatorWidget)
	{
		ElevatorWidget->ClearLock();
	}
}

bool UQuitHUDWidget::IsElevatorLocked() const
{
	return ElevatorWidget && ElevatorWidget->IsLocked();
}

void UQuitHUDWidget::OpenMessenger(const FText& PartnerName)
{
	if (!MessengerWidget)
	{
		return;
	}

	// Esc 메뉴가 떠 있었으면 닫는다. 메신저가 화면과 키보드를 가져간다.
	CloseMenu();

	// 지난번 대화를 지우고 연다.
	MessengerWidget->OpenPanel(PartnerName);

	// 열려 있는 동안 키보드 · 마우스는 메신저 창만 받는다. → 캐릭터가 멈추고, Esc는 메신저 창으로 간다.
	// 자기 자리에서 수다 떠는 미션이라 못 움직이게 했다. 부장이 다가오면 Esc로 미션을 포기하고 빠져나가야 한다.
	if (AQuitHUD* QuitHUD = GetQuitHUD())
	{
		QuitHUD->SetUIOnlyInputMode(MessengerWidget);
	}
}

void UQuitHUDWidget::CloseMessenger()
{
	// 이미 닫혀 있으면 아무것도 안 한다. (다른 창이 커서를 쓰고 있을 수 있어서 커서도 건드리지 않음)
	if (!MessengerWidget || !MessengerWidget->IsOpen())
	{
		return;
	}

	MessengerWidget->ClosePanel();
	SetCursorMode(false);
}

bool UQuitHUDWidget::IsMessengerOpen() const
{
	return MessengerWidget && MessengerWidget->IsOpen();
}

void UQuitHUDWidget::AddMessengerMessage(const FText& Message, bool bMine)
{
	if (MessengerWidget)
	{
		MessengerWidget->AddMessage(Message, bMine);
	}
}

void UQuitHUDWidget::SetMessengerReplies(const TArray<FText>& Replies)
{
	if (MessengerWidget)
	{
		MessengerWidget->SetReplies(Replies);
	}
}

void UQuitHUDWidget::SetMessengerProgress(int32 Done, int32 Total, int32 Reward)
{
	if (MessengerWidget)
	{
		MessengerWidget->SetProgress(Done, Total, Reward);
	}
}

void UQuitHUDWidget::ShowMessengerBossWarning(float Meters)
{
	if (MessengerWidget)
	{
		MessengerWidget->ShowBossWarning(Meters);
	}
}

void UQuitHUDWidget::HideMessengerBossWarning()
{
	if (MessengerWidget)
	{
		MessengerWidget->HideBossWarning();
	}
}

void UQuitHUDWidget::ShowResult(const FQuitResultInfo& Info)
{
	if (!ResultWidget)
	{
		return;
	}

	// 경기가 끝났으니 하던 일을 정리한다. 열려 있던 창 · 안내가 결과 화면 뒤에 남지 않게 닫는다.
	// 메신저는 Cancel이 아니라 Close로 닫는다. → 미션 취소(OnMessengerCancelled)를 알리지 않는다. 경기가 끝나서 취소할 미션이 없다.
	// Esc 메뉴도 닫는다. (메뉴를 보던 중에 경기가 끝나도 결과 화면이 바로 보이게)
	CloseMenu();
	CloseElevatorPanel();
	CloseMessenger();
	HideInteractPrompt();

	ResultWidget->ShowResult(Info);

	// 결과 화면이 떠 있는 동안 키보드 · 마우스는 결과 화면만 받는다. → 캐릭터가 멈추고, 커서로 버튼을 누른다.
	// 메신저와 같은 UI Only 모드. (엘리베이터 창처럼 게임 조작이 같이 되면 결과 화면 뒤에서 캐릭터가 움직인다)
	if (AQuitHUD* QuitHUD = GetQuitHUD())
	{
		QuitHUD->SetUIOnlyInputMode(ResultWidget);
	}
}

void UQuitHUDWidget::HideResult()
{
	// 이미 닫혀 있으면 아무것도 안 한다. (다른 창이 커서를 쓰고 있을 수 있어서 커서도 건드리지 않음)
	if (!ResultWidget || !ResultWidget->IsShown())
	{
		return;
	}

	ResultWidget->HideResult();
	SetCursorMode(false);
}

bool UQuitHUDWidget::IsResultShown() const
{
	return ResultWidget && ResultWidget->IsShown();
}

void UQuitHUDWidget::ShowLobby(const FQuitLobbyInfo& Info)
{
	if (!LobbyWidget)
	{
		return;
	}

	// 내용은 부를 때마다 바꾼다. (누가 들어오거나 준비하면 HUD 매니저가 다시 부른다)
	LobbyWidget->SetLobby(Info);

	// 처음 띄울 때만: 화면을 덮고 키보드 · 마우스를 로비만 받게 한다.
	// → 대기 시간에는 캐릭터가 못 움직이고, 커서로 준비 버튼을 누른다. (결과 화면 · 메신저와 같은 UI Only 모드)
	if (!LobbyWidget->IsShown())
	{
		CloseMenu();   // Esc 메뉴가 떠 있었으면 닫는다. (로비가 화면과 키보드를 가져간다)
		LobbyWidget->ShowLobby();
		if (AQuitHUD* QuitHUD = GetQuitHUD())
		{
			QuitHUD->SetUIOnlyInputMode(LobbyWidget);
		}
	}
}

void UQuitHUDWidget::HideLobby()
{
	// 이미 닫혀 있으면 아무것도 안 한다. (다른 창이 커서를 쓰고 있을 수 있어서 커서도 건드리지 않음)
	if (!LobbyWidget || !LobbyWidget->IsShown())
	{
		return;
	}

	LobbyWidget->HideLobby();
	SetCursorMode(false);   // 커서를 숨기고 게임 조작으로
}

bool UQuitHUDWidget::IsLobbyShown() const
{
	return LobbyWidget && LobbyWidget->IsShown();
}

void UQuitHUDWidget::AddLobbyNotice(const FText& Message)
{
	if (LobbyWidget)
	{
		LobbyWidget->AddNotice(Message);
	}
}

void UQuitHUDWidget::ClearLobbyNotices()
{
	if (LobbyWidget)
	{
		LobbyWidget->ClearNotices();
	}
}

void UQuitHUDWidget::AddLobbyChat(const FText& PlayerName, const FText& Message, FLinearColor NameColor, bool bIsMe)
{
	if (LobbyWidget)
	{
		LobbyWidget->AddChat(PlayerName, Message, NameColor, bIsMe);
	}
}

void UQuitHUDWidget::SetLobbyChatEnabled(bool bEnabled)
{
	if (LobbyWidget)
	{
		LobbyWidget->SetChatEnabled(bEnabled);
	}
}

void UQuitHUDWidget::SetLobbyChatShown(bool bShown)
{
	if (LobbyWidget)
	{
		LobbyWidget->SetChatShown(bShown);
	}
}

void UQuitHUDWidget::HandleElevatorFloorSelected(int32 FloorIndex)
{
	// 고르면 창은 닫고(커서도 숨김)
	CloseElevatorPanel();

	// 연출 위젯이 없으면 기다릴 것 없이 바로 알린다.
	if (!ElevatorTransition)
	{
		OnElevatorFloorSelected.Broadcast(FloorIndex);
		return;
	}

	// 고른 층은 기억해 두고 게임 화면을 어둡게 한다.
	// 다 어두워지면 HandleElevatorScreenDark에서 알린다. → 텔레포트하는 쪽이 받자마자 옮겨도 순간이동이 안 보인다.
	PendingElevatorFloor = FloorIndex;
	ElevatorTransition->StartMove();
}

void UQuitHUDWidget::HandleElevatorScreenDark()
{
	// 엘리베이터에서 고른 층이 없으면(다른 곳에서 StartMove만 부른 경우) 알릴 것도 없다.
	if (PendingElevatorFloor == INDEX_NONE)
	{
		return;
	}

	// 먼저 지운 뒤 알린다. (한 번 고른 층은 한 번만 알린다)
	const int32 FloorIndex = PendingElevatorFloor;
	PendingElevatorFloor = INDEX_NONE;

	// 텔레포트하는 쪽에 몇 층인지 알린다.
	OnElevatorFloorSelected.Broadcast(FloorIndex);
}

void UQuitHUDWidget::HandleMessengerCancelRequested()
{
	// Esc = 미션 취소
	CancelMessenger();
}

void UQuitHUDWidget::CancelMessenger()
{
	// 열려 있을 때만 알린다. (창이 닫혀 있을 때 스턴에 걸린 건 메신저와 상관없다)
	if (!IsMessengerOpen())
	{
		return;
	}

	// 먼저 창을 닫고(커서도 숨김) 미션 쪽에 알린다.
	// 닫은 뒤에 알려야, 받는 쪽에서 바로 다시 열어도 순서가 꼬이지 않는다.
	CloseMessenger();
	OnMessengerCancelled.Broadcast();
}

void UQuitHUDWidget::HandleMessengerReplySelected(int32 ReplyIndex)
{
	// 고른 답장은 메신저 창이 이미 내 말풍선으로 붙였다. 여기서는 몇 번인지 밖(미션 쪽)에 알리기만 한다.
	OnMessengerReplySelected.Broadcast(ReplyIndex);
}

void UQuitHUDWidget::HandleResultLeaveClicked()
{
	// 화면은 그대로 두고 밖(게임 쪽)에 알리기만 한다. 방을 나가면 맵이 바뀌면서 화면도 같이 사라진다.
	OnResultLeaveClicked.Broadcast();
}

void UQuitHUDWidget::HandleResultLobbyClicked()
{
	OnResultLobbyClicked.Broadcast();
}

void UQuitHUDWidget::HandleLobbyReadyClicked()
{
	OnLobbyReadyClicked.Broadcast();
}

void UQuitHUDWidget::HandleLobbyLeaveClicked()
{
	OnLobbyLeaveClicked.Broadcast();
}

void UQuitHUDWidget::HandleLobbyChatSubmitted(const FString& Message)
{
	OnLobbyChatSubmitted.Broadcast(Message);
}

bool UQuitHUDWidget::OpenMenu()
{
	if (!MenuWidget || MenuWidget->IsOpen())
	{
		return false;
	}

	// 결과 화면 · 로비 · 메신저가 떠 있으면 열지 않는다. 그 창들도 화면을 덮고 키를 받는다. (메신저의 Esc는 미션 취소)
	if (IsResultShown() || IsLobbyShown() || IsMessengerOpen())
	{
		return false;
	}

	MenuWidget->SetRemainingTime(LastRemainingSeconds);
	MenuWidget->OpenMenu();

	// 떠 있는 동안 키보드 · 마우스는 메뉴만 받는다. → Esc는 메뉴로 가고, 캐릭터는 멈춘다. (메신저 · 결과 화면과 같은 UI 전용 모드)
	// 열기 전에 누르고 있던 키(W 등)는 뗀 것으로 친다. 안 그러면 메뉴가 떠 있는 동안 캐릭터가 계속 걸어간다.
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->FlushPressedKeys();
	}
	if (AQuitHUD* QuitHUD = GetQuitHUD())
	{
		QuitHUD->SetUIOnlyInputMode(MenuWidget);
	}
	return true;
}

void UQuitHUDWidget::CloseMenu()
{
	// 이미 닫혀 있으면 아무것도 안 한다. (다른 창이 입력 모드를 쓰고 있을 수 있어서 건드리지 않음)
	if (!MenuWidget || !MenuWidget->IsOpen())
	{
		return;
	}

	MenuWidget->CloseMenu();
	RestoreInputMode();
}

bool UQuitHUDWidget::IsMenuOpen() const
{
	return MenuWidget && MenuWidget->IsOpen();
}

void UQuitHUDWidget::SetMenuRoom(const FText& RoomName, int32 PlayerCount, int32 MaxPlayers)
{
	if (MenuWidget)
	{
		MenuWidget->SetRoom(RoomName, PlayerCount, MaxPlayers);
	}
}

void UQuitHUDWidget::SetMenuAltKey(const FKey& Key)
{
	if (MenuWidget)
	{
		MenuWidget->SetAltKey(Key);
	}
}

void UQuitHUDWidget::HandleMenuCloseRequested()
{
	CloseMenu();
}

void UQuitHUDWidget::HandleMenuLeaveRequested()
{
	// 메뉴는 그대로 두고 밖(HUD 매니저)에 알리기만 한다. 방을 나가면 맵이 바뀌면서 화면도 같이 사라진다.
	OnMenuLeaveClicked.Broadcast();
}

void UQuitHUDWidget::RestoreInputMode()
{
	AQuitHUD* QuitHUD = GetQuitHUD();
	if (!QuitHUD)
	{
		return;
	}

	// 밑에 떠 있는 창 중 위에 있는 것부터 본다.
	if (IsResultShown())
	{
		QuitHUD->SetUIOnlyInputMode(ResultWidget);
	}
	else if (IsLobbyShown())
	{
		QuitHUD->SetUIOnlyInputMode(LobbyWidget);
	}
	else if (IsMessengerOpen())
	{
		QuitHUD->SetUIOnlyInputMode(MessengerWidget);
	}
	else if (IsElevatorPanelOpen())
	{
		QuitHUD->SetUIInputMode();   // 엘리베이터 창은 커서로 층을 고르면서 걸어 나갈 수도 있다.
	}
	else
	{
		QuitHUD->SetGameInputMode();
	}
}

void UQuitHUDWidget::SetLetterFloor(int32 FloorIndex)
{
	LetterFloor = FloorIndex;
	RefreshElevatorFloors();
}

void UQuitHUDWidget::RefreshElevatorFloors()
{
	if (ElevatorWidget && ElevatorWidget->IsOpen())
	{
		ElevatorWidget->SetFloors(CurrentFloor, LetterFloor);
	}
}

void UQuitHUDWidget::SetCursorMode(bool bShowCursor)
{
	// Esc 메뉴가 떠 있으면 입력 모드는 메뉴 것이다. 그 밑에서 엘리베이터 창 등이 열리고 닫혀도(밀려서 엘리베이터에 들어감)
	// 바꾸지 않는다. 메뉴를 닫을 때 RestoreInputMode가 그때 떠 있는 창에 맞춘다.
	if (IsMenuOpen())
	{
		return;
	}

	// 커서 · 입력 모드는 HUD 매니저(AQuitHUD)가 바꾼다.
	AQuitHUD* QuitHUD = GetQuitHUD();
	if (!QuitHUD)
	{
		return;
	}

	if (bShowCursor)
	{
		QuitHUD->SetUIInputMode();
	}
	else
	{
		QuitHUD->SetGameInputMode();
	}
}

AQuitHUD* UQuitHUDWidget::GetQuitHUD() const
{
	APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? PlayerController->GetHUD<AQuitHUD>() : nullptr;
}

void UQuitHUDWidget::RefreshGateMarker()
{
	if (!GateMarker)
	{
		return;
	}

	// 탈출 조건: 사직서를 들고 + 분노 게이지 100. 둘 다일 때만 정문으로 안내한다.
	// 디자이너에서는 Preview Holding Letter만 켜도 보이게 게이지 조건을 뺀다.
	const bool bCanQuit = bHoldingLetter && (LastAnger >= QuitAnger || IsDesignTime());
	GateMarker->SetMarkerActive(bCanQuit);
}
