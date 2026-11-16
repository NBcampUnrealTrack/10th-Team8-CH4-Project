// QuitMissionMarkerComponent.cpp
#include "UI/QuitMissionMarkerComponent.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

UQuitMissionMarkerComponent::UQuitMissionMarkerComponent()
{
	// 명찰과 같은 기본 설정. HUD는 위젯 · 거리 · 위치만 넣으면 된다.
	SetWidgetSpace(EWidgetSpace::Screen);   // 항상 카메라를 보고, HUD처럼 선명하게. 멀어져도 크기가 그대로
	SetDrawAtDesiredSize(true);             // WBP가 정한 크기 그대로
	SetPivot(FVector2D(0.5f, 1.f));         // 위젯의 아래 가운데(화살표 끝)가 컴포넌트 위치에 붙는다
}

void UQuitMissionMarkerComponent::SetFadeDistances(float InShowDistance, float InHideDistance)
{
	ShowDistance = InShowDistance;
	HideDistance = FMath::Max(InHideDistance, InShowDistance);
}

void UQuitMissionMarkerComponent::InitWidget()
{
	Super::InitWidget();

	// 숨긴 채로 시작한다. HUD가 붙인 그 프레임에는 아직 TickComponent가 안 돌아서,
	// 그대로 두면 모든 미션 위에 화살표가 한 프레임 동안 번쩍 보인다.
	if (UUserWidget* Marker = GetUserWidgetObject())
	{
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		Marker->SetRenderOpacity(0.f);
	}
}

void UQuitMissionMarkerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UUserWidget* Marker = GetUserWidgetObject();
	if (!Marker)
	{
		return;
	}

	// 목표 투명도: HUD가 띄워도 된다고 했고, 내 캐릭터가 가까울수록 1
	// 0번 플레이어 = 이 컴퓨터에서 조종하는 사람 (리슨 서버의 방장 화면도 방장 캐릭터)
	float TargetOpacity = 0.f;
	const APawn* MyPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const AActor* MissionActor = GetOwner();
	if (bMarkerWanted && MyPawn && MissionActor)
	{
		const float Distance = static_cast<float>(FVector::Dist(MyPawn->GetActorLocation(), MissionActor->GetActorLocation()));

		// 0 = ShowDistance 안 ~ 1 = HideDistance 밖
		const float Far = FMath::Clamp((Distance - ShowDistance) / FMath::Max(HideDistance - ShowDistance, 1.f), 0.f, 1.f);
		TargetOpacity = 1.f - Far;
	}

	// 바로 바꾸지 않고 조금씩 다가간다. HUD는 0.1초마다 정하니까, 바로 바꾸면 툭 켜지고 툭 꺼진다.
	CurrentOpacity = FMath::FInterpConstantTo(CurrentOpacity, TargetOpacity, DeltaTime, FadeSpeed);

	// 다 사라졌으면 Collapsed: 그리지도 않고, 위젯의 Tick(위아래 움직임)도 멈춘다.
	if (CurrentOpacity <= UE_KINDA_SMALL_NUMBER)
	{
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 게임 화면이 어두워지는 중(엘리베이터 이동 등)이면 같이 흐리게. 명찰과 같은 이유:
	// 화면 공간 위젯은 HUD처럼 화면 위에 따로 그려져서 카메라 페이드가 저절로 안 먹는다.
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const float WorldFade = (Camera && Camera->bEnableFading) ? FMath::Clamp(Camera->FadeAmount, 0.f, 1.f) : 0.f;

	Marker->SetVisibility(ESlateVisibility::HitTestInvisible);
	Marker->SetRenderOpacity(CurrentOpacity * (1.f - WorldFade));
}
