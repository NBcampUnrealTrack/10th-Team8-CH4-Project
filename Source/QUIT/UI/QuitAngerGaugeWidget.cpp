#include "UI/QuitAngerGaugeWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UQuitAngerGaugeWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// PreConstruct는 디자이너와 게임 둘 다에서 불린다.
	// 디자이너일 때만 미리보기 값을 쓰고, 게임에서는 0부터 시작한다.
	SetAnger(IsDesignTime() ? PreviewAnger : 0);

	// 처음에는 애니메이션 없이 바로 그 값으로 그린다.
	DisplayedPercent = TargetPercent;
	if (GaugeBar)
	{
		GaugeBar->SetPercent(DisplayedPercent);
	}
}

void UQuitAngerGaugeWidget::SetAnger(int32 NewAnger)
{
	// 0 ~ MaxAnger 사이로 자른다.
	const int32 Anger = FMath::Clamp(NewAnger, 0, MaxAnger);

	// 막대가 가야 할 목표 비율만 정해 둔다. 실제로 채우는 건 NativeTick이 조금씩 한다.
	TargetPercent = MaxAnger > 0 ? static_cast<float>(Anger) / MaxAnger : 0.f;

	// 숫자는 바로 바꾼다.
	if (ValueText)
	{
		ValueText->SetText(FText::AsNumber(Anger));
	}

	const int32 Remaining = MaxAnger - Anger;

	// 안내 문장: 아직 남았으면 얼마나 남았는지, 다 찼으면 정문으로 가라고 알려 준다.
	if (HintText)
	{
		const FString Hint = Remaining > 0
			? FString::Printf(TEXT("%d만 더 채우면 퇴사할 수 있어요 · 사직서도 있어야 해요"), Remaining)
			: FString(TEXT("퇴사할 수 있어요! 사직서를 들고 1층 정문으로"));
		HintText->SetText(FText::FromString(Hint));
	}

	// MAX 표시는 다 찼을 때만 보인다. (WBP에 없으면 건너뜀)
	if (MaxBadge)
	{
		MaxBadge->SetVisibility(Remaining <= 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UQuitAngerGaugeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 이미 목표에 도착했으면 할 일이 없다.
	if (FMath::IsNearlyEqual(DisplayedPercent, TargetPercent))
	{
		return;
	}

	// 목표 쪽으로 1초에 FillSpeed만큼 일정한 속도로 움직인다. (줄어들 때도 같은 속도)
	DisplayedPercent = FMath::FInterpConstantTo(DisplayedPercent, TargetPercent, InDeltaTime, FillSpeed);

	if (GaugeBar)
	{
		GaugeBar->SetPercent(DisplayedPercent);
	}
}