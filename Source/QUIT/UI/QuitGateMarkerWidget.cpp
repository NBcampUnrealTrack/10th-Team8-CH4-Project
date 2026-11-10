// QuitGateMarkerWidget.cpp
#include "UI/QuitGateMarkerWidget.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

void UQuitGateMarkerWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 거리로 글자를 채운다. 위치는 WBP에서 놓은 자리 그대로 둔다.
		ShownMeters = -1;
		SetMeters(PreviewMeters);
		return;
	}

	// 게임: 꺼져 있으면 숨겨 둔다. (켜고 끄는 건 HUD의 SetHoldingLetter가 한다)
	if (!bMarkerActive)
	{
		HideWidget();
	}
}

void UQuitGateMarkerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (IsDesignTime())
	{
		// 디자이너: 화살표를 알약 바로 아래에 붙여서 보여 준다. (알약 크기를 알아야 해서 Tick에서 한다)
		PlaceArrow(FVector2D(0.f, 1.f));
		return;
	}

	if (bMarkerActive)
	{
		UpdateMarker();
	}
}

void UQuitGateMarkerWidget::SetMarkerActive(bool bActive)
{
	bMarkerActive = bActive;

	if (!bActive)
	{
		HideWidget();
		return;
	}

	ShowWidget();

	if (!IsDesignTime())
	{
		// 켜질 때 정문을 한 번 찾아 두고, 거리 글자도 새로 쓰게 한다.
		if (!GateActor.IsValid())
		{
			FindGateByTag();
		}
		ShownMeters = -1;
		UpdateMarker();
	}
}

void UQuitGateMarkerWidget::SetGateActor(AActor* InGateActor)
{
	GateActor = InGateActor;
}

void UQuitGateMarkerWidget::FindGateByTag()
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsWithTag(this, GateTag, FoundActors);
	if (FoundActors.Num() > 0)
	{
		GateActor = FoundActors[0];
	}
}

void UQuitGateMarkerWidget::UpdateMarker()
{
	// 이 화면의 플레이어 (위젯 주인이 없으면 0번 플레이어)
	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	}
	if (!PlayerController || !MarkerBox)
	{
		return;
	}

	// 정문이 없으면 표시도 숨긴다. (맵에 QuitGate 태그가 붙은 액터가 있어야 한다)
	if (!GateActor.IsValid())
	{
		MarkerBox->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	MarkerBox->SetVisibility(ESlateVisibility::HitTestInvisible);

	const FVector GateLocation = GateActor->GetActorLocation();
	const FVector Target = GateLocation + FVector(0.f, 0.f, TargetHeightOffset);

	// 거리: 내 캐릭터에서 정문까지 (캐릭터가 없으면 카메라에서). cm → m
	FVector CameraLocation;
	FRotator CameraRotation;
	PlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);
	const APawn* MyPawn = PlayerController->GetPawn();
	const FVector From = MyPawn ? MyPawn->GetActorLocation() : CameraLocation;
	SetMeters(FMath::RoundToInt32(FVector::Dist(From, GateLocation) / 100.0));

	// 화면 크기 (위젯 단위: 해상도를 DPI 배율로 나눈 값)
	const float ViewportScale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), UE_KINDA_SMALL_NUMBER);
	const FVector2D ViewSize = UWidgetLayoutLibrary::GetViewportSize(this) / ViewportScale;
	const FVector2D Center = ViewSize * 0.5f;

	// 알약 가운데가 갈 수 있는 범위 (가장자리 여백 + 알약 절반 크기만큼 안쪽)
	const FVector2D PillHalf = MarkerPill ? MarkerPill->GetDesiredSize() * 0.5f : FVector2D::ZeroVector;
	const double ArrowLength = MarkerArrow ? MarkerArrow->GetDesiredSize().Y : 0.0;
	const FVector2D MinPos(EdgeMargin + PillHalf.X, EdgeMargin + PillHalf.Y);
	const FVector2D MaxPos = ViewSize - MinPos;

	// 화면 안: 화살표 끝이 정문에 닿게, 알약을 (알약 절반 + 간격 + 화살표 길이)만큼 위에 둔다.
	FVector2D ScreenPos;
	const bool bInFront = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PlayerController, Target, ScreenPos, false);
	const FVector2D OnScreenCenter = ScreenPos - FVector2D(0.f, PillHalf.Y + ArrowGap + ArrowLength);
	const bool bOnScreen = bInFront
		&& OnScreenCenter.X >= MinPos.X && OnScreenCenter.X <= MaxPos.X
		&& OnScreenCenter.Y >= MinPos.Y && OnScreenCenter.Y <= MaxPos.Y;

	FVector2D PillCenter;
	if (bOnScreen)
	{
		PillCenter = OnScreenCenter;
		PlaceArrow(FVector2D(0.f, 1.f));
	}
	else
	{
		// 화면 밖: 정문 쪽 방향을 화면 기준(오른쪽 +X, 아래 +Y)으로 구한다.
		// 카메라 기준 좌표로 바꾸면 X = 앞, Y = 오른쪽, Z = 위.
		const FVector Local = CameraRotation.UnrotateVector(Target - CameraLocation);

		// 앞쪽이면 화면에 비치는 방향 그대로 (위아래 = 높이).
		// 등 뒤면 높이 대신 앞뒤를 쓴다. → 바로 뒤면 아래 가장자리, 왼쪽 뒤면 왼쪽 아래.
		// (뒤에서도 높이를 쓰면 위쪽 가장자리에 위 화살표가 떠서 "앞으로 가라"처럼 보인다)
		FVector2D Direction = (Local.X > 0.0)
			? FVector2D(Local.Y, -Local.Z)
			: FVector2D(Local.Y, -Local.X);
		Direction = Direction.GetSafeNormal();
		if (Direction.IsNearlyZero())
		{
			Direction = FVector2D(0.f, 1.f);
		}

		// 화면 가운데에서 그 방향으로 가다가, 알약이 들어갈 수 있는 네모(MinPos ~ MaxPos)의 테두리에 닿는 곳
		PillCenter = Center + PointOnBoxEdge(Direction, Center - MinPos);
		PlaceArrow(Direction);
	}

	// MarkerBox는 캔버스 왼쪽 위 기준(Anchor 0, 0)이고 Alignment 0.5라서, Position = 알약 가운데
	if (UCanvasPanelSlot* BoxSlot = Cast<UCanvasPanelSlot>(MarkerBox->Slot))
	{
		BoxSlot->SetPosition(PillCenter);
	}
}

