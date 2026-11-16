// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/QuitUserWidget.h"
#include "Components/Widget.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Kismet/GameplayStatics.h"

void UQuitUserWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UQuitUserWidget::HideWidget()
{
	FinishAllMotions();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UQuitUserWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 창 크기가 바뀔 수 있어서 매 프레임 본다. (배율이 그대로면 아무것도 안 한다)
	if (bFitDesignBox)
	{
		UpdateDesignBoxFit();
	}

	if (Motions.Num() == 0)
	{
		return;
	}

	// 게임 중에 빠르기를 0으로 바꿨으면 남은 움직임은 바로 끝낸다.
	const float Speed = (MotionSpeed > 0.f) ? MotionSpeed : 1000.f;

	// 끝난 것은 목록에서 먼저 빼고, 다 돈 다음에 알린다. (알림 안에서 새 움직임을 걸어도 목록이 꼬이지 않게)
	TArray<TWeakObjectPtr<UWidget>, TInlineAllocator<4>> Finished;
	for (int32 Index = Motions.Num() - 1; Index >= 0; --Index)
	{
		FQuitUIMotion& Motion = Motions[Index];
		if (!Motion.Target.IsValid())
		{
			Motions.RemoveAtSwap(Index);
			continue;
		}

		Motion.Elapsed += InDeltaTime * Speed;
		const float Alpha = (Motion.Elapsed - Motion.Delay) / Motion.Duration;
		if (Alpha >= 1.f)
		{
			ApplyMotion(Motion, 1.f);
			Finished.Add(Motion.Target);
			Motions.RemoveAtSwap(Index);
		}
		else
		{
			ApplyMotion(Motion, FMath::Max(Alpha, 0.f));
		}
	}

	for (const TWeakObjectPtr<UWidget>& Done : Finished)
	{
		if (UWidget* Target = Done.Get())
		{
			OnMotionFinished(Target);
		}
	}
}

