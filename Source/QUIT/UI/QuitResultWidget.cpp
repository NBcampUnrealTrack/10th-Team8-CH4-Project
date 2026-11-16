// QuitResultWidget.cpp
#include "UI/QuitResultWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "Animation/WidgetAnimation.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/DynamicEntryBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void UQuitResultWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// HUD가 결과 화면을 띄울 때 여기로 키보드 포커스를 준다. 포커스를 받을 수 있어야 "Non-Focusable widget" 에러가 안 난다.
	SetIsFocusable(true);

	// 16:10처럼 폭이 좁은 화면에서 양옆이 잘리지 않게 1920 × 1080 화면을 맞춰 줄인다.
	bFitDesignBox = true;

	// WBP에 적어 둔 방 이름("8조 야근방")을 기억해 둔다. 방 이름을 안 넘기면 이걸 보여 준다.
	if (RoomNameText)
	{
		DefaultRoomName = RoomNameText->GetText();
	}

	// 버튼이 눌리면 HandleLeaveClicked · HandleLobbyClicked가 불리게 연결한다.
	if (LeaveButton)
	{
		LeaveButton->OnClicked.AddDynamic(this, &UQuitResultWidget::HandleLeaveClicked);
	}
	if (LobbyButton)
	{
		LobbyButton->OnClicked.AddDynamic(this, &UQuitResultWidget::HandleLobbyClicked);
	}
}

void UQuitResultWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 시안과 같은 미리보기 결과(4명)를 깔아서 비교해 본다. Preview Open을 끄면 숨긴다.
		if (bPreviewOpen)
		{
			ApplyResult(MakePreviewResult(bPreviewTimeUp));
			SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	// 게임: 처음엔 닫힌 채로 시작한다.
	if (!bShown)
	{
		HideWidget();
	}
}

void UQuitResultWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	RefreshReturnText();
}

void UQuitResultWidget::ShowResult(const FQuitResultInfo& Info)
{
	// 움직이던 중에 다시 불리면 먼저 원래 모습으로 돌려놓는다. (줄마다 투명도가 새 결과로 바뀌니까 그 뒤에 다시 움직인다)
	FinishAllMotions();
	ApplyResult(Info);

	// 로비로 돌아가는 "시각"을 기억해 두고, Tick마다 남은 초를 새로 계산한다.
	// (남은 초를 빼 나가면 숨어 있는 동안 Tick이 멈춰서 숫자가 어긋난다. 포스트잇 카운트다운과 같은 방식)
	const UWorld* World = GetWorld();
	ReturnAtTime = (World && Info.ReturnSeconds > 0.f) ? World->GetTimeSeconds() + Info.ReturnSeconds : 0.0;

	bShown = true;
	ShowWidget();
	PlayUISound(ShowSound);

	// 등장: 화면이 밝아지고 → 카드 · 순위표가 차례로 올라오고 → 순위 줄이 한 줄씩 → 아래 줄 · 색종이
	PlayMotion(this, 0.25f, 0.f, 1.f, FVector2D::ZeroVector, 0.f);
	PlayMotion(Card, 0.36f, 0.08f, 1.f, FVector2D(0.f, 56.f), 0.f);
	PlayMotion(RankPanel, 0.36f, 0.16f, 1.f, FVector2D(0.f, 56.f), 0.f);
	if (RankList)
	{
		int32 RowIndex = 0;
		for (UUserWidget* Row : RankList->GetAllEntries())
		{
			PlayMotion(Row, 0.26f, 0.3f + 0.06f * RowIndex, 1.f, FVector2D(36.f, 0.f), 0.f);
			++RowIndex;
		}
	}
	PlayMotion(BottomBar, 0.3f, 0.4f, 1.f, FVector2D(0.f, 24.f), 0.f);
	PlayMotion(Confetti, 0.7f, 0.1f, 1.f, FVector2D(0.f, -48.f), 0.f);

	// 퇴사 성공이면 도장이 쾅 찍힌다.
	bStampLanding = false;
	if (Info.bSomeoneQuit && Info.Entries.Num() > 0)
	{
		if (StampIn)
		{
			// WBP에 StampIn 애니메이션을 만들어 뒀으면 그걸 쓰고 소리는 바로 낸다.
			PlayAnimation(StampIn);
			PlayUISound(StampSound);
		}
		else
		{
			// 카드가 다 올라온 뒤, 도장이 크게 들렸다가 카드 위로 쾅. 닿는 순간 소리는 OnMotionFinished에서 낸다.
			bStampLanding = true;
			PlayMotion(Stamp, 0.16f, 0.55f, 2.6f, FVector2D::ZeroVector, 0.f, EQuitMotionEase::In);
		}
	}
}

