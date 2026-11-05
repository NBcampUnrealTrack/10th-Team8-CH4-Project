#include "UI/QuitRankingRowWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"

void UQuitRankingRowWidget::SetEntry(int32 Rank, const FQuitRankingEntry& Entry)
{
	if (RankText)
	{
		RankText->SetText(FText::AsNumber(Rank));
	}

	if (ColorDot)
	{
		// 자리 색으로 점을 칠한다.
		ColorDot->SetColorAndOpacity(Entry.SeatColor);
	}

	if (NameText)
	{
		NameText->SetText(Entry.PlayerName);
	}

	if (ValueText)
	{
		ValueText->SetText(FText::AsNumber(Entry.Anger));
	}

	if (MiniBar)
	{
		// 막대 길이 = 게이지 / 100, 색은 자리 색
		MiniBar->SetPercent(FMath::Clamp(Entry.Anger / 100.f, 0.f, 1.f));
		MiniBar->SetFillColorAndOpacity(Entry.SeatColor);
	}

	// 상황에 따라 켜고 끄는 표시들
	SetShown(MeText, Entry.bIsMe);
	SetShown(LetterBadge, Entry.bHasLetter);
	SetShown(StunBadge, Entry.bIsStunned);
}

void UQuitRankingRowWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}