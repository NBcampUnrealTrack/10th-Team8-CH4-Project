// QuitLobbyWidget.cpp
#include "UI/QuitLobbyWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "UI/QuitNameplateWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"              // EKeys::Enter
#include "TimerManager.h"                // 보내고 조금 뒤에 칸을 한 번 더 비우려고

namespace
{
	// 보내고 이만큼(초) 뒤에 칸을 한 번 더 본다. 한글 조합 중이던 마지막 글자가 늦게 들어와도 지운다.
	constexpr float ChatLeftoverCheckSeconds = 0.15f;
}

void UQuitLobbyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 16:10처럼 폭이 좁은 화면에서 양옆이 잘리지 않게 1920 × 1080 화면을 맞춰 줄인다.
	bFitDesignBox = true;

	if (ReadyButton)
	{
		ReadyButton->OnClicked.AddDynamic(this, &UQuitLobbyWidget::HandleReadyClicked);
	}
	if (LeaveButton)
	{
		LeaveButton->OnClicked.AddDynamic(this, &UQuitLobbyWidget::HandleLeaveClicked);
	}

	// 채팅 칸: Enter를 치면 HandleChatCommitted가 불린다.
	// 내 채팅 연결(채팅 컴포넌트)이 복제돼 오기 전에는 보내도 갈 곳이 없어서 꺼 둔다. 오면 HUD가 SetChatEnabled(true)로 켠다.
	if (ChatInput)
	{
		ChatInput->OnTextCommitted.AddDynamic(this, &UQuitLobbyWidget::HandleChatCommitted);
		ChatInput->SetIsEnabled(false);
	}

	// UI Only 모드에서 키보드 포커스를 받을 수 있게 한다. (HUD가 로비를 띄울 때 여기로 포커스를 준다)
	SetIsFocusable(true);

	// 게임에서는 숨긴 채로 시작한다. 경기 시작 전(대기 시간)이면 HUD가 띄운다.
	HideLobby();
}

void UQuitLobbyWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너에서만: Preview Open이면 시안의 4명으로 채워서 보여 준다.
	if (!IsDesignTime())
	{
		return;
	}

	SetVisibility(bPreviewOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bPreviewOpen)
	{
		return;
	}

	SetLobby(MakePreviewLobby(PreviewPlayerCount, bPreviewMeReady));

	// 로비 소식 미리보기 (디자이너가 다시 그릴 때마다 불려서 먼저 비운다)
	ClearNotices();
	AddNotice(FText::FromString(TEXT("TIL장인의 방에 들어왔어요 · 모두 준비하면 바로 시작해요")));
	AddNotice(FText::FromString(TEXT("깃충돌러 님이 들어왔어요 · 2 / 4")));
	AddNotice(FText::FromString(TEXT("깃충돌러 님이 준비했어요")));
	AddNotice(FText::FromString(TEXT("새벽코딩 님이 들어왔어요 · 3 / 4")));
	AddChat(FText::FromString(TEXT("깃충돌러")), FText::FromString(TEXT("다들 준비 눌러 주세요")), FLinearColor(FColor(232, 116, 42)), false);
	AddChat(FText::FromString(TEXT("TIL장인")), FText::FromString(TEXT("ㄱㄱ 오늘은 꼭 퇴사한다")), FLinearColor(FColor(61, 123, 240)), true);
}

