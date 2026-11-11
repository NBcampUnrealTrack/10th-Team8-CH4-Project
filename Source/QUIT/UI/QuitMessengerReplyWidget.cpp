// QuitMessengerReplyWidget.cpp
#include "UI/QuitMessengerReplyWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"

void UQuitMessengerReplyWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: WBP에 적어 둔 예시 답장이 보이게 "답장 있음"으로 두고, Preview Hovered대로 칠한다.
		bHasReply = true;
		bHovered = bPreviewHovered;
	}

	// 게임: 기억해 둔 상태로 칠한다. (처음엔 답장이 없어서 숨어 있다)
	ApplyState();
}

void UQuitMessengerReplyWidget::SetReplyIndex(int32 InReplyIndex)
{
	ReplyIndex = InReplyIndex;

	// 번호 글자: 0번 줄 → "1"
	if (NumberText)
	{
		NumberText->SetText(FText::AsNumber(ReplyIndex + 1));
	}
}

void UQuitMessengerReplyWidget::SetReply(const FText& InReply)
{
	Reply = InReply;
	bHasReply = true;

	if (ReplyText)
	{
		ReplyText->SetText(Reply);
	}
	ApplyState();
}

void UQuitMessengerReplyWidget::ClearReply()
{
	Reply = FText::GetEmpty();
	bHasReply = false;
	bHovered = false;
	ApplyState();
}

void UQuitMessengerReplyWidget::ClearHover()
{
	bHovered = false;
	ApplyState();
}

void UQuitMessengerReplyWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::Visible);
}

void UQuitMessengerReplyWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	bHovered = true;
	ApplyState();
}

void UQuitMessengerReplyWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	bHovered = false;
	ApplyState();
}

FReply UQuitMessengerReplyWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	// 왼쪽 버튼으로 답장이 있는 줄을 눌렀을 때만 알린다.
	if (bHasReply && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnReplyClicked.Broadcast(ReplyIndex);
	}

	// 클릭은 여기서 끝낸다. 이 줄은 포커스를 받지 않아서, 키보드 포커스는 메신저 창에 그대로 남는다.
	return FReply::Handled();
}

void UQuitMessengerReplyWidget::ApplyState()
{
	// 답장이 없는 줄은 Hidden: 안 보이고 눌리지도 않지만 자리는 차지한다.
	// Collapsed로 하면 줄이 빠진 만큼 대화 칸이 늘었다 줄었다 해서 말풍선이 흔들린다.
	SetVisibility(bHasReply ? ESlateVisibility::Visible : ESlateVisibility::Hidden);

	// 답장이 있는 줄에 마우스가 올라가 있을 때만 파랗게 바꾼다.
	const bool bShowHover = bHovered && bHasReply;

	if (ReplyRing)
	{
		ReplyRing->SetBrushColor(bShowHover ? HoverRingColor : RingColor);
		ReplyRing->SetPadding(FMargin(bShowHover ? HoverRingWidth : RingWidth));   // 바깥과 안쪽 사이 = 테두리 두께
	}
	if (ReplyFill)
	{
		ReplyFill->SetBrushColor(bShowHover ? HoverFillColor : FillColor);
	}
	if (NumberText)
	{
		NumberText->SetColorAndOpacity(FSlateColor(bShowHover ? HoverNumberColor : NumberColor));
	}
}
