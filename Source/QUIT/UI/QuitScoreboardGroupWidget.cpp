// QuitScoreboardGroupWidget.cpp
#include "UI/QuitScoreboardGroupWidget.h"
#include "Components/DynamicEntryBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Engine/Texture2D.h"

void UQuitScoreboardGroupWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 배지 · 제목 · 장소: 디자이너와 게임 둘 다. (WBP_Scoreboard에서 묶음마다 정한 글자)
	ApplyLabels();

	// 디자이너: Preview Here로 내가 있는 층 모양을 본다. 줄은 MissionList의 미리보기 줄이 보인다.
	// 게임: 점수판이 SetHere · SetEntries로 채운다. 그 전에는 보통 모양.
	if (IsDesignTime())
	{
		bHere = bPreviewHere;
	}
	ApplyHere();
}

void UQuitScoreboardGroupWidget::SetEntries(const TArray<FQuitTodoEntry>& Entries)
{
	if (MissionList)
	{
		// 있던 줄을 치우고(줄 위젯은 버리지 않고 다음에 다시 쓴다), 미션 수만큼 줄을 만든다. (포스트잇과 같은 방식)
		// 줄 모양(WBP_Scoreboard_MissionRow)은 WBP에서 MissionList의 Entry Widget Class로 정해 둔다.
		MissionList->Reset();
		for (const FQuitTodoEntry& Entry : Entries)
		{
			if (UQuitTodoRowWidget* Row = MissionList->CreateEntry<UQuitTodoRowWidget>())
			{
				Row->SetEntry(Entry);
			}
		}
	}

	// 지금 맵에 미션이 없는 묶음은 자리째 숨긴다. (미션을 아직 안 놓은 층)
	if (bHideWhenEmpty && Entries.Num() == 0)
	{
		HideWidget();
	}
	else
	{
		ShowWidget();
	}
}

void UQuitScoreboardGroupWidget::SetHere(bool bInHere)
{
	bHere = bInHere;
	ApplyHere();
}

void UQuitScoreboardGroupWidget::ApplyLabels()
{
	if (TitleText)
	{
		TitleText->SetText(Title);
	}

	if (AreaText)
	{
		AreaText->SetText(Area);
	}
	SetShown(AreaText, !Area.IsEmpty());

	// 배지: 아이콘을 넣었으면 아이콘(엘리베이터 · 곳곳), 아니면 글자("B1" · "2")
	// 아이콘 크기는 WBP에서 정한 Image Size 그대로 둔다. (bMatchSize = false)
	const bool bUseIcon = (BadgeIconTexture != nullptr);
	if (BadgeIcon && bUseIcon)
	{
		BadgeIcon->SetBrushFromTexture(BadgeIconTexture, false);
	}
	SetShown(BadgeIcon, bUseIcon);

	if (BadgeText)
	{
		BadgeText->SetText(Badge);
	}
	SetShown(BadgeText, !bUseIcon);
}

void UQuitScoreboardGroupWidget::ApplyHere()
{
	// 테두리 · 바탕 · 배지 색 (내가 있는 층이면 파랑)
	if (GroupFrame)
	{
		GroupFrame->SetBrushColor(bHere ? HereFrameColor : NormalFrameColor);
	}
	if (GroupFill)
	{
		GroupFill->SetBrushColor(bHere ? HereFillColor : NormalFillColor);
	}
	if (BadgeBox)
	{
		BadgeBox->SetBrushColor(bHere ? HereBadgeColor : NormalBadgeColor);
	}

	// 배지 글자 · 아이콘: 파란 바탕 위에서는 진한 남색이라야 잘 읽힌다.
	const FLinearColor BadgeInk = bHere ? HereBadgeInkColor : NormalBadgeInkColor;
	if (BadgeText)
	{
		BadgeText->SetColorAndOpacity(FSlateColor(BadgeInk));
	}
	if (BadgeIcon)
	{
		BadgeIcon->SetColorAndOpacity(BadgeInk);
	}

	SetShown(HereBadge, bHere);
}

void UQuitScoreboardGroupWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
