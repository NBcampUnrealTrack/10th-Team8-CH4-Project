#include "UI/QuitTimerWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "Components/TextBlock.h"

void UQuitTimerWidget::SetRemainingTime(float RemainingSeconds)
{
	if (!TimeText)
	{
		return;
	}

	// 0초 밑으로는 내려가지 않게 하고, 소수점은 올림한다. (0.4초 남음 → "00:01")
	const int32 TotalSeconds = FMath::Max(0, FMath::CeilToInt(RemainingSeconds));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	// "04:12" 형식. %02d = 두 자리로, 빈자리는 0으로 채움
	TimeText->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds)));

	// 얼마 안 남았으면 경고색, 아니면 평소 색
	const bool bWarning = RemainingSeconds <= WarningSeconds;
	TimeText->SetColorAndOpacity(FSlateColor(bWarning ? WarningColor : NormalColor));

	// 평소 → 경고로 바뀌는 순간 한 번만 (0초가 될 때는 결과 화면이 뜨니까 안 낸다)
	if (bWarning && !bWasWarning && TotalSeconds > 0)
	{
		PlayUISound(WarningSound);

		// 숫자가 크게 튀었다가 제자리로 (경고색으로 바뀌는 순간을 눈에 띄게)
		PlayMotion(TimeText, 0.5f, 0.f, 1.5f, FVector2D::ZeroVector, -1.f, EQuitMotionEase::OutBack);
	}
	bWasWarning = bWarning;
}