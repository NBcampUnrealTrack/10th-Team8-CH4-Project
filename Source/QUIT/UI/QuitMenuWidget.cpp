// QuitMenuWidget.cpp
#include "UI/QuitMenuWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "UI/QuitSettingsWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

void UQuitMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 키보드 포커스를 받을 수 있는 위젯으로 만든다. (WBP Class Defaults의 Is Focusable과 같은 것)
	// 열 때 HUD가 메뉴에 포커스를 줘야 Esc가 여기로 들어온다.
	SetIsFocusable(true);

	if (ContinueButton)
	{
		ContinueButton->OnClicked.AddDynamic(this, &UQuitMenuWidget::HandleContinueClicked);
	}

	// 오른쪽을 띄우는 메뉴 버튼은 지금 꾸며 둔 모양을 "안 고른 모양"으로 기억해 둔다. (고르면 SelectedItemStyle로 바꿨다가 되돌림)
	if (SettingsButton)
	{
		SettingsNormalStyle = SettingsButton->GetStyle();
		SettingsButton->OnClicked.AddDynamic(this, &UQuitMenuWidget::HandleSettingsClicked);
	}
	if (LeaveButton)
	{
		LeaveNormalStyle = LeaveButton->GetStyle();
		LeaveButton->OnClicked.AddDynamic(this, &UQuitMenuWidget::HandleLeaveClicked);
	}
	if (QuitGameButton)
	{
		QuitGameNormalStyle = QuitGameButton->GetStyle();
		QuitGameButton->OnClicked.AddDynamic(this, &UQuitMenuWidget::HandleQuitGameClicked);
	}

	if (ConfirmCancelButton)
	{
		ConfirmCancelButton->OnClicked.AddDynamic(this, &UQuitMenuWidget::HandleConfirmCancelClicked);
	}
	if (ConfirmOkButton)
	{
		ConfirmOkButton->OnClicked.AddDynamic(this, &UQuitMenuWidget::HandleConfirmOkClicked);
	}
}

void UQuitMenuWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: Preview Open이면 Preview Panel을 띄운 모습으로 보여 준다. (게임에는 영향 없음)
		bOpen = bPreviewOpen;
		ShowPanel(PreviewPanel);
		SetVisibility(bPreviewOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		return;
	}

	// 게임: 닫힌 채로 시작한다. 오른쪽(설정 창 · 확인 카드)도 숨긴다.
	if (!bOpen)
	{
		ShowPanel(EQuitMenuPanel::None);
		HideWidget();
	}

	// "지금 방" 칸은 방 정보(SetRoom)가 올 때까지 숨긴다. (WBP에 적어 둔 미리보기 글자가 보이지 않게)
	if (RoomBox && !bHasRoom)
	{
		RoomBox->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UQuitMenuWidget::OpenMenu()
{
	// 이미 열려 있으면 소리 · 움직임은 다시 안 낸다.
	const bool bWasOpen = bOpen;
	if (!bWasOpen)
	{
		PlayUISound(OpenSound);
	}
	bOpen = true;
	ShowPanel(EQuitMenuPanel::None);
	ShowWidget();

	// 닫혀 있다가 열릴 때: 어두운 배경과 함께 밝아지고, 왼쪽 서류철이 왼쪽에서 밀려 들어와 살짝 튕긴다.
	if (!bWasOpen)
	{
		PlayMotion(this, 0.15f, 0.f, 1.f, FVector2D::ZeroVector, 0.f);
		PlayMotion(MenuPanel, 0.24f, 0.f, 1.f, FVector2D(-48.f, 0.f), 0.f, EQuitMotionEase::OutBack);
	}
}

void UQuitMenuWidget::CloseMenu()
{
	// 열려 있을 때만 닫는 소리 (결과 화면 · 로비를 띄울 때 HUD가 닫힌 메뉴를 한 번 더 닫으면 조용히)
	if (bOpen)
	{
		PlayUISound(CloseSound);
	}

	// 먼저 닫힌 상태로 바꾼 뒤 오른쪽을 비운다. (설정 창이 열려 있었으면 볼륨 저장 · 적용 안 한 화면 설정 버리기)
	bOpen = false;
	ShowPanel(EQuitMenuPanel::None);
	HideWidget();
}

void UQuitMenuWidget::SetRoom(const FText& RoomName, int32 PlayerCount, int32 MaxPlayers)
{
	bHasRoom = !RoomName.IsEmpty();
	RoomPlayerCount = PlayerCount;
	RoomMaxPlayers = MaxPlayers;

	if (RoomBox)
	{
		RoomBox->SetVisibility(bHasRoom ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (RoomNameText && bHasRoom)
	{
		RoomNameText->SetText(RoomName);
	}
	RefreshRoomInfo();
}

void UQuitMenuWidget::SetRemainingTime(float RemainingSeconds)
{
	// 시계와 같은 규칙: 0초 밑으로는 안 내려가고, 소수점은 올림 (0.4초 남음 → 00:01)
	const int32 TotalSeconds = FMath::Max(0, FMath::CeilToInt(RemainingSeconds));
	if (TotalSeconds == ShownSeconds)
	{
		return;
	}

	ShownSeconds = TotalSeconds;
	RefreshRoomInfo();
}

void UQuitMenuWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::Visible);
}

FReply UQuitMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 꾹 눌러서 반복으로 들어오는 입력은 무시한다. (한 번 누르면 한 단계만 뒤로)
	if (bOpen && !InKeyEvent.IsRepeat())
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::Escape || (AltKey.IsValid() && Key == AltKey))
		{
			// 오른쪽에 뭐가 떠 있으면 그것만 닫는다. 없으면 메뉴를 닫아 달라고 HUD에 알린다.
			if (CurrentPanel != EQuitMenuPanel::None)
			{
				ShowPanel(EQuitMenuPanel::None);
			}
			else
			{
				OnCloseRequested.Broadcast();
			}
			return FReply::Handled();
		}
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UQuitMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	// 메뉴 바탕 · 어두운 배경 어디를 눌러도 여기서 끝낸다. 클릭이 게임(몸통 박치기)으로 새지 않는다.
	// 메뉴가 화면 전체를 덮어서, 어디를 눌러도 키보드 포커스가 메뉴에 남는다.
	return FReply::Handled();
}

