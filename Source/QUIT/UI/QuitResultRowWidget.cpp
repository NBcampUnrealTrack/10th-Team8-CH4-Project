// QuitResultRowWidget.cpp
#include "UI/QuitResultRowWidget.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UQuitResultRowWidget::SetEntry(const FQuitResultEntry& Entry, bool bLastRow)
{
	// 줄 바탕: 퇴사한 사람 줄만 연노랑 + 왼쪽 금색 막대로 강조한다.
	if (RowBg)
	{
		RowBg->SetBrushColor(Entry.bQuit ? WinnerRowColor : NormalRowColor);
	}
	SetShown(WinnerBar, Entry.bQuit);

	// 순위 동그라미: 1 · 2 · 3등은 금 · 은 · 동, 4등부터는 연한 바탕 + 테두리.
	// 테두리가 있다 없다 해서 색만 바꾸지 않고 브러시를 통째로 새로 만든다. (둥근 상자 + 높이 반 반지름 = 동그라미)
	const int32 MedalIndex = Entry.Rank - 1;
	const bool bMedal = MedalColors.IsValidIndex(MedalIndex);
	if (RankBadge)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(bMedal ? MedalColors[MedalIndex] : OtherRankColor);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
		Brush.OutlineSettings.Color = FSlateColor(OtherRankOutlineColor);
		Brush.OutlineSettings.Width = bMedal ? 0.f : 1.f;
		RankBadge->SetBrush(Brush);

		// Border의 Brush Color는 브러시 색에 곱해진다. WBP에서 바꿔 뒀어도 색이 섞이지 않게 흰색(= 그대로)으로 둔다.
		RankBadge->SetBrushColor(FLinearColor::White);
	}
	if (RankText)
	{
		RankText->SetText(FText::AsNumber(Entry.Rank));
		RankText->SetColorAndOpacity(FSlateColor(bMedal ? MedalTextColor : OtherRankTextColor));
	}

	// 동그란 프로필은 자리 색으로. 동그란 모양은 WBP에 정해 둔 브러시를 그대로 쓰고 색만 바꾼다.
	if (Avatar)
	{
		Avatar->SetBrushColor(Entry.SeatColor);
	}
	if (NameText)
	{
		NameText->SetText(Entry.PlayerName);
	}
	SetShown(MeBadge, Entry.bIsMe);

	// 결과 알약: 퇴사(연초록 + 문 아이콘) / 야근(연회색 + 달 아이콘) / 출장 중(결과가 나온 뒤 나간 사람, 아이콘 없음)
	// 퇴사에 성공한 사람은 나갔어도 "퇴사"로 보여 준다. (퇴사하고 회사를 나간 거라 자연스러움)
	const bool bShowLeft = Entry.bLeft && !Entry.bQuit;
	if (ResultPill)
	{
		ResultPill->SetBrushColor(Entry.bQuit ? QuitPillColor : (bShowLeft ? LeftPillColor : StayPillColor));
	}
	if (ResultText)
	{
		ResultText->SetText(Entry.bQuit ? QuitLabel : (bShowLeft ? LeftLabel : StayLabel));
		ResultText->SetColorAndOpacity(FSlateColor(Entry.bQuit ? QuitTextColor : (bShowLeft ? LeftTextColor : StayTextColor)));
	}
	SetShown(QuitIcon, Entry.bQuit);
	SetShown(StayIcon, !Entry.bQuit && !bShowLeft);

	// 나간 사람 줄은 흐리게. 줄 위젯을 다시 쓰니까(Reset → CreateEntry) 안 나간 사람 줄은 1로 되돌린다.
	SetRenderOpacity(bShowLeft ? LeftRowOpacity : 1.f);

	// 분노 게이지: 막대 길이 = 게이지 / 100
	if (AngerBar)
	{
		AngerBar->SetPercent(FMath::Clamp(Entry.Anger / 100.f, 0.f, 1.f));
	}
	if (AngerText)
	{
		AngerText->SetText(FText::AsNumber(Entry.Anger));
	}

	// 횟수 칸. 아직 세는 곳이 없으면(-1) "-"
	SetCount(MissionText, MissionUnit, Entry.MissionCount);
	SetCount(BodySlamText, BodySlamUnit, Entry.BodySlamCount);
	SetCount(NagText, NagUnit, Entry.NagCount);

	// 맨 아래 줄은 구분선을 숨긴다. (선이 순위표 맨 아래에 혼자 남지 않게)
	SetShown(Divider, !bLastRow);
}

void UQuitResultRowWidget::SetCount(UTextBlock* NumberText, UWidget* UnitWidget, int32 Count) const
{
	const bool bKnown = Count >= 0;
	if (NumberText)
	{
		NumberText->SetText(bKnown ? FText::AsNumber(Count) : UnknownCountText);
	}

	// "-" 옆에 "개" · "회"가 붙으면 어색해서 모를 때는 단위를 숨긴다.
	SetShown(UnitWidget, bKnown);
}

void UQuitResultRowWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
