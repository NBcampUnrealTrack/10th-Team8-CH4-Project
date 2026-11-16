// QuitLobbyCardWidget.cpp
#include "UI/QuitLobbyCardWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UQuitLobbyCardWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너에서만 미리보기 값으로 칠한다. 게임에서는 로비 화면이 SetPlayer / SetEmpty로 채운다.
	if (!IsDesignTime())
	{
		return;
	}

	if (bPreviewEmpty)
	{
		SetEmpty(PreviewPlayer.SeatNumber);
		return;
	}

	FQuitLobbyPlayer Player = PreviewPlayer;
	if (Player.PlayerName.IsEmpty())
	{
		Player.PlayerName = FText::FromString(TEXT("TIL장인"));
	}
	SetPlayer(Player);
}

void UQuitLobbyCardWidget::SetPlayer(const FQuitLobbyPlayer& Player)
{
	// 빈 자리였다가 사람이 들어온 경우가 있어서 불투명도를 되돌린다.
	SetRenderOpacity(1.f);

	// 자리 색: 사원증 머리 + 목걸이 집게
	// 머리 브러시는 흰색이고, 그 위에 Brush Color를 곱해서 자리 색이 된다.
	if (CardHeader)
	{
		CardHeader->SetBrushColor(Player.SeatColor);
	}
	if (Clip)
	{
		Clip->SetColorAndOpacity(Player.SeatColor);
	}

	if (SeatText)
	{
		SeatText->SetText(FText::Format(SeatFormat, Player.SeatNumber));
	}
	if (NameText)
	{
		NameText->SetText(Player.PlayerName);
		NameText->SetColorAndOpacity(FSlateColor(NameColor));
	}

	SetShown(MeBadge, Player.bIsMe);
	SetShown(HostBadge, Player.bIsHost);

	// 도장: 준비했으면 "준비 완료"(살짝 기울여서), 아니면 "대기 중"
	SetShown(ReadyStamp, Player.bReady);
	SetShown(WaitingStamp, !Player.bReady);
	if (ReadyStamp)
	{
		ReadyStamp->SetRenderTransformAngle(ReadyStampAngle);
	}

	// 같은 사람이 대기 중이었다가 방금 준비했으면: 도장이 크게 들렸다가 카드 위로 쾅. 닿는 순간 소리는 OnMotionFinished에서
	const FString Name = Player.PlayerName.ToString();
	if (Player.bReady && !bShownReady && Name == ShownPlayerName)
	{
		bStampLanding = true;
		PlayMotion(ReadyStamp, 0.14f, 0.f, 2.4f, FVector2D::ZeroVector, 0.f, EQuitMotionEase::In);
	}
	else if (!Player.bReady && bStampLanding)
	{
		// 떨어지는 도중에 준비를 취소했으면 소리 없이 멈춘다.
		bStampLanding = false;
		FinishMotion(ReadyStamp);
	}
	ShownPlayerName = Name;
	bShownReady = Player.bReady;
}

void UQuitLobbyCardWidget::OnMotionFinished(UWidget* Target)
{
	Super::OnMotionFinished(Target);

	if (Target != ReadyStamp || !bStampLanding)
	{
		return;
	}

	// 한 번만: 아래 튕김이 끝날 때 다시 불려도 소리가 또 나지 않게 먼저 끈다.
	bStampLanding = false;
	PlayUISound(ReadySound);
	PlayMotion(ReadyStamp, 0.12f, 0.f, 1.1f, FVector2D::ZeroVector, -1.f);
}

void UQuitLobbyCardWidget::SetEmpty(int32 SeatNumber)
{
	// 빈 자리: 회색 + 흐리게. 꼬리표 · 도장은 숨긴다.
	SetRenderOpacity(EmptyOpacity);

	if (CardHeader)
	{
		CardHeader->SetBrushColor(EmptyColor);
	}
	if (Clip)
	{
		Clip->SetColorAndOpacity(EmptyColor);
	}
	if (SeatText)
	{
		SeatText->SetText(FText::Format(SeatFormat, SeatNumber));
	}
	if (NameText)
	{
		NameText->SetText(EmptyName);
		NameText->SetColorAndOpacity(FSlateColor(EmptyNameColor));
	}

	SetShown(MeBadge, false);
	SetShown(HostBadge, false);
	SetShown(ReadyStamp, false);
	SetShown(WaitingStamp, false);

	// 빈 자리가 되면 기억도 지운다. (다음에 들어온 사람이 이미 준비한 상태여도 소리 안 냄)
	ShownPlayerName.Reset();
	bShownReady = false;
	bStampLanding = false;
	FinishMotion(ReadyStamp);
}

void UQuitLobbyCardWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
