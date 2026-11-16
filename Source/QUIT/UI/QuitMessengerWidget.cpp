// QuitMessengerWidget.cpp
#include "UI/QuitMessengerWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "UI/QuitChatBubbleWidget.h"
#include "Components/DynamicEntryBox.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"

void UQuitMessengerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 키보드 포커스를 받을 수 있는 위젯으로 만든다. (WBP Class Defaults의 Is Focusable과 같은 것)
	// 열 때 HUD가 이 창에 포커스를 줘야 Esc · 1 · 2 · 3이 여기로 들어온다.
	SetIsFocusable(true);

	// WBP에 적어 둔 상대 이름("옆 팀 김대리")을 기억해 둔다.
	if (PartnerNameText)
	{
		DefaultPartnerName = PartnerNameText->GetText();
	}

	// 답장 줄이 클릭되면 HandleReplyClicked가 불리게 연결한다.
	for (UQuitMessengerReplyWidget* Row : GetReplyRows())
	{
		if (Row)
		{
			Row->OnReplyClicked.AddDynamic(this, &UQuitMessengerWidget::HandleReplyClicked);
		}
	}
}

void UQuitMessengerWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 답장 줄마다 몇 번인지 정해 준다. (줄 이름 ReplyRow1 ~ ReplyRow3 순서 = 0 ~ 2, 번호 글자 "1" ~ "3")
	const TArray<UQuitMessengerReplyWidget*> Rows = GetReplyRows();
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		if (Rows[Index])
		{
			Rows[Index]->SetReplyIndex(Index);
		}
	}

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 대화 · 답장 · 진행 · 부장 경고를 깔아서 시안과 비교해 본다. Preview Open을 끄면 숨긴다.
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
		SetReplies(PreviewReplies);
		SetProgress(PreviewProgressDone, PreviewProgressTotal, PreviewProgressReward);

		// 부장 경고 띠: Preview Boss Warning대로. 거리 글자는 매번 새로 쓴다. (Boss Warning Format을 고쳐도 바로 보이게)
		ShownBossMeters = INDEX_NONE;
		if (bPreviewBossWarning)
		{
			ShowBossWarning(PreviewBossMeters);
		}
		else
		{
			HideBossWarning();
		}

		SetVisibility(bPreviewOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		return;
	}

	// 게임: 부장 경고 띠는 꺼진 채로 시작한다. (WBP에서는 보이게 만들어 둬도 된다)
	if (BossWarningBar)
	{
		BossWarningBar->SetVisibility(bBossWarningShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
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

	// 답장 · 진행도 비운다. 미션 쪽이 SetReplies · SetProgress로 채운다.
	ClearReplies();
	SetProgress(0, 0, 0);

	// 부장 경고도 끈 채로 연다. 부장이 가까이 있으면 HUD 매니저가 0.1초 안에 다시 띄운다.
	HideBossWarning();

	// 대화 상대 이름. 비워서 넘기면 WBP에 적어 둔 이름으로
	if (PartnerNameText)
	{
		PartnerNameText->SetText(PartnerName.IsEmpty() ? DefaultPartnerName : PartnerName);
	}

	ShowWidget();
	PlayUISound(OpenSound);

	// 창이 살짝 작고 아래에 있다가 톡 튀어나온다. 그림자도 같이
	PlayMotion(Window, 0.22f, 0.f, 0.92f, FVector2D(0.f, 24.f), 0.f, EQuitMotionEase::OutBack);
	PlayMotion(ShadowBox, 0.22f, 0.f, 0.92f, FVector2D(0.f, 24.f), 0.f, EQuitMotionEase::OutBack);
}

void UQuitMessengerWidget::ClosePanel()
{
	bOpen = false;

	// 다음에 열 때 마우스 올림 표시가 남아 있지 않게 지운다.
	for (UQuitMessengerReplyWidget* Row : GetReplyRows())
	{
		if (Row)
		{
			Row->ClearHover();
		}
	}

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

		// 말풍선이 말한 사람 쪽(내 말 = 오른쪽, 상대 말 = 왼쪽)에서 톡 밀려 나온다.
		// 말풍선 줄은 대화 칸 너비를 꽉 채워서, 크기는 안 바꾸고 자리 · 투명도만 움직인다.
		PlayMotion(Bubble, 0.22f, 0.f, 1.f, FVector2D(bMine ? 28.f : -28.f, 10.f), 0.f, EQuitMotionEase::OutBack);
	}

	// 상대 말 = MessageSound, 내 답장 = SendSound
	PlayUISound(bMine ? SendSound : MessageSound);

	// 새 말풍선이 보이게 맨 아래로 내린다.
	// 지금 바로 내리는 게 아니라 "다음에 그릴 때 끝으로" 표시만 해 둔다. 그래서 말풍선이 늘어난 높이로 정확히 끝까지 내려간다.
	if (ChatScroll)
	{
		ChatScroll->ScrollToEnd();
	}
}