void UQuitMenuWidget::HandleContinueClicked()
{
	OnCloseRequested.Broadcast();
}

void UQuitMenuWidget::HandleSettingsClicked()
{
	TogglePanel(EQuitMenuPanel::Settings);
}

void UQuitMenuWidget::HandleLeaveClicked()
{
	TogglePanel(EQuitMenuPanel::LeaveConfirm);
}

void UQuitMenuWidget::HandleQuitGameClicked()
{
	TogglePanel(EQuitMenuPanel::QuitConfirm);
}

void UQuitMenuWidget::HandleConfirmCancelClicked()
{
	ShowPanel(EQuitMenuPanel::None);
}

void UQuitMenuWidget::HandleConfirmOkClicked()
{
	if (CurrentPanel == EQuitMenuPanel::LeaveConfirm)
	{
		// 메인 메뉴로 가는 건 HUD 매니저가 한다. (메인 메뉴 맵 경로를 HUD 매니저가 들고 있음)
		OnLeaveRequested.Broadcast();
	}
	else if (CurrentPanel == EQuitMenuPanel::QuitConfirm)
	{
		// 게임을 끈다. 접속은 저절로 끊기고, 방장이면 방도 닫힌다.
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}
}

void UQuitMenuWidget::ShowPanel(EQuitMenuPanel Panel)
{
	// 메뉴가 열려 있는 동안 오른쪽이 바뀌면 종이 소리. (메뉴 자체를 열고 닫을 때는 OpenMenu · CloseMenu가 낸다)
	const bool bPanelChanged = bOpen && Panel != CurrentPanel;
	if (bPanelChanged)
	{
		PlayUISound(Panel != EQuitMenuPanel::None ? OpenSound : CloseSound);
	}

	// 설정 창: 닫을 때 볼륨 저장 · 적용 안 한 화면 설정 버리기는 설정 창이 한다.
	if (SettingsWidget)
	{
		if (Panel == EQuitMenuPanel::Settings)
		{
			if (!SettingsWidget->IsOpen())
			{
				SettingsWidget->OpenSettings();
			}
		}
		else
		{
			SettingsWidget->CloseSettings();
		}
	}

	// 확인 카드: 방 나가기 · 게임 종료가 같은 카드를 글자만 바꿔 쓴다.
	const bool bConfirm = (Panel == EQuitMenuPanel::LeaveConfirm || Panel == EQuitMenuPanel::QuitConfirm);
	if (ConfirmCard)
	{
		ConfirmCard->SetVisibility(bConfirm ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (bConfirm)
	{
		const bool bLeave = (Panel == EQuitMenuPanel::LeaveConfirm);
		if (ConfirmTitleText)
		{
			ConfirmTitleText->SetText(bLeave ? LeaveConfirmTitle : QuitConfirmTitle);
		}
		if (ConfirmBodyText)
		{
			ConfirmBodyText->SetText(bLeave ? LeaveConfirmBody : QuitConfirmBody);
		}
		if (ConfirmOkText)
		{
			ConfirmOkText->SetText(bLeave ? LeaveConfirmButtonText : QuitConfirmButtonText);
		}

		// 방장이 나가면 방(리슨 서버)이 닫혀서 다른 사람도 모두 나가진다. → 방장이 방 나가기를 누를 때만 경고
		if (ConfirmWarning)
		{
			ConfirmWarning->SetVisibility(bLeave && IsHost() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		}
	}

	// 지금 띄운 것의 메뉴 버튼만 고른 모양으로
	SetItemSelected(SettingsButton, SettingsNormalStyle, Panel == EQuitMenuPanel::Settings);
	SetItemSelected(LeaveButton, LeaveNormalStyle, Panel == EQuitMenuPanel::LeaveConfirm);
	SetItemSelected(QuitGameButton, QuitGameNormalStyle, Panel == EQuitMenuPanel::QuitConfirm);

	// 오른쪽 신청서(설정 창 · 확인 카드)가 새로 열리면 오른쪽에서 밀려 들어온다. 닫을 때는 바로 사라진다.
	if (bPanelChanged)
	{
		if (Panel == EQuitMenuPanel::Settings)
		{
			PlayMotion(SettingsWidget, 0.2f, 0.f, 1.f, FVector2D(56.f, 0.f), 0.f);
		}
		else if (bConfirm)
		{
			PlayMotion(ConfirmCard, 0.22f, 0.f, 1.f, FVector2D(56.f, 0.f), 0.f, EQuitMotionEase::OutBack);
		}
	}

	CurrentPanel = Panel;

	// 누른 버튼이 숨으면(확인 카드의 취소 등) 키보드 포커스가 갈 곳을 잃는다. 메뉴로 다시 가져와서 Esc가 계속 먹게 한다.
	if (bOpen && !IsDesignTime())
	{
		SetFocus();
	}
}

void UQuitMenuWidget::TogglePanel(EQuitMenuPanel Panel)
{
	ShowPanel(CurrentPanel == Panel ? EQuitMenuPanel::None : Panel);
}

void UQuitMenuWidget::SetItemSelected(UButton* Button, const FButtonStyle& NormalStyle, bool bSelected)
{
	if (!Button || !bSwapSelectedStyle)
	{
		return;
	}

	// 디자이너에서는 안 고른 모양을 기억해 두지 못한다(NativeOnInitialized가 게임에서만 불림). 그래서 고른 버튼만 바꾼다.
	if (bSelected)
	{
		Button->SetStyle(SelectedItemStyle);
	}
	else if (!IsDesignTime())
	{
		Button->SetStyle(NormalStyle);
	}
}

void UQuitMenuWidget::RefreshRoomInfo()
{
	if (!RoomInfoText || !bHasRoom)
	{
		return;
	}

	const int32 TotalSeconds = FMath::Max(0, ShownSeconds);
	const FString TimeString = FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60);
	RoomInfoText->SetText(FText::Format(RoomInfoFormat, RoomPlayerCount, RoomMaxPlayers, FText::FromString(TimeString)));
}

bool UQuitMenuWidget::IsHost() const
{
	if (IsDesignTime())
	{
		return bPreviewHost;
	}

	// 방장 = 방을 연 컴퓨터 = 리슨 서버
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() == NM_ListenServer;
}