void UQuitGateMarkerWidget::PlaceArrow(const FVector2D& Direction)
{
	if (!MarkerArrow)
	{
		return;
	}

	const FVector2D Dir = Direction.GetSafeNormal();
	const FVector2D PillHalf = MarkerPill ? MarkerPill->GetDesiredSize() * 0.5f : FVector2D::ZeroVector;
	const FVector2D ArrowSize = MarkerArrow->GetDesiredSize();

	// 화살표 가운데 = 알약(네모) 테두리의 Dir 쪽 끝점 + (간격 + 화살표 길이의 절반)
	// 화살표는 오버레이 가운데(= 알약 가운데)에서 출발하니까, 이 값을 그대로 Render Translation에 넣는다.
	const FVector2D ArrowCenter = PointOnBoxEdge(Dir, PillHalf) + Dir * (ArrowGap + ArrowSize.Y * 0.5f);

	// 그림은 아래 (0, 1)를 향해 있으니 Dir을 향하게 돌린다. (Render Transform Angle은 시계 방향이 +)
	const float AngleDegrees = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(-Dir.X, Dir.Y)));

	MarkerArrow->SetRenderTranslation(ArrowCenter);
	MarkerArrow->SetRenderTransformAngle(AngleDegrees);
}

void UQuitGateMarkerWidget::SetMeters(int32 Meters)
{
	if (!MarkerText || Meters == ShownMeters)
	{
		return;
	}

	ShownMeters = Meters;
	MarkerText->SetText(FText::Format(FText::FromString(TEXT("{0} {1}m")), GateLabel, FText::AsNumber(Meters)));
}

FVector2D UQuitGateMarkerWidget::PointOnBoxEdge(const FVector2D& Direction, const FVector2D& Half)
{
	// 왼쪽 · 오른쪽 변까지 가는 길이와 위 · 아래 변까지 가는 길이를 재서, 짧은 쪽 변에 먼저 닿는다.
	// (그 축으로 거의 안 움직이면 그 변에는 닿지 않으니 아주 큰 값)
	const double ToSide = FMath::Abs(Direction.X) > UE_KINDA_SMALL_NUMBER ? Half.X / FMath::Abs(Direction.X) : UE_BIG_NUMBER;
	const double ToTopBottom = FMath::Abs(Direction.Y) > UE_KINDA_SMALL_NUMBER ? Half.Y / FMath::Abs(Direction.Y) : UE_BIG_NUMBER;
	return Direction * FMath::Min(ToSide, ToTopBottom);
}