// QuitElevatorTransitionWidget.cpp
#include "UI/QuitElevatorTransitionWidget.h"
#include "Components/TextBlock.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UQuitElevatorTransitionWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: Preview Arrival이 켜져 있으면 미리보기 층 카드를 보여 준다.
		if (bPreviewArrival)
		{
			ShowArrival(PreviewFloor);
		}
		else
		{
			SetCardOpacity(0.f);
		}
		return;
	}

	// 게임: 처음엔 아무것도 안 보인다. 숨겨 두면 Tick도 안 돈다.
	SetCardOpacity(0.f);
	HideWidget();
}

void UQuitElevatorTransitionWidget::StartMove()
{
	Phase = EQuitMovePhase::FadingOut;
	PhaseTime = 0.f;
	bArrived = false;
	ArrivedFloor = INDEX_NONE;

	// 전에 보이던 도착 카드는 지운다.
	CardTime = -1.f;
	SetCardOpacity(0.f);

	// 보여야 Tick이 돈다. (카드가 숨어 있어서 화면에는 아무것도 안 보임)
	ShowWidget();

	// 게임 화면을 어둡게. 다 어두워지면 그대로 멈춰 있는다(Hold). 다 어두워진 순간은 NativeTick이 잡아서 알린다.
	FadeCameraTo(1.f, FadeOutTime, true);
	PlayUISound(MoveSound);
}

void UQuitElevatorTransitionWidget::NotifyArrived(int32 FloorIndex)
{
	switch (Phase)
	{
	case EQuitMovePhase::FadingOut:
	case EQuitMovePhase::Dark:
		// 다 어두워지고 MinDarkTime이 지나면 밝아지면서 보여 준다. (NativeTick에서)
		bArrived = true;
		ArrivedFloor = FloorIndex;
		break;

	case EQuitMovePhase::FadingIn:
		// 기다리다 먼저 밝아지기 시작했으면 카드만 바로 보여 준다.
		ShowArrival(FloorIndex);
		break;

	default:
		// 이동 중이 아니면 무시한다. (테스트 키로 층만 바꾼 경우 등)
		break;
	}
}

void UQuitElevatorTransitionWidget::ShowArrival(int32 FloorIndex)
{
	if (ArrivalFloorText)
	{
		ArrivalFloorText->SetText(GetFloorLabel(FloorIndex));
	}

	// 장소 이름이 없는 층이면 장소 글자를 숨기고 층 이름만 보인다.
	if (ArrivalPlaceText)
	{
		const bool bHasPlace = PlaceNames.IsValidIndex(FloorIndex) && !PlaceNames[FloorIndex].IsEmpty();
		ArrivalPlaceText->SetText(bHasPlace ? PlaceNames[FloorIndex] : FText::GetEmpty());
		ArrivalPlaceText->SetVisibility(bHasPlace ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	CardTime = 0.f;
	SetCardOpacity(1.f);
	ShowWidget();

	// 디자이너 미리보기에서는 소리를 내지 않는다.
	if (!IsDesignTime())
	{
		PlayUISound(ArrivalSound);
	}
}

void UQuitElevatorTransitionWidget::HideArrival()
{
	CardTime = -1.f;
	SetCardOpacity(0.f);

	// 이동 중이 아니면 위젯도 숨겨서 Tick을 멈춘다. (이동 중이면 밝아지는 단계를 마저 세야 해서 둔다)
	if (Phase == EQuitMovePhase::None)
	{
		HideWidget();
	}
}

bool UQuitElevatorTransitionWidget::IsMoving() const
{
	return Phase != EQuitMovePhase::None;
}

void UQuitElevatorTransitionWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 디자이너 미리보기는 멈춰 있게 둔다.
	if (IsDesignTime())
	{
		return;
	}

	PhaseTime += InDeltaTime;

	switch (Phase)
	{
	case EQuitMovePhase::FadingOut:
		// 다 어두워졌으면 알리고 도착을 기다린다.
		if (PhaseTime >= FadeOutTime)
		{
			Phase = EQuitMovePhase::Dark;
			PhaseTime = 0.f;

			// HUD가 이때 고른 층을 방송한다. 받은 쪽이 바로 순간이동시켜도 화면이 까매서 안 보인다.
			// (Phase를 먼저 Dark로 바꿔 둬야, 그 자리에서 층이 바로 바뀌어도 도착으로 잡힌다)
			OnScreenDark.ExecuteIfBound();
		}
		break;

	case EQuitMovePhase::Dark:
	{
		// 도착했고 최소 시간만큼 어두웠으면 밝아진다. 너무 오래 소식이 없으면 카드 없이 밝아진다.
		const bool bReady = bArrived && PhaseTime >= MinDarkTime;
		const bool bGaveUp = PhaseTime >= MaxDarkTime;
		if (bReady || bGaveUp)
		{
			Phase = EQuitMovePhase::FadingIn;
			PhaseTime = 0.f;
			FadeCameraTo(0.f, FadeInTime, false);

			if (bArrived)
			{
				ShowArrival(ArrivedFloor);
			}
		}
		break;
	}

	case EQuitMovePhase::FadingIn:
		if (PhaseTime >= FadeInTime)
		{
			Phase = EQuitMovePhase::None;
		}
		break;

	default:
		break;
	}

	// 카드: CardHoldTime 동안 그대로 있다가 CardFadeTime 동안 흐려지며 사라진다.
	if (CardTime >= 0.f)
	{
		CardTime += InDeltaTime;

		if (CardTime >= CardHoldTime + CardFadeTime)
		{
			CardTime = -1.f;
			SetCardOpacity(0.f);
		}
		else if (CardTime > CardHoldTime)
		{
			SetCardOpacity(1.f - (CardTime - CardHoldTime) / CardFadeTime);
		}
	}

	// 이동도 끝나고 카드도 사라졌으면 숨긴다. (숨기면 Tick도 멈춘다)
	if (Phase == EQuitMovePhase::None && CardTime < 0.f)
	{
		HideWidget();
	}
}

void UQuitElevatorTransitionWidget::FadeCameraTo(float ToAlpha, float Duration, bool bHoldWhenFinished)
{
	APlayerController* PlayerController = GetOwningPlayer();
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager)
	{
		return;
	}

	// 지금 어두운 정도(FadeAmount)에서 시작해야 중간에 다시 불려도 화면이 번쩍이지 않는다.
	CameraManager->StartCameraFade(CameraManager->FadeAmount, ToAlpha, Duration, FadeColor, false, bHoldWhenFinished);
}

void UQuitElevatorTransitionWidget::SetCardOpacity(float Opacity)
{
	if (!ArrivalCard)
	{
		return;
	}

	ArrivalCard->SetRenderOpacity(Opacity);
	ArrivalCard->SetVisibility(Opacity > 0.f ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

void UQuitElevatorTransitionWidget::PlayUISound(USoundBase* Sound)
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

FText UQuitElevatorTransitionWidget::GetFloorLabel(int32 FloorIndex)
{
	if (FloorIndex < 0)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FloorIndex == 0 ? FString(TEXT("지하 1층")) : FString::Printf(TEXT("%d층"), FloorIndex));
}