void UQuitUserWidget::PlayUISound(USoundBase* Sound) const
{
	// 디자이너에서 미리보기 값을 바꿀 때마다 울리면 시끄러워서, 게임 중에만 낸다.
	if (Sound && !IsDesignTime())
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void UQuitUserWidget::PlayMotion(UWidget* Target, float Duration, float Delay, float FromScale, FVector2D FromOffset,
	float FromOpacity, EQuitMotionEase Ease)
{
	// 디자이너 미리보기에서는 움직이지 않는다. (다 나타난 모습 그대로 보여 준다)
	if (!Target || IsDesignTime())
	{
		return;
	}

	FQuitUIMotion Motion;
	Motion.Target = Target;
	Motion.Duration = FMath::Max(Duration, 0.01f);
	Motion.Delay = FMath::Max(Delay, 0.f);
	Motion.Ease = Ease;
	Motion.FromScale = FromScale;
	Motion.FromOffset = FromOffset;
	Motion.FromOpacity = FromOpacity;

	// 원래 모습: 이미 움직이는 중이면 그 움직임이 기억해 둔 원래 모습을 그대로 쓴다. (중간 모습을 원래 모습으로 착각하지 않게)
	const int32 Existing = Motions.IndexOfByPredicate([Target](const FQuitUIMotion& Other)
	{
		return Other.Target.Get() == Target;
	});
	if (Existing != INDEX_NONE)
	{
		Motion.RestScale = Motions[Existing].RestScale;
		Motion.RestOffset = Motions[Existing].RestOffset;
		Motion.RestOpacity = Motions[Existing].RestOpacity;
		Motions.RemoveAtSwap(Existing);
	}
	else
	{
		const FWidgetTransform& Transform = Target->GetRenderTransform();
		Motion.RestScale = Transform.Scale;
		Motion.RestOffset = Transform.Translation;
		Motion.RestOpacity = Target->GetRenderOpacity();
	}

	// 빠르기 0: 움직이지 않고 바로 원래 모습. 끝났다는 알림은 그대로 보낸다. (도장 소리 등이 빠지지 않게)
	if (MotionSpeed <= 0.f)
	{
		ApplyMotion(Motion, 1.f);
		OnMotionFinished(Target);
		return;
	}

	// 시작 모습을 바로 넣는다. 다음 Tick까지 한 프레임이라도 원래 모습이 먼저 보이지 않게
	ApplyMotion(Motion, 0.f);
	Motions.Add(Motion);
}

void UQuitUserWidget::FinishMotion(UWidget* Target)
{
	const int32 Index = Motions.IndexOfByPredicate([Target](const FQuitUIMotion& Motion)
	{
		return Motion.Target.Get() == Target;
	});
	if (Index != INDEX_NONE)
	{
		ApplyMotion(Motions[Index], 1.f);
		Motions.RemoveAtSwap(Index);
	}
}

void UQuitUserWidget::FinishAllMotions()
{
	for (const FQuitUIMotion& Motion : Motions)
	{
		ApplyMotion(Motion, 1.f);
	}
	Motions.Reset();
}

float UQuitUserWidget::EaseMotion(float Alpha, EQuitMotionEase Ease)
{
	Alpha = FMath::Clamp(Alpha, 0.f, 1.f);
	switch (Ease)
	{
	case EQuitMotionEase::OutBack:
	{
		// 끝 무렵에 10%쯤 넘쳤다가 1로 돌아온다. (easeOutBack)
		const float Overshoot = 1.70158f;
		const float T = Alpha - 1.f;
		return 1.f + (Overshoot + 1.f) * T * T * T + Overshoot * T * T;
	}
	case EQuitMotionEase::In:
		// 처음엔 거의 안 움직이다가 끝에서 빨라진다. (easeInCubic)
		return Alpha * Alpha * Alpha;
	default:
		// 처음에 빠르고 끝에서 천천히 멈춘다. (easeOutCubic)
		return 1.f - FMath::Cube(1.f - Alpha);
	}
}

void UQuitUserWidget::ApplyMotion(const FQuitUIMotion& Motion, float Alpha)
{
	UWidget* Target = Motion.Target.Get();
	if (!Target)
	{
		return;
	}

	const float Eased = EaseMotion(Alpha, Motion.Ease);

	// 크기 · 자리: 시작 모습 → 원래 모습. 기울기(Angle)는 그대로 둔다.
	Target->SetRenderScale(Motion.RestScale * FMath::Lerp(Motion.FromScale, 1.f, Eased));
	Target->SetRenderTranslation(Motion.RestOffset + Motion.FromOffset * (1.f - Eased));

	// 투명도: In(도장)은 움직임의 처음 1/3 동안 다 보이게 한다. 나머지는 크기 · 자리와 같이 흐른다.
	if (Motion.FromOpacity >= 0.f)
	{
		const float Visible = (Motion.Ease == EQuitMotionEase::In) ? FMath::Min(Alpha * 3.f, 1.f) : FMath::Min(Eased, 1.f);
		Target->SetRenderOpacity(Motion.RestOpacity * FMath::Lerp(Motion.FromOpacity, 1.f, Visible));
	}
}

void UQuitUserWidget::UpdateDesignBoxFit()
{
	// 처음 한 번: 루트 바로 아래에서 크기를 고정해 둔 SizeBox를 찾는다.
	USizeBox* Box = Cast<USizeBox>(DesignBox.Get());
	if (!Box)
	{
		if (const UPanelWidget* Root = Cast<UPanelWidget>(GetRootWidget()))
		{
			for (int32 Index = 0; Index < Root->GetChildrenCount() && !Box; ++Index)
			{
				Box = Cast<USizeBox>(Root->GetChildAt(Index));
			}
		}
		if (!Box)
		{
			// 그런 SizeBox가 없는 화면이면 다시 찾지 않는다.
			bFitDesignBox = false;
			return;
		}
		DesignBox = Box;
	}

	// 이 위젯이 차지한 크기(위젯 단위 = 해상도 ÷ DPI 배율)와 SizeBox에 고정한 크기를 비교한다.
	const FVector2D Screen = GetCachedGeometry().GetLocalSize();
	const float DesignWidth = Box->GetWidthOverride();
	const float DesignHeight = Box->GetHeightOverride();
	if (Screen.X <= 1.0 || Screen.Y <= 1.0 || DesignWidth <= 1.f || DesignHeight <= 1.f)
	{
		return;   // 아직 한 번도 안 그려졌거나, 크기를 고정하지 않은 SizeBox
	}

	// 넘칠 때만 줄인다. 가운데 기준(Render Transform Pivot 0.5)이라 줄어든 화면이 가운데에 온다.
	const float Scale = FMath::Min3(1.f, static_cast<float>(Screen.X) / DesignWidth, static_cast<float>(Screen.Y) / DesignHeight);
	if (!FMath::IsNearlyEqual(Scale, AppliedFitScale, 0.001f))
	{
		AppliedFitScale = Scale;
		Box->SetRenderScale(FVector2D(Scale, Scale));
	}
}