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

// 아래 함수들은 모두 같은 방식이다.
// 실제 표시는 각 칸 위젯이 하고, HUD는 받은 값을 넘겨주기만 한다.

void UQuitHUDWidget::SetRemainingTime(float RemainingSeconds)
{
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