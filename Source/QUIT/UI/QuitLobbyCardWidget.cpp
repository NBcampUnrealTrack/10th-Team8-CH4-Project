// QuitLobbyCardWidget.cpp
#include "UI/QuitLobbyCardWidget.h"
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
}

void UQuitLobbyCardWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