void UQuitResultWidget::OnMotionFinished(UWidget* Target)
{
	Super::OnMotionFinished(Target);

	if (Target != Stamp || !bStampLanding)
	{
		return;
	}

	// 한 번만: 아래 PlayMotion이 끝날 때 다시 불려도 소리가 또 나지 않게 먼저 끈다.
	bStampLanding = false;
	PlayUISound(StampSound);

	// 찍힌 반동으로 도장이 살짝 커졌다 돌아오고, 카드는 눌린 듯 아래로 조금 밀렸다가 제자리로
	PlayMotion(Stamp, 0.14f, 0.f, 1.08f, FVector2D::ZeroVector, -1.f);
	PlayMotion(Card, 0.16f, 0.f, 1.f, FVector2D(0.f, 6.f), -1.f);
}

void UQuitResultWidget::HideResult()
{
	bShown = false;
	bStampLanding = false;
	ReturnAtTime = 0.0;
	HideWidget();
}

bool UQuitResultWidget::IsShown() const
{
	return bShown;
}

void UQuitResultWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::Visible);
}

void UQuitResultWidget::ApplyResult(const FQuitResultInfo& Info)
{
	// 1등(맨 앞)이 왼쪽 사원증 카드에 나온다. 퇴사 성공 화면은 1등이 있을 때만 보여 준다.
	const FQuitResultEntry* First = Info.Entries.Num() > 0 ? &Info.Entries[0] : nullptr;
	const bool bQuitEnd = Info.bSomeoneQuit && First != nullptr;

	// 위 왼쪽: 제목 + 아래 줄. 퇴사 성공이면 "TIL장인 + 님이 가장 먼저 …", 시간 종료면 이름을 숨기고 한 줄만.
	if (TitleText)
	{
		TitleText->SetText(bQuitEnd ? QuitTitle : TimeUpTitle);
	}
	if (WinnerNameText)
	{
		WinnerNameText->SetText(First ? First->PlayerName : FText::GetEmpty());
		WinnerNameText->SetVisibility(bQuitEnd ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (SubtitleText)
	{
		SubtitleText->SetText(bQuitEnd ? QuitSubtitle : TimeUpSubtitle);
	}

	// 위 오른쪽: 방 이름 · 경기 시간. 방 이름이 없으면 WBP에 적어 둔 글자를 그대로 둔다.
	if (RoomNameText)
	{
		const FText& RoomName = Info.RoomName.IsEmpty() ? DefaultRoomName : Info.RoomName;
		if (!RoomName.IsEmpty())
		{
			RoomNameText->SetText(RoomName);
		}
	}
	if (MatchTimeText)
	{
		MatchTimeText->SetText(FormatClock(Info.MatchSeconds));
	}
	if (TotalTimeText)
	{
		TotalTimeText->SetText(FText::Format(TotalTimeFormat, FormatClock(Info.TotalSeconds)));
	}

	// 왼쪽: 1등 사원증 카드
	if (First)
	{
		if (CardHeader)
		{
			// 머리띠 모양(위쪽만 둥근 모서리)은 WBP 브러시 그대로, 색만 자리 색으로 바꾼다.
			CardHeader->SetBrushColor(First->SeatColor);
		}
		if (CardSeatText)
		{
			// 결과가 나온 뒤 방을 나간 사람은 자리를 몰라서 "N번 자리" 대신 "출장 중"
			CardSeatText->SetText((First->bLeft || First->SeatNumber <= 0)
				? LeftSeatText
				: FText::Format(SeatFormat, FText::AsNumber(First->SeatNumber)));
		}
		if (CardNameText)
		{
			CardNameText->SetText(First->PlayerName);
		}
		if (CardRankText)
		{
			CardRankText->SetText(FText::Format(RankFormat, FText::AsNumber(First->Rank)));
		}
		if (CardAngerText)
		{
			CardAngerText->SetText(FText::Format(AngerFormat, FText::AsNumber(First->Anger)));
		}
		if (CardMissionText)
		{
			CardMissionText->SetText(First->MissionCount >= 0
				? FText::Format(MissionFormat, FText::AsNumber(First->MissionCount))
				: UnknownCountText);
		}
		if (CardBodySlamText)
		{
			CardBodySlamText->SetText(First->BodySlamCount >= 0
				? FText::Format(BodySlamFormat, FText::AsNumber(First->BodySlamCount))
				: UnknownCountText);
		}
		SetShown(CardMeBadge, First->bIsMe);
	}
	if (CardQuitTimeText)
	{
		CardQuitTimeText->SetText(FText::Format(QuitTimeFormat, FormatClock(Info.MatchSeconds)));
	}

	// 퇴사 시각 줄과 도장은 누가 퇴사했을 때만
	SetShown(CardQuitTimeRow, bQuitEnd);
	SetShown(Stamp, bQuitEnd);

	// 오른쪽: 순위표. 줄 위젯은 버리지 않고 다음에 다시 쓴다. (Reset → CreateEntry)
	if (RankList)
	{
		RankList->Reset();
		for (int32 Index = 0; Index < Info.Entries.Num(); ++Index)
		{
			if (UQuitResultRowWidget* Row = RankList->CreateEntry<UQuitResultRowWidget>())
			{
				Row->SetEntry(Info.Entries[Index], Index == Info.Entries.Num() - 1);
			}
		}
	}

	// 아래: "10초 뒤 다 같이 로비로 돌아가요" (남은 초가 0이면 줄째 숨김)
	SetShown(ReturnNotice, Info.ReturnSeconds > 0.f);
	ShownReturnSeconds = FMath::Max(0, FMath::CeilToInt32(Info.ReturnSeconds));
	if (ReturnText)
	{
		ReturnText->SetText(FText::Format(ReturnFormat, FText::AsNumber(ShownReturnSeconds)));
	}
}

void UQuitResultWidget::RefreshReturnText()
{
	const UWorld* World = GetWorld();
	if (!bShown || ReturnAtTime <= 0.0 || !World || !ReturnText)
	{
		return;
	}

	// 남은 초 = 돌아가는 시각 - 지금. 0에서 멈춘다. (실제 이동은 서버가 하니까 화면은 그대로 둔다)
	const int32 Seconds = FMath::Max(0, FMath::CeilToInt32(ReturnAtTime - World->GetTimeSeconds()));
	if (Seconds != ShownReturnSeconds)
	{
		ShownReturnSeconds = Seconds;
		ReturnText->SetText(FText::Format(ReturnFormat, FText::AsNumber(Seconds)));
	}
}

FText UQuitResultWidget::FormatClock(float Seconds)
{
	// 550초 → "09:10"
	const int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt32(Seconds));
	return FText::FromString(FString::Printf(TEXT("%02d:%02d"), TotalSeconds / 60, TotalSeconds % 60));
}

void UQuitResultWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UQuitResultWidget::HandleLeaveClicked()
{
	OnLeaveClicked.Broadcast();
}

void UQuitResultWidget::HandleLobbyClicked()
{
	OnLobbyClicked.Broadcast();
}

FQuitResultInfo UQuitResultWidget::MakePreviewResult(bool bTimeUp)
{
	// 자리 색: 1번 파랑 #3D7BF0 · 2번 주황 #E8742A · 3번 보라 #9A63F0 · 4번 청록 #1FA898 (BP_QuitHUD의 Seat Colors와 같다)
	const FLinearColor Blue = FLinearColor(FColor(61, 123, 240));
	const FLinearColor Orange = FLinearColor(FColor(232, 116, 42));
	const FLinearColor Purple = FLinearColor(FColor(154, 99, 240));
	const FLinearColor Teal = FLinearColor(FColor(31, 168, 152));

	auto MakeEntry = [](const TCHAR* Name, int32 Seat, const FLinearColor& Color, bool bMe,
		int32 Anger, int32 Missions, int32 BodySlams, int32 Nags)
	{
		FQuitResultEntry Entry;
		Entry.PlayerName = FText::FromString(Name);
		Entry.SeatNumber = Seat;
		Entry.SeatColor = Color;
		Entry.bIsMe = bMe;
		Entry.Anger = Anger;
		Entry.MissionCount = Missions;
		Entry.BodySlamCount = BodySlams;
		Entry.NagCount = Nags;
		return Entry;
	};

	FQuitResultInfo Info;
	Info.bSomeoneQuit = !bTimeUp;
	Info.TotalSeconds = 720.f;
	Info.ReturnSeconds = 10.f;

	if (bTimeUp)
	{
		// 아무도 퇴사 못 하고 12:00에 끝남. 순위는 분노 게이지가 높은 순서
		Info.MatchSeconds = 720.f;
		Info.Entries.Add(MakeEntry(TEXT("깃충돌러"), 2, Orange, false, 95, 5, 4, 2));
		Info.Entries.Add(MakeEntry(TEXT("TIL장인"), 1, Blue, true, 90, 6, 3, 1));
		Info.Entries.Add(MakeEntry(TEXT("새벽코딩"), 3, Purple, false, 70, 4, 1, 0));
		Info.Entries.Add(MakeEntry(TEXT("에러해결사"), 4, Teal, false, 40, 2, 2, 3));
	}
	else
	{
		// 시안 그대로: TIL장인이 09:10에 사직서를 들고 정문으로 나감
		Info.MatchSeconds = 550.f;
		Info.Entries.Add(MakeEntry(TEXT("TIL장인"), 1, Blue, true, 100, 6, 3, 1));
		Info.Entries[0].bQuit = true;
		Info.Entries.Add(MakeEntry(TEXT("깃충돌러"), 2, Orange, false, 95, 5, 4, 2));
		Info.Entries.Add(MakeEntry(TEXT("새벽코딩"), 3, Purple, false, 70, 4, 1, 0));
		Info.Entries.Add(MakeEntry(TEXT("에러해결사"), 4, Teal, false, 40, 2, 2, 3));
	}

	// 넣은 순서대로 1등부터
	for (int32 Index = 0; Index < Info.Entries.Num(); ++Index)
	{
		Info.Entries[Index].Rank = Index + 1;
	}
	return Info;
}
