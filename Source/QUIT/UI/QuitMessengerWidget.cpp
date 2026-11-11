// QuitMessengerWidget.cpp
#include "UI/QuitMessengerWidget.h"
#include "UI/QuitChatBubbleWidget.h"
#include "Components/DynamicEntryBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"

void UQuitMessengerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 키보드 포커스를 받을 수 있는 위젯으로 만든다. (WBP Class Defaults의 Is Focusable과 같은 것)
	// 열 때 HUD가 이 창에 포커스를 줘야 Esc(2단계부터는 1 · 2 · 3도)가 여기로 들어온다.
	SetIsFocusable(true);

	// WBP에 적어 둔 상대 이름("옆 팀 김대리")을 기억해 둔다.
	if (PartnerNameText)
	{
		DefaultPartnerName = PartnerNameText->GetText();
	}
}

void UQuitMessengerWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 대화를 말풍선으로 깔아서 시안과 비교해 본다. Preview Open을 끄면 숨긴다.
		if (ChatList)
		{
			ChatList->Reset();
			for (int32 Index = 0; Index < PreviewMessages.Num(); ++Index)
			{
				if (UQuitChatBubbleWidget* Bubble = ChatList->CreateEntry<UQuitChatBubbleWidget>())
				{
					Bubble->SetMessage(PreviewMessages[Index], Index % 2 == 1);
				}
			}
		}
		SetVisibility(bPreviewOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		return;
	}

	// 게임: 닫혀 있으면 숨긴다. (처음엔 닫힌 채로 시작)
	if (!bOpen)
	{
		HideWidget();
	}
}

void UQuitMessengerWidget::OpenPanel(const FText& PartnerName)
{
	bOpen = true;

	// 새 대화로 시작한다. 지난번 말풍선은 치운다. (말풍선 위젯은 버리지 않고 다음에 다시 쓴다)
	if (ChatList)
	{
		ChatList->Reset();
	}

	// 대화 상대 이름. 비워서 넘기면 WBP에 적어 둔 이름으로
	if (PartnerNameText)
	{
		PartnerNameText->SetText(PartnerName.IsEmpty() ? DefaultPartnerName : PartnerName);
	}

	ShowWidget();
}

void UQuitMessengerWidget::ClosePanel()
{
	bOpen = false;
	HideWidget();
}

bool UQuitMessengerWidget::IsOpen() const
{
	return bOpen;
}

void UQuitMessengerWidget::AddMessage(const FText& Message, bool bMine)
{
	if (!ChatList)
	{
		return;
	}

	// 말풍선 하나를 맨 아래에 만든다. 모양(WBP_HUD_ChatBubble)은 WBP에서 ChatList의 Entry Widget Class로 정해 둔다.
	if (UQuitChatBubbleWidget* Bubble = ChatList->CreateEntry<UQuitChatBubbleWidget>())
	{
		Bubble->SetMessage(Message, bMine);
	}

	// 새 말풍선이 보이게 맨 아래로 내린다.
	// 지금 바로 내리는 게 아니라 "다음에 그릴 때 끝으로" 표시만 해 둔다. 그래서 말풍선이 늘어난 높이로 정확히 끝까지 내려간다.
	if (ChatScroll)
	{
		ChatScroll->ScrollToEnd();
	}
}

void UQuitMessengerWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::Visible);
}

FReply UQuitMessengerWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 꾹 눌러서 반복으로 들어오는 입력은 무시한다. (한 번 누르면 한 번만)
	if (bOpen && !InKeyEvent.IsRepeat())
	{
		// Esc: 미션 취소. 창은 HUD가 닫는다. (커서 · 입력 모드도 같이 돌려야 해서)
		if (InKeyEvent.GetKey() == EKeys::Escape)
		{
			OnCancelRequested.Broadcast();
			return FReply::Handled();
		}
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UQuitMessengerWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	// 말풍선 · 창 바탕 · 창 밖 어디를 눌러도 여기서 끝낸다. 클릭이 게임(몸통 박치기)으로 새지 않는다.
	// 이 창은 화면 전체를 덮어서, 어디를 눌러도 키보드 포커스가 이 창에 남는다.
	return FReply::Handled();
}