void UQuitLobbyWidget::SetLobby(const FQuitLobbyInfo& Info)
{
	// 들어온 사람 · 준비한 사람 수, 그리고 "나"
	const int32 PlayerCount = Info.Players.Num();
	int32 ReadyCount = 0;
	const FQuitLobbyPlayer* Me = nullptr;
	for (const FQuitLobbyPlayer& Player : Info.Players)
	{
		ReadyCount += Player.bReady ? 1 : 0;
		if (Player.bIsMe)
		{
			Me = &Player;
		}
	}

	// 위: 방 이름 · 인원
	if (RoomNameText && !Info.RoomName.IsEmpty())
	{
		RoomNameText->SetText(Info.RoomName);
	}
	if (PlayerCountText)
	{
		PlayerCountText->SetText(FText::Format(PlayerCountFormat, PlayerCount, Info.MaxPlayers));
	}

	// 카드: 왼쪽부터 1번 자리. 그 자리에 사람이 없으면 빈 자리.
	// 최대 인원보다 많이 놓인 카드는 숨긴다.
	const TArray<UQuitLobbyCardWidget*> Cards = GetCards();
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		const int32 SeatNumber = Index + 1;
		const FQuitLobbyPlayer* Found = Info.Players.FindByPredicate([SeatNumber](const FQuitLobbyPlayer& Player)
		{
			return Player.SeatNumber == SeatNumber;
		});

		if (Found)
		{
			Cards[Index]->SetPlayer(*Found);
		}
		else
		{
			Cards[Index]->SetEmpty(SeatNumber);
		}
		Cards[Index]->SetVisibility(Index < Info.MaxPlayers ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	// 내 사원증: 닉네임 · 머리 위 명찰 미리보기 (아직 내 정보가 안 왔으면 WBP 글자 그대로)
	if (Me)
	{
		if (MyNameText)
		{
			MyNameText->SetText(Me->PlayerName);
		}
		if (NameplatePreview)
		{
			NameplatePreview->SetPlayerInfo(Me->PlayerName, Me->SeatColor);
		}
	}

	// 준비 버튼: 아직이면 "준비"(파랑), 준비했으면 "준비 취소"(흰색)
	const bool bMeReady = Me && Me->bReady;
	if (ReadyButtonText)
	{
		ReadyButtonText->SetText(bMeReady ? UnreadyLabel : ReadyLabel);
		ReadyButtonText->SetColorAndOpacity(FSlateColor(bMeReady ? UnreadyTextColor : ReadyTextColor));
	}
	if (ReadyButton && bSwapReadyButtonStyle)
	{
		ReadyButton->SetStyle(bMeReady ? UnreadyButtonStyle : ReadyButtonStyle);
	}
	if (ReadyHintText)
	{
		ReadyHintText->SetText(FText::Format(ReadyHintFormat, ReadyCount, PlayerCount));
	}
}

void UQuitLobbyWidget::AddNotice(const FText& Message)
{
	if (!NoticeBox || !WidgetTree || Message.IsEmpty())
	{
		return;
	}

	// 소식 한 줄 = 글자 하나. 따로 WBP를 만들지 않고 여기서 만든다.
	UTextBlock* Line = MakeLineText(Message, NoticeColor, true);
	if (!Line)
	{
		return;
	}
	AddLine(Line, false);

	PlayUISound(NoticeSound);
}

void UQuitLobbyWidget::AddChat(const FText& PlayerName, const FText& Message, FLinearColor NameColor, bool bIsMe)
{
	if (!NoticeBox || !WidgetTree || Message.IsEmpty())
	{
		return;
	}

	// 채팅 한 줄 = [이름(자리 색)] [글]을 가로로. 글이 길면 이름 오른쪽에서 줄이 바뀐다.
	UHorizontalBox* Line = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* NameText = MakeLineText(PlayerName, NameColor, false);
	UTextBlock* MessageText = MakeLineText(Message, ChatTextColor, true);
	if (!Line || !NameText || !MessageText)
	{
		return;
	}

	if (UHorizontalBoxSlot* NameSlot = Line->AddChildToHorizontalBox(NameText))
	{
		NameSlot->SetVerticalAlignment(VAlign_Top);
	}
	if (UHorizontalBoxSlot* MessageSlot = Line->AddChildToHorizontalBox(MessageText))
	{
		// 글은 남은 폭을 다 쓴다. (Fill) 그래야 그 폭에서 줄이 바뀐다.
		MessageSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		MessageSlot->SetPadding(FMargin(ChatNameGap, 0.f, 0.f, 0.f));
		MessageSlot->SetVerticalAlignment(VAlign_Top);
	}

	// 내가 보낸 글은 맨 아래로 내린다. 다른 사람 글은 지난 글을 보려고 위로 올려 둔 중이면 그대로 둔다.
	AddLine(Line, bIsMe);

	// 다른 사람 글만 소리. (내 글은 내가 친 거라 안 낸다)
	if (!bIsMe)
	{
		PlayUISound(NoticeSound);
	}
}

void UQuitLobbyWidget::SetChatEnabled(bool bEnabled)
{
	if (!ChatInput)
	{
		return;
	}

	ChatInput->SetIsEnabled(bEnabled);

	// 끌 때는 치던 글도 비운다. (경기가 시작돼서 로비가 닫힐 때 · 다음에 로비가 다시 뜰 때 남아 있지 않게)
	if (!bEnabled)
	{
		ChatInput->SetText(FText::GetEmpty());
	}
}

void UQuitLobbyWidget::SetChatShown(bool bShown)
{
	// 숨기면 자리도 차지하지 않아서(Collapsed) 소식 칸이 원래처럼 아래까지 쓴다.
	if (ChatInput)
	{
		ChatInput->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

UTextBlock* UQuitLobbyWidget::MakeLineText(const FText& Text, const FLinearColor& Color, bool bWrap)
{
	UTextBlock* Line = WidgetTree ? WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass()) : nullptr;
	if (!Line)
	{
		return nullptr;
	}

	Line->SetText(Text);
	Line->SetColorAndOpacity(FSlateColor(Color));
	if (NoticeFont.HasValidFont())
	{
		Line->SetFont(NoticeFont);
	}
	Line->SetAutoWrapText(bWrap);
	return Line;
}

void UQuitLobbyWidget::AddLine(UWidget* Line, bool bScrollToEnd)
{
	// 붙이기 전에 맨 아래를 보고 있었는지 본다. 위로 올려서 지난 글을 읽는 중이면 새 줄이 와도 끌어내리지 않는다.
	// (줄이 적어서 스크롤할 게 없으면 끝 위치가 0이라 "맨 아래를 보는 중"이 된다)
	const bool bWasAtEnd = NoticeScroll && NoticeScroll->GetScrollOffset() >= NoticeScroll->GetScrollOffsetOfEnd() - 1.f;

	// 첫 줄이 아니면 위쪽에 간격
	UPanelSlot* PanelSlot = NoticeBox->AddChild(Line);
	if (UVerticalBoxSlot* BoxSlot = Cast<UVerticalBoxSlot>(PanelSlot))
	{
		BoxSlot->SetPadding(FMargin(0.f, NoticeBox->GetChildrenCount() > 1 ? NoticeGap : 0.f, 0.f, 0.f));
		BoxSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	// 너무 많아지면 오래된 줄(맨 위)부터 지운다. 새 첫 줄은 위쪽 간격을 없앤다.
	// 스크롤 칸이 있으면 넘쳐도 스크롤해서 보니까 넉넉히(MaxScrollLines), 없으면 종이 칸에 들어가는 만큼만(MaxNotices)
	const int32 MaxLines = NoticeScroll ? MaxScrollLines : MaxNotices;
	while (NoticeBox->GetChildrenCount() > MaxLines)
	{
		NoticeBox->RemoveChildAt(0);

		UWidget* First = NoticeBox->GetChildAt(0);
		if (UVerticalBoxSlot* FirstSlot = First ? Cast<UVerticalBoxSlot>(First->Slot) : nullptr)
		{
			FirstSlot->SetPadding(FMargin(0.f));
		}
	}

	// 새 줄은 왼쪽에서 살짝 밀려 들어온다.
	PlayMotion(Line, 0.22f, 0.f, 1.f, FVector2D(-20.f, 0.f), 0.f);

	// 새 줄이 보이게 맨 아래로 내린다.
	// 지금 바로 내리는 게 아니라 "다음에 그릴 때 끝으로" 표시만 해 둔다. 그래서 새 줄이 늘린 높이까지 정확히 내려간다. (메신저 창과 같은 방법)
	if (NoticeScroll && (bScrollToEnd || bWasAtEnd))
	{
		NoticeScroll->ScrollToEnd();
	}
}

void UQuitLobbyWidget::ClearNotices()
{
	if (NoticeBox)
	{
		NoticeBox->ClearChildren();
	}
}

void UQuitLobbyWidget::ShowLobby()
{
	const bool bWasShown = IsShown();

	// Visible: 화면 전체를 덮는 바탕이 클릭을 막아서, 로비 뒤의 다른 칸이 눌리지 않는다.
	SetVisibility(ESlateVisibility::Visible);

	// 처음 뜰 때만: 화면이 밝아지고, 사원증 카드가 왼쪽부터 차례로 줄에 걸리며 내려온다.
	// 카드 투명도는 빈 자리 표시에 쓰여서 건드리지 않고 자리만 움직인다.
	if (!bWasShown)
	{
		PlayMotion(this, 0.25f, 0.f, 1.f, FVector2D::ZeroVector, 0.f);
		if (CardRow)
		{
			for (int32 Index = 0; Index < CardRow->GetChildrenCount(); ++Index)
			{
				PlayMotion(CardRow->GetChildAt(Index), 0.42f, 0.08f + 0.07f * Index, 1.f, FVector2D(0.f, -64.f), -1.f,
					EQuitMotionEase::OutBack);
			}
		}
	}
}

void UQuitLobbyWidget::HideLobby()
{
	// 숨기면서 움직이던 카드 · 소식도 원래 모습으로 돌려놓는다.
	HideWidget();
}

bool UQuitLobbyWidget::IsShown() const
{
	return GetVisibility() == ESlateVisibility::Visible;
}

FQuitLobbyInfo UQuitLobbyWidget::MakePreviewLobby(int32 PlayerCount, bool bMeReady)
{
	// 시안의 4명과 자리 색
	static const TCHAR* Names[] = { TEXT("TIL장인"), TEXT("깃충돌러"), TEXT("새벽코딩"), TEXT("에러해결사") };
	static const FColor Colors[] = { FColor(61, 123, 240), FColor(232, 116, 42), FColor(154, 99, 240), FColor(31, 168, 152) };

	FQuitLobbyInfo Info;
	Info.RoomName = FText::FromString(TEXT("TIL장인의 방"));
	Info.MaxPlayers = 4;

	const int32 Count = FMath::Clamp(PlayerCount, 1, 4);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FQuitLobbyPlayer Player;
		Player.PlayerName = FText::FromString(Names[Index]);
		Player.SeatNumber = Index + 1;
		Player.SeatColor = FLinearColor(Colors[Index]);
		Player.bIsMe = (Index == 0);
		Player.bIsHost = (Index == 0);
		Player.bReady = (Index == 0) ? bMeReady : (Index < 3);   // 2 · 3번 자리는 준비 완료, 4번 자리는 대기 중
		Info.Players.Add(Player);
	}
	return Info;
}

void UQuitLobbyWidget::HandleReadyClicked()
{
	// 눌렸다고 알리기만 한다. 서버에 준비 값을 보내는 건 HUD 매니저(AQuitHUD::HandleLobbyReadyClicked)가 한다.
	// (위젯은 받은 값만 그리고 게임 쪽 호출은 HUD에 모은다. 여기서도 보내면 요청이 두 번 간다)
	OnReadyClicked.Broadcast();
}

void UQuitLobbyWidget::HandleLeaveClicked()
{
	OnLeaveClicked.Broadcast();
}

void UQuitLobbyWidget::HandleChatCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	// Enter로 보낼 때만. 다른 곳을 눌러서 칸을 떠날 때 · Esc도 이 알림이 와서 거른다.
	if (CommitMethod != ETextCommit::OnEnter || !ChatInput)
	{
		return;
	}

	// 보내는 건 HUD가 한다. (위젯은 알리기만. 준비 버튼과 같은 규칙) 화면에는 서버가 돌려보낼 때 붙는다.
	const FString Message = Text.ToString().TrimStartAndEnd();
	if (!Message.IsEmpty())
	{
		LastSentChat = Message;
		OnChatSubmitted.Broadcast(Message);
	}
	ChatInput->SetText(FText::GetEmpty());

	// 한글을 치다가(글자 조합 중) Enter를 치면, 조합 중이던 마지막 글자가 방금 비운 칸에 다시 들어올 때가 있다.
	// 그래서 다음 프레임 · 조금 뒤에 한 번씩 더 보고 지운다. 이때 키보드도 채팅 칸에 다시 둔다. → 이어서 바로 칠 수 있다.
	// (WBP에서 Clear Keyboard Focus on Commit이 켜져 있으면 Enter마다 키보드가 칸에서 빠지는데, 그래도 돌아온다)
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.SetTimerForNextTick(this, &UQuitLobbyWidget::FinishChatCommit);

		FTimerHandle LeftoverTimer;
		TimerManager.SetTimer(LeftoverTimer, this, &UQuitLobbyWidget::FinishChatCommit, ChatLeftoverCheckSeconds, false);
	}
}

