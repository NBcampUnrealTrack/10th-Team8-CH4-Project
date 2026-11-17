// QuitMissionMarkerWidget.cpp
#include "UI/QuitMissionMarkerWidget.h"
#include "Components/Widget.h"

void UQuitMissionMarkerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!Arrow)
	{
		return;
	}

	// 0 → 1 → 0을 BobPeriod초마다 반복하는 값.
	// 코사인이라 맨 위 · 맨 아래에서 천천히 멈췄다가 방향을 바꾼다. (둥둥 떠 있는 느낌. 직선으로 오가면 딱딱 꺾인다)
	BobTime = FMath::Fmod(BobTime + InDeltaTime, BobPeriod);
	const float Up = 0.5f * (1.f - FMath::Cos(UE_TWO_PI * BobTime / BobPeriod));

	// 위쪽이 -Y. Render Translation이라 배치(레이아웃)는 그대로 두고 그림만 옮긴다. (매 프레임 바꿔도 배치를 다시 계산하지 않음)
	Arrow->SetRenderTranslation(FVector2D(0.f, -BobHeight * Up));
}
