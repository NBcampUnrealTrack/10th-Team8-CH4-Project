// QuitSkillSlotWidget.cpp
#include "UI/QuitSkillSlotWidget.h"
#include "Components/Border.h"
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

	// 칸마다 Details에서 정한 이름 · 키 · 아이콘을 넣는다.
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

	// 작은 안내: InfoLabel을 적었으면 그 문장, 비워 뒀으면 쿨타임 길이
	if (InfoText)
	{
		InfoText->SetText(InfoLabel.IsEmpty()
			? FText::FromString(FString::Printf(TEXT("쿨타임 %.1f초"), CooldownSeconds))
			: InfoLabel);
	}

	CooldownDuration = CooldownSeconds;

	if (IsDesignTime())
	{
		// 디자이너: 쿨타임 중인 모습 / 잠긴 모습을 미리 본다.
		RemainingTime = FMath::Clamp(PreviewRemaining, 0.f, CooldownSeconds);
		bLocked = bPreviewLocked;
	}
	else
	{
		// 게임: "사용 가능"으로 시작한다. 잠김은 HUD가 정해 둔 값을 그대로 둔다.
		RemainingTime = 0.f;
	}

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

void UQuitSkillSlotWidget::SetLocked(bool bInLocked)
{
	bLocked = bInLocked;

	// 이유를 따로 받지 않았으니 Details에 적어 둔 잠김 이유(LockedReason)로 돌아간다.
	ShownLockedReason = FText::GetEmpty();
	ApplyState();
}

void UQuitSkillSlotWidget::SetLockedWithReason(const FText& Reason)
{
	bLocked = true;
	ShownLockedReason = Reason;
	ApplyState();
}

bool UQuitSkillSlotWidget::IsLocked() const
{
	return bLocked;
}

void UQuitSkillSlotWidget::ApplyState()
{
	const bool bCoolingDown = RemainingTime > 0.f;

	// 링: 지나간 시간 비율만큼 차오른다. 사용 가능이면 꽉 찬 링. 잠기면 링을 숨긴다.
	// 사본은 게임에서만 있으므로, 디자이너에서는 머티리얼 기본값(0.6)이 그대로 보인다.
	if (RingMaterial)
	{
		const float Percent = bCoolingDown ? 1.f - (RemainingTime / CooldownDuration) : 1.f;
		RingMaterial->SetScalarParameterValue(TEXT("Percent"), Percent);
	}
	SetShown(RingImage, !bLocked);

	// 아이콘: 잠기면 많이 흐리게, 쿨타임 중이면 흐리게
	if (IconImage)
	{
		const float Opacity = bLocked ? LockedIconOpacity : (bCoolingDown ? CooldownIconOpacity : 1.f);
		IconImage->SetRenderOpacity(Opacity);
	}

	// 잠김 표시: 자물쇠 · 이름 색 · 키 상자 색
	SetShown(LockIcon, bLocked);
	if (NameText)
	{
		NameText->SetColorAndOpacity(FSlateColor(bLocked ? LockedNameColor : NameColor));
	}
	if (KeyBadge)
	{
		KeyBadge->SetBrushColor(bLocked ? LockedKeyBadgeColor : KeyBadgeColor);
	}

	// 남은 초는 0.1초 단위로 올려서 보여 준다. (0.04초 남았을 때 "0.0"이 뜨지 않게)
	const float ShownSeconds = FMath::CeilToFloat(RemainingTime * 10.f) / 10.f;

	if (CooldownText)
	{
		CooldownText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), ShownSeconds)));
	}
	SetShown(CooldownText, bCoolingDown && !bLocked);

	if (StatusText)
	{
		if (bLocked)
		{
			// SetLockedWithReason으로 받은 이유가 있으면 그것, 없으면 Details의 잠김 이유
			StatusText->SetText(ShownLockedReason.IsEmpty() ? LockedReason : ShownLockedReason);
			StatusText->SetColorAndOpacity(FSlateColor(LockedColor));
		}
		else
		{
			// 쿨타임 문장은 짧게("0.6초 남음") 쓴다.
			// 스킬 칸 묶음(Area_Skill)은 오른쪽 아래에 붙어 내용 크기를 따라가서, 글자가 길어지면 왼쪽으로 커진다.
			// 예전 "0.6초 뒤 사용 가능"은 구르기 칸의 다른 줄("사직서를 든 사람만")보다 길어서,
			// 사직서를 든 동안(몸통 박치기 · 구르기 두 칸) 구르기를 쓰면 묶음이 분노 게이지를 덮었다.
			// 남은 초는 동그라미 가운데에도 크게 보이니 문장은 짧아도 된다.
			const FString Status = bCoolingDown
				? FString::Printf(TEXT("%.1f초 남음"), ShownSeconds)
				: FString(TEXT("사용 가능"));
			StatusText->SetText(FText::FromString(Status));
			StatusText->SetColorAndOpacity(FSlateColor(bCoolingDown ? CooldownColor : ReadyColor));
		}
	}

	// 잠기면 작은 안내는 숨긴다. (잠김 이유만 보이게)
	SetShown(InfoText, !bLocked);
}

void UQuitSkillSlotWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}