void UQuitMessengerWidget::SetReplies(const TArray<FText>& Replies)
{
	// 줄 순서대로 채운다. 3개보다 적으면 남는 줄은 숨고, 3개보다 많으면 4번째부터는 버린다.
	const TArray<UQuitMessengerReplyWidget*> Rows = GetReplyRows();
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		if (!Rows[Index])
		{
			continue;
		}

		if (Replies.IsValidIndex(Index))
		{
			Rows[Index]->SetReply(Replies[Index]);
		}
		else
		{
			Rows[Index]->ClearReply();
		}
	}
}

void UQuitMessengerWidget::SetProgress(int32 Done, int32 Total, int32 Reward)
{
	// 진행이 없는 대화(Total 0)면 "수다 ●●○ …" 묶음을 통째로 숨긴다.
	if (ProgressBox)
	{
		ProgressBox->SetVisibility(Total > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Total <= 0)
	{
		return;
	}

	Done = FMath::Clamp(Done, 0, Total);

	// 점: 앞에서부터 Total개만 보이고, 그중 앞의 Done개는 초록으로 채운다.
	// WBP에 점을 Total보다 많이 놓았으면 남는 점은 숨긴다.
	if (ProgressDots)
	{
		for (int32 Index = 0; Index < ProgressDots->GetChildrenCount(); ++Index)
		{
			UWidget* Dot = ProgressDots->GetChildAt(Index);
			if (!Dot)
			{
				continue;
			}

			if (Index < Total)
			{
				Dot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				PaintDot(Dot, Index < Done);
			}
			else
			{
				Dot->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	// 글자: "2 / 3 · 끝까지 하면 +10"
	if (ProgressText)
	{
		ProgressText->SetText(FText::Format(ProgressFormat, FText::AsNumber(Done), FText::AsNumber(Total), FText::AsNumber(Reward)));
	}
}

void UQuitMessengerWidget::ShowBossWarning(float Meters)
{
	// 거리는 m 단위로 반올림한다. HUD 매니저가 0.1초마다 불러도, 숫자가 그대로면 글자를 다시 쓰지 않는다.
	const int32 RoundedMeters = FMath::Max(0, FMath::RoundToInt32(Meters));
	if (BossWarningText && RoundedMeters != ShownBossMeters)
	{
		ShownBossMeters = RoundedMeters;
		BossWarningText->SetText(FText::Format(BossWarningFormat, FText::AsNumber(RoundedMeters)));
	}

	// 띠가 처음 뜰 때만 소리 (HUD 매니저가 0.1초마다 불러서 거리 숫자만 바꾼다)
	if (!bBossWarningShown)
	{
		PlayUISound(WarningSound);
	}
	SetBossWarningVisible(true);
}

void UQuitMessengerWidget::HideBossWarning()
{
	SetBossWarningVisible(false);
}

bool UQuitMessengerWidget::IsBossWarningShown() const
{
	return bBossWarningShown;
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
		const FKey Key = InKeyEvent.GetKey();

		// Esc: 미션 취소. 창은 HUD가 닫는다. (커서 · 입력 모드도 같이 돌려야 해서)
		if (Key == EKeys::Escape)
		{
			OnCancelRequested.Broadcast();
			return FReply::Handled();
		}

		// 1 · 2 · 3: 그 번호 답장을 고른다. 답장이 없는 줄이면(상대가 말하는 중) 아무 일 없다.
		const int32 ReplyIndex = GetReplyIndexFromKey(Key);
		if (ReplyIndex != INDEX_NONE)
		{
			SelectReply(ReplyIndex);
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

void UQuitMessengerWidget::HandleReplyClicked(int32 ReplyIndex)
{
	SelectReply(ReplyIndex);
}

void UQuitMessengerWidget::SelectReply(int32 ReplyIndex)
{
	const TArray<UQuitMessengerReplyWidget*> Rows = GetReplyRows();
	UQuitMessengerReplyWidget* Row = Rows.IsValidIndex(ReplyIndex) ? Rows[ReplyIndex] : nullptr;
	if (!bOpen || !Row || !Row->HasReply())
	{
		return;
	}

	// 줄을 비우기 전에 글자를 복사해 둔다.
	const FText Reply = Row->GetReply();

	// 한 번 고르면 다음 답장이 올 때까지 답장 버튼을 숨긴다. → 두 번 고르기(연타 · 클릭 + 키)를 막는다.
	ClearReplies();

	// 고른 답장은 바로 내 말풍선으로 붙인다. 미션 쪽에서 따로 붙일 필요 없다.
	AddMessage(Reply, true);

	// 몇 번을 골랐는지 HUD(→ 미션 쪽)에 알린다.
	OnReplySelected.Broadcast(ReplyIndex);
}

TArray<UQuitMessengerReplyWidget*> UQuitMessengerWidget::GetReplyRows() const
{
	return { ReplyRow1.Get(), ReplyRow2.Get(), ReplyRow3.Get() };
}

void UQuitMessengerWidget::ClearReplies()
{
	for (UQuitMessengerReplyWidget* Row : GetReplyRows())
	{
		if (Row)
		{
			Row->ClearReply();
		}
	}
}

void UQuitMessengerWidget::PaintDot(UWidget* Dot, bool bDone) const
{
	UImage* DotImage = Cast<UImage>(Dot);
	if (!DotImage)
	{
		return;
	}

	// 점 모양은 코드가 그린다. WBP에는 Image만 놓으면 된다.
	// 둥근 상자 + Half Height(높이의 반을 반지름으로) = 정사각형이면 동그라미
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.ImageSize = FVector2f(DotSize, DotSize);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;

	// 한 것: 속을 초록으로 채움 / 안 한 것: 속은 투명, 회색 테두리만
	Brush.TintColor = FSlateColor(bDone ? DotDoneColor : FLinearColor::Transparent);
	Brush.OutlineSettings.Color = FSlateColor(DotTodoColor);
	Brush.OutlineSettings.Width = bDone ? 0.f : DotRingWidth;

	DotImage->SetBrush(Brush);
}

void UQuitMessengerWidget::SetBossWarningVisible(bool bVisible)
{
	const bool bChanged = (bVisible != bBossWarningShown);
	bBossWarningShown = bVisible;

	// 숨길 때는 Collapsed: 띠 자리(36)까지 비워서 본문이 위로 붙는다. (Hidden이면 빈 줄이 남는다)
	if (BossWarningBar)
	{
		BossWarningBar->SetVisibility(bVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	// 띠가 처음 뜰 때 위에서 떨어지듯 내려온다.
	if (bChanged && bVisible)
	{
		PlayMotion(BossWarningBar, 0.26f, 0.f, 1.f, FVector2D(0.f, -14.f), 0.f, EQuitMotionEase::OutBack);
	}

	// 띠가 나타나거나 사라지면 대화 칸 높이가 바뀐다. 맨 아래 말풍선이 띠에 밀려 가려지지 않게 다시 맨 아래로 내린다.
	// 바뀔 때만 내린다. 0.1초마다 내리면 위로 올려서 지난 대화를 볼 수가 없다.
	if (bChanged && ChatScroll && !IsDesignTime())
	{
		ChatScroll->ScrollToEnd();
	}
}

int32 UQuitMessengerWidget::GetReplyIndexFromKey(const FKey& Key)
{
	if (Key == EKeys::One || Key == EKeys::NumPadOne)
	{
		return 0;
	}
	if (Key == EKeys::Two || Key == EKeys::NumPadTwo)
	{
		return 1;
	}
	if (Key == EKeys::Three || Key == EKeys::NumPadThree)
	{
		return 2;
	}
	return INDEX_NONE;
}
