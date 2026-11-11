// QuitNameplateComponent.cpp
#include "UI/QuitNameplateComponent.h"
#include "UI/QuitNameplateWidget.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

UQuitNameplateComponent::UQuitNameplateComponent()
{
	// 명찰 기본 설정. 캐릭터 파트는 Widget Class만 넣으면 되게 여기서 정해 둔다.
	SetWidgetSpace(EWidgetSpace::Screen);   // 항상 카메라를 보고, 글자가 HUD처럼 선명하게
	SetDrawAtDesiredSize(true);             // WBP가 내용만큼 정한 크기를 그대로
	SetPivot(FVector2D(0.5f, 1.f));         // 명찰의 아래 가운데가 컴포넌트 위치(머리 위)에 붙는다
}

UQuitNameplateWidget* UQuitNameplateComponent::GetNameplate() const
{
	return Cast<UQuitNameplateWidget>(GetUserWidgetObject());
}

void UQuitNameplateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UUserWidget* Nameplate = GetUserWidgetObject();
	if (!Nameplate)
	{
		return;
	}

	// 내 캐릭터의 명찰은 숨긴다.
	if (bHideForLocalPlayer)
	{
		const APawn* OwnerPawn = Cast<APawn>(GetOwner());
		if (OwnerPawn && OwnerPawn->IsLocallyControlled())
		{
			Nameplate->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}
	}

	// 이 PC 화면의 카메라와의 거리. 카메라가 없으면(서버 전용 등) 아무것도 안 한다.
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera)
	{
		return;
	}
	const float Distance = static_cast<float>(FVector::Dist(Camera->GetCameraLocation(), GetComponentLocation()));

	// 너무 멀면 숨긴다.
	if (Distance >= HideDistance)
	{
		Nameplate->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 0 = 가까움(FadeStartDistance 안) ~ 1 = 숨기 직전
	const float Far = FMath::Clamp((Distance - FadeStartDistance) / FMath::Max(HideDistance - FadeStartDistance, 1.f), 0.f, 1.f);
	const float Scale = FMath::Lerp(1.f, FarScale, Far);

	// 게임 화면이 어두워지는 중(엘리베이터 이동 등)이면 명찰도 같이 흐리게 한다.
	// 명찰은 화면 공간 위젯이라 HUD처럼 화면 위에 따로 그려져서, 카메라 페이드가 저절로 먹지 않는다.
	const float WorldFade = Camera->bEnableFading ? FMath::Clamp(Camera->FadeAmount, 0.f, 1.f) : 0.f;

	Nameplate->SetVisibility(ESlateVisibility::HitTestInvisible);
	Nameplate->SetRenderOpacity((1.f - Far) * (1.f - WorldFade));
	Nameplate->SetRenderScale(FVector2D(Scale, Scale));
}