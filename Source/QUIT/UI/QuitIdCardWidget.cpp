// QuitIdCardWidget.cpp
#include "UI/QuitIdCardWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

void UQuitIdCardWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 값으로 채운다.
		SetPlayerInfo(PreviewName, PreviewSeat, PreviewSeatColor);
		CurrentStunName = FText::FromString(TEXT("잔소리 스턴"));
		StunRemaining = bPreviewStunned ? 3.f : 0.f;
	}
	else
	{
		// 게임: 스턴 없이 "정상"으로 시작한다. 닉네임 · 자리는 SetPlayerInfo로 들어온다.
		StunRemaining = 0.f;
	}
	ApplyStatus();
}

void UQuitIdCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 디자이너 미리보기는 멈춰 있게 하고, 스턴 중이 아니면 할 일이 없다.
	if (IsDesignTime() || StunRemaining <= 0.f)
	{
		return;
	}

	// 화면에는 초 단위로만 보여 주니, 숫자가 바뀔 때만 글자를 바꾼다.
	const int32 SecondsBefore = FMath::CeilToInt(StunRemaining);
	StunRemaining = FMath::Max(StunRemaining - InDeltaTime, 0.f);
	if (FMath::CeilToInt(StunRemaining) != SecondsBefore)
	{
		ApplyStatus();
	}
}

void UQuitIdCardWidget::SetPlayerInfo(const FText& PlayerName, int32 SeatNumber, FLinearColor SeatColor)
{
	if (NameText)
	{
		NameText->SetText(PlayerName);
	}
	if (SeatText)
	{
		SeatText->SetText(FText::FromString(FString::Printf(TEXT("%d번 자리"), SeatNumber)));
	}
	if (HeaderBorder)
	{
		// 띠의 Brush Color를 자리 색으로 바꾼다. (WBP에서 Tint는 흰색으로 둬야 색이 그대로 나온다)
		HeaderBorder->SetBrushColor(SeatColor);
	}
}

void UQuitIdCardWidget::ShowStun(const FText& StunName, float Seconds)
{
	CurrentStunName = StunName;
	StunRemaining = FMath::Max(Seconds, 0.f);
	ApplyStatus();
}

void UQuitIdCardWidget::ClearStun()
{
	StunRemaining = 0.f;
	ApplyStatus();
}

void UQuitIdCardWidget::ApplyStatus()
{
	if (StatusText == nullptr)
	{
		return;
	}

	if (StunRemaining > 0.f)
	{
		// 스턴: "잔소리 스턴 · 3초" (초는 올림해서 1초 남짓 남아도 1초로)
		const FString Status = FString::Printf(TEXT("%s · %d초"), *CurrentStunName.ToString(), FMath::CeilToInt(StunRemaining));
		StatusText->SetText(FText::FromString(Status));
		StatusText->SetColorAndOpacity(FSlateColor(StunColor));
	}
	else
	{
		StatusText->SetText(NormalStatus);
		StatusText->SetColorAndOpacity(FSlateColor(NormalColor));
	}
}