void UQuitLobbyWidget::FinishChatCommit()
{
	if (!ChatInput || !IsShown())
	{
		return;
	}

	// 칸에 남은 글이 방금 보낸 글의 끝 한두 글자면 조합 찌꺼기라서 지운다. (그새 새로 친 글은 보통 끝 글자와 달라서 남는다)
	const FString Leftover = ChatInput->GetText().ToString();
	if (!Leftover.IsEmpty() && Leftover.Len() <= 2 && LastSentChat.EndsWith(Leftover, ESearchCase::CaseSensitive))
	{
		ChatInput->SetText(FText::GetEmpty());
	}

	if (ChatInput->GetIsEnabled() && !IsChatFocused())
	{
		ChatInput->SetKeyboardFocus();
	}
}

bool UQuitLobbyWidget::IsChatFocused() const
{
	// 키보드는 Text Box 안의 글자 칸이 받는다. 그래서 안쪽(자식)에 있는지도 같이 본다.
	return ChatInput && (ChatInput->HasKeyboardFocus() || ChatInput->HasFocusedDescendants());
}

FReply UQuitLobbyWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Enter: 채팅 칸에 키보드가 없으면 채팅 칸으로 옮긴다.
	// Preview = 자식보다 먼저 받는다. 준비 버튼을 클릭해서 키보드가 버튼에 있어도, Enter가 버튼을 또 누르기 전에 여기서 가로챈다.
	// 채팅 칸에 키보드가 있으면 그대로 넘겨서 칸이 보낸다. (HandleChatCommitted)
	if (InKeyEvent.GetKey() == EKeys::Enter && !InKeyEvent.IsRepeat() && IsShown()
		&& ChatInput && ChatInput->GetIsEnabled() && !IsChatFocused())
	{
		ChatInput->SetKeyboardFocus();
		return FReply::Handled();
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply UQuitLobbyWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	// 버튼 · 채팅 칸이 아닌 빈 곳을 눌러도 여기서 끝낸다. 클릭이 로비 뒤 게임 화면으로 새지 않아서 키보드가 로비에 남는다.
	// → 그다음 Enter도 로비가 받아서 채팅 칸을 열 수 있다. (메신저 창과 같은 방법)
	return FReply::Handled();
}

TArray<UQuitLobbyCardWidget*> UQuitLobbyWidget::GetCards() const
{
	TArray<UQuitLobbyCardWidget*> Cards;
	if (CardRow)
	{
		for (UWidget* Child : CardRow->GetAllChildren())
		{
			if (UQuitLobbyCardWidget* Card = Cast<UQuitLobbyCardWidget>(Child))
			{
				Cards.Add(Card);
			}
		}
	}
	return Cards;
}
