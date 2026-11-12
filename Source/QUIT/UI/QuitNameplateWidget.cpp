// QuitNameplateWidget.cpp
#include "UI/QuitNameplateWidget.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UQuitNameplateWidget::SetPlayerInfo(const FText& PlayerName, FLinearColor SeatColor)
{
	// 같은 값이면 다시 칠하지 않는다. (HUD 매니저가 0.1초마다 넣어서)
	if (CurrentName.EqualTo(PlayerName) && CurrentSeatColor.Equals(SeatColor))
	{
		return;
	}

	CurrentName = PlayerName;
	CurrentSeatColor = SeatColor;
	ApplyState();
}

void UQuitNameplateWidget::SetHasLetter(bool bHasLetter)
{
	if (bCurrentHasLetter == bHasLetter)
	{
		return;
	}

	bCurrentHasLetter = bHasLetter;
	ApplyState();
}

void UQuitNameplateWidget::SetStunned(bool bStunned)
{
	if (bCurrentStunned == bStunned)
	{
		return;
	}

	bCurrentStunned = bStunned;
	ApplyState();
}

void UQuitNameplateWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 값을 지금 값으로 쓴다.
		CurrentName = PreviewName;
		CurrentSeatColor = PreviewSeatColor;
		bCurrentHasLetter = bPreviewHasLetter;
		bCurrentStunned = bPreviewStunned;
	}

	// 게임: 기억해 둔 값을 그대로 다시 칠한다. (처음엔 사직서 · 스턴 꺼짐)
	// WidgetComponent가 화면용 위젯을 다시 만들면 이 함수가 또 불리는데, 그때 표시가 초기화되지 않게 하려는 것
	ApplyState();
}

void UQuitNameplateWidget::ApplyState()
{
	if (NameText)
	{
		NameText->SetText(CurrentName);
	}

	if (SeatStripe)
	{
		SeatStripe->SetColorAndOpacity(CurrentSeatColor);
	}

	// 사직서: 바깥 상자를 금색으로 칠하면 명찰 둘레(Padding 2)만 금색으로 보인다.
	if (LetterFrame)
	{
		LetterFrame->SetBrushColor(bCurrentHasLetter ? LetterColor : FLinearColor::Transparent);
	}

	SetShown(LetterIcon, bCurrentHasLetter);
	SetShown(StunBadge, bCurrentStunned);
}

void UQuitNameplateWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}