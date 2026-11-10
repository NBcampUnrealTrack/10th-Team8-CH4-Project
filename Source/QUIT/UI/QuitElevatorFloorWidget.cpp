// QuitElevatorFloorWidget.cpp
#include "UI/QuitElevatorFloorWidget.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UQuitElevatorFloorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 줄 버튼의 클릭 · 마우스 올림 · 내림을 받는다.
	if (RowButton)
	{
		RowButton->OnClicked.AddDynamic(this, &UQuitElevatorFloorWidget::HandleClicked);
		RowButton->OnHovered.AddDynamic(this, &UQuitElevatorFloorWidget::HandleHovered);
		RowButton->OnUnhovered.AddDynamic(this, &UQuitElevatorFloorWidget::HandleUnhovered);
	}
}

void UQuitElevatorFloorWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 줄마다 Details에서 정한 번호 · 이름 · 설명을 넣는다.
	if (NumberText)
	{
		NumberText->SetText(NumberLabel);
	}
	if (NameText)
	{
		NameText->SetText(FloorName);
	}
	if (DescText)
	{
		DescText->SetText(FloorDesc);
	}

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 체크대로 보여 준다.
		bCurrent = bPreviewCurrent;
		bHasLetter = bPreviewHasLetter;
		bHovered = bPreviewHovered;
		bLocked = bPreviewLocked;
	}

	// 게임: 기억해 둔 상태 그대로 다시 칠한다.
	ApplyState();
}

void UQuitElevatorFloorWidget::SetFloorIndex(int32 InFloorIndex)
{
	FloorIndex = InFloorIndex;
}

void UQuitElevatorFloorWidget::SetFloorState(bool bInCurrent, bool bInHasLetter)
{
	bCurrent = bInCurrent;
	bHasLetter = bInHasLetter;
	ApplyState();
}

void UQuitElevatorFloorWidget::SetLocked(bool bInLocked)
{
	bLocked = bInLocked;
	ApplyState();
}

void UQuitElevatorFloorWidget::ClearHover()
{
	bHovered = false;
	ApplyState();
}

void UQuitElevatorFloorWidget::HandleClicked()
{
	// 지금 층(이미 와 있음) · 잠김(누가 잡고 있음)이면 눌러도 아무 일 없다.
	if (CanSelect())
	{
		OnFloorClicked.Broadcast(FloorIndex);
	}
}

void UQuitElevatorFloorWidget::HandleHovered()
{
	bHovered = true;
	ApplyState();
}

void UQuitElevatorFloorWidget::HandleUnhovered()
{
	bHovered = false;
	ApplyState();
}

bool UQuitElevatorFloorWidget::CanSelect() const
{
	return !bCurrent && !bLocked;
}

void UQuitElevatorFloorWidget::ApplyState()
{
	// 고를 수 있는 줄에 마우스가 올라가 있을 때만 파랗게 바꾼다.
	const bool bShowHover = bHovered && CanSelect();

	// 줄 바탕 · 파란 테두리
	if (RowFill)
	{
		RowFill->SetBrushColor(bShowHover ? HoverRowColor : (bCurrent ? CurrentRowColor : RowColor));
	}
	SetShown(RowOutline, bShowHover);

	// 동그라미: 마우스 올림 → 지금 층 → 평소 순서로 고른다.
	const FLinearColor Ring = bShowHover ? HoverRingColor : (bCurrent ? CurrentRingColor : RingColor);
	const FLinearColor Fill = bShowHover ? HoverFillColor : (bCurrent ? CurrentFillColor : FillColor);
	const FLinearColor Number = bShowHover ? HoverNumberColor : (bCurrent ? CurrentNumberColor : NumberColor);
	const float Width = (bCurrent && !bShowHover) ? CurrentRingWidth : RingWidth;

	if (CircleRing)
	{
		CircleRing->SetBrushColor(Ring);
		CircleRing->SetPadding(FMargin(Width));   // 바깥 원과 안쪽 원 사이 = 테두리 두께
	}
	if (CircleFill)
	{
		CircleFill->SetBrushColor(Fill);
	}
	if (NumberText)
	{
		NumberText->SetColorAndOpacity(FSlateColor(Number));
	}

	// 꼬리표: 현재 층 · 사직서는 상태에 따라, 정문은 Details 체크대로
	SetShown(CurrentTag, bCurrent);
	SetShown(LetterTag, bHasLetter);
	SetShown(GateTag, bHasGate);

	// 잠기면 줄 전체를 흐리게
	SetRenderOpacity(bLocked ? LockedOpacity : 1.f);
}

void UQuitElevatorFloorWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}