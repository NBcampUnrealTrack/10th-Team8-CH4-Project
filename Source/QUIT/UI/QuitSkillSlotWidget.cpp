// QuitSkillSlotWidget.cpp
#include "UI/QuitSkillSlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

void UQuitSkillSlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 링 머티리얼의 사본(MID)은 게임에서만 만든다.
	// 디자이너에서 만들면 위젯의 브러시가 사본으로 바뀌어 저장되고, 다시 열었을 때 링이 검은 네모로 나온다.
	if (RingImage)
	{
		RingMaterial = RingImage->GetDynamicMaterial();
	}
}

void UQuitSkillSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 칸마다 Details에서 정한 이름 · 키 · 아이콘 · 쿨타임 안내를 넣는다.
	if (NameText)
	{
		NameText->SetText(SkillName);
	}
	if (KeyText)
	{
		KeyText->SetText(KeyLabel);
	}
	if (IconImage && SkillIcon)
	{
		IconImage->SetBrushFromTexture(SkillIcon, false);
	}
	if (InfoText)
	{
		InfoText->SetText(FText::FromString(FString::Printf(TEXT("쿨타임 %.1f초"), CooldownSeconds)));
	}

	// 디자이너에서는 쿨타임 중인 모습을 미리 보고, 게임에서는 "사용 가능"으로 시작한다.
	CooldownDuration = CooldownSeconds;
	RemainingTime = IsDesignTime() ? FMath::Clamp(PreviewRemaining, 0.f, CooldownSeconds) : 0.f;
	ApplyState();
}

void UQuitSkillSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 디자이너 미리보기는 멈춰 있게 하고, 쿨타임 중이 아니면 할 일이 없다.
	if (IsDesignTime() || RemainingTime <= 0.f)
	{
		return;
	}

	RemainingTime = FMath::Max(RemainingTime - InDeltaTime, 0.f);
	ApplyState();
}

void UQuitSkillSlotWidget::StartCooldown(float Duration)
{
	// 0 이하가 들어오면 칸에 정해 둔 기본 쿨타임을 쓴다.
	CooldownDuration = (Duration > 0.f) ? Duration : CooldownSeconds;
	RemainingTime = CooldownDuration;
	ApplyState();
}

void UQuitSkillSlotWidget::ResetCooldown()
{
	RemainingTime = 0.f;
	ApplyState();
}

bool UQuitSkillSlotWidget::IsOnCooldown() const
{
	return RemainingTime > 0.f;
}

void UQuitSkillSlotWidget::ApplyState()
{
	const bool bCoolingDown = RemainingTime > 0.f;

	// 링: 지나간 시간 비율만큼 차오른다. 사용 가능이면 꽉 찬 링.
	// 사본은 게임에서만 있으므로, 디자이너에서는 머티리얼 기본값(0.6)이 그대로 보인다.
	if (RingMaterial)
	{
		const float Percent = bCoolingDown ? 1.f - (RemainingTime / CooldownDuration) : 1.f;
		RingMaterial->SetScalarParameterValue(TEXT("Percent"), Percent);
	}

	// 아이콘: 쿨타임 중에는 흐리게
	if (IconImage)
	{
		IconImage->SetRenderOpacity(bCoolingDown ? CooldownIconOpacity : 1.f);
	}

	// 남은 초는 0.1초 단위로 올려서 보여 준다. (0.04초 남았을 때 "0.0"이 뜨지 않게)
	const float ShownSeconds = FMath::CeilToFloat(RemainingTime * 10.f) / 10.f;

	if (CooldownText)
	{
		CooldownText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), ShownSeconds)));
		CooldownText->SetVisibility(bCoolingDown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (StatusText)
	{
		const FString Status = bCoolingDown
			? FString::Printf(TEXT("%.1f초 뒤 사용 가능"), ShownSeconds)
			: FString(TEXT("사용 가능"));
		StatusText->SetText(FText::FromString(Status));
		StatusText->SetColorAndOpacity(FSlateColor(bCoolingDown ? CooldownColor : ReadyColor));
	}
}