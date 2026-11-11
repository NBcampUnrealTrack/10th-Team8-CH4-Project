// QuitChatBubbleWidget.cpp
#include "UI/QuitChatBubbleWidget.h"
#include "Components/TextBlock.h"

void UQuitChatBubbleWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: Preview Mine대로 한쪽 줄만 보인다. 글자는 WBP에 적어 둔 예시를 그대로 둔다.
		bMine = bPreviewMine;
		ApplyRows();
		return;
	}

	// 게임: 기억해 둔 말풍선으로 다시 칠한다. (처음 만들어질 때는 빈 글자 → 바로 뒤에 SetMessage가 채운다)
	ApplyMessage();
}

void UQuitChatBubbleWidget::SetMessage(const FText& InMessage, bool bInMine)
{
	Message = InMessage;
	bMine = bInMine;
	ApplyMessage();
}

void UQuitChatBubbleWidget::ApplyMessage()
{
	ApplyRows();

	// 보이는 쪽 줄의 글자만 바꾼다.
	if (UTextBlock* Text = bMine ? MineText.Get() : TheirsText.Get())
	{
		Text->SetText(Message);
	}
}

void UQuitChatBubbleWidget::ApplyRows()
{
	// 안 쓰는 줄은 Collapsed로 숨긴다. Hidden과 달리 자리도 안 차지해서, 말풍선 높이가 보이는 줄만큼만 된다.
	if (TheirsRow)
	{
		TheirsRow->SetVisibility(bMine ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (MineRow)
	{
		MineRow->SetVisibility(bMine ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
