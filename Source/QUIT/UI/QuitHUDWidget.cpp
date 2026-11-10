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

// 아래 함수들은 대부분 같은 방식이다.
// 실제 표시는 각 칸 위젯이 하고, HUD는 받은 값을 넘겨주기만 한다.

void UQuitHUDWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너: Preview Holding Letter로 사직서를 든 화면을 미리 본다.
	// 게임: 기억해 둔 상태(처음엔 사직서 없음)로 맞춘다. → 시작하면 구르기 칸이 숨는다.
	SetHoldingLetter(IsDesignTime() ? bPreviewHoldingLetter : bHoldingLetter);
}

void UQuitHUDWidget::SetRemainingTime(float RemainingSeconds)
{
	// 게임 로그 시각을 찍을 때 쓰려고 마지막 값을 기억해 둔다.
	LastRemainingSeconds = RemainingSeconds;

	if (TimerWidget)
	{
		TimerWidget->SetRemainingTime(RemainingSeconds);
	}
}

void UQuitHUDWidget::SetCurrentFloor(int32 FloorIndex)
{
	if (FloorWidget)
	{
		FloorWidget->SetFloor(FloorIndex);
	}
}

void UQuitHUDWidget::ShowLetterOnFloor(int32 FloorIndex)
{
	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowLetterOnFloor(FloorIndex);
	}
}

void UQuitHUDWidget::ShowLetterHolder(const FText& HolderName, int32 FloorIndex)
{
	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowLetterHolder(HolderName, FloorIndex);
	}
}

void UQuitHUDWidget::ShowMyLetter()
{
	if (LetterAlertWidget)
	{
		LetterAlertWidget->ShowMyLetter();
	}
}

void UQuitHUDWidget::HideLetterAlert()
{
	if (LetterAlertWidget)
	{
		LetterAlertWidget->HideWidget();
	}
}

void UQuitHUDWidget::SetAnger(int32 NewAnger)
{
	// 사직서 배너 아래 줄을 고를 때 쓰려고 마지막 값을 기억해 둔다.
	LastAnger = NewAnger;

	if (AngerWidget)
	{
		AngerWidget->SetAnger(NewAnger);
	}
}

void UQuitHUDWidget::SetRanking(const TArray<FQuitRankingEntry>& Entries)
{
	if (RankingWidget)
	{
		RankingWidget->SetRanking(Entries);
	}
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
	if (BodySlamSlot)
	{
		BodySlamSlot->SetLocked(bHolding);
	}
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

	// 사직서 알림: 내가 들었으면 "내가 들고 있어요".
	// 놓았을 때는 사직서가 어디로 갔는지(바닥 · 다른 사람) 여기서 알 수 없으니, 다른 함수에 맡긴다.
	if (bHolding)
	{
		ShowMyLetter();
	}

	// 정문 위치 표시: 사직서를 든 동안만 켠다. (들고 어디로 가야 하는지 알려 주려고)
	if (GateMarker)
	{
		GateMarker->SetMarkerActive(bHolding);
	}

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

void UQuitHUDWidget::ShowLetterBanner()
{
	if (BannerWidget)
	{
		// 분노 게이지가 이미 100이면 바로 정문으로, 아니면 게이지부터 채우라고 알려 준다.
		const FText& Subtitle = (LastAnger >= 100) ? LetterBannerReadyText : LetterBannerNotReadyText;
		BannerWidget->ShowBanner(LetterBannerTitle, Subtitle);
	}
}