// QuitLobbyWidget.cpp
#include "UI/QuitLobbyWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "UI/QuitNameplateWidget.h"

#include "FrameWork/QTPlayerState.h"
#include "GameFramework/PlayerController.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"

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
	UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (!Line)
	{
		return;
	}
	Line->SetText(Message);
	Line->SetColorAndOpacity(FSlateColor(NoticeColor));
	if (NoticeFont.HasValidFont())
	{
		Line->SetFont(NoticeFont);
	}
	Line->SetAutoWrapText(true);

	// 첫 줄이 아니면 위쪽에 간격
	UPanelSlot* PanelSlot = NoticeBox->AddChild(Line);
	if (UVerticalBoxSlot* BoxSlot = Cast<UVerticalBoxSlot>(PanelSlot))
	{
		BoxSlot->SetPadding(FMargin(0.f, NoticeBox->GetChildrenCount() > 1 ? NoticeGap : 0.f, 0.f, 0.f));
		BoxSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	// 너무 많아지면 오래된 줄(맨 위)부터 지운다. 새 첫 줄은 위쪽 간격을 없앤다.
	while (NoticeBox->GetChildrenCount() > MaxNotices)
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

	PlayUISound(NoticeSound);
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
	UE_LOG(LogTemp, Warning, TEXT("!! 로비 준비 버튼 클릭"));

	APlayerController* owner_controller = GetOwningPlayer();
	AQTPlayerState* player_state = IsValid(owner_controller) ? owner_controller->GetPlayerState<AQTPlayerState>() : nullptr;
	if (!IsValid(player_state))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 로비 준비 요청 실패: 위젯의 Owning Player 또는 QTPlayerState가 없습니다."));
		return;
	}

	const bool new_ready = !player_state->is_ready();
	UE_LOG(LogTemp, Warning, TEXT("!! 로비 준비 요청. PlayerId: %d / 요청: %s"),
		player_state->GetPlayerId(), new_ready ? TEXT("true") : TEXT("false"));

	player_state->server_set_ready(new_ready);
	OnReadyClicked.Broadcast();
}


void UQuitLobbyWidget::HandleLeaveClicked()
{
	OnLeaveClicked.Broadcast();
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
