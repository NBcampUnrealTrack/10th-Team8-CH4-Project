// QuitGateMarkerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitGateMarkerWidget.generated.h"

class UTextBlock;
class UWidget;
class AActor;

/**
 * 정문 위치 표시 (WBP_HUD_GateMarker의 부모, 담당: UI 파트)
 * - 화면 전체를 덮는 위젯이다. 안에 있는 MarkerBox(초록 알약 "1층 정문 32m" + 삼각형 화살표)를 매 프레임 정문 쪽으로 옮긴다.
 * - 정문이 화면 안에 있으면: 화살표 끝이 정문을 가리키는 자리에 놓는다.
 * - 정문이 화면 밖에 있으면: 정문 쪽 화면 가장자리에 붙이고, 화살표를 정문 방향으로 돌린다. (등 뒤에 있으면 아래쪽 가장자리)
 * - 정문은 태그(GateTag, 기본 "QuitGate")가 붙은 액터를 스스로 찾는다. SetGateActor로 직접 넣어도 된다.
 * - 거리는 내 캐릭터(없으면 카메라)에서 정문까지를 m 단위로 반올림해서 보여 준다.
 */
UCLASS(Abstract)
class QUIT_API UQuitGateMarkerWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 표시를 켜거나 끈다. (HUD의 SetHoldingLetter가 사직서를 든 동안 켠다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMarkerActive(bool bActive);

	/** 가리킬 정문 액터를 직접 넣는다. 넣지 않으면 GateTag가 붙은 액터를 찾아서 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetGateActor(AActor* InGateActor);

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 거리를 쓰고, 게임에서는 꺼져 있으면 숨겨 둔다. */
	virtual void NativePreConstruct() override;

	/** 켜져 있는 동안 매 프레임 위치 · 화살표 · 거리를 바꾼다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 같이 움직이는 묶음: 알약 + 화살표 (WBP 안 이름: MarkerBox, 캔버스 바로 아래에 둔다) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MarkerBox;

	/** 초록 알약. 화살표를 알약 바깥에 붙이려고 크기를 잰다. (WBP 안 이름: MarkerPill) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MarkerPill;

	/** "1층 정문 32m" (WBP 안 이름: MarkerText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MarkerText;

	/** 정문을 가리키는 삼각형. 그림은 아래를 향하게 둔다. (WBP 안 이름: MarkerArrow) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MarkerArrow;

	/** 정문 이름 (예: "1층 정문") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText GateLabel = FText::FromString(TEXT("1층 정문"));

	/** 정문 액터에 붙어 있는 태그 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FName GateTag = TEXT("QuitGate");

	/** 정문 위치에서 위로 띄울 높이(cm). 발밑이 아니라 문 위쪽을 가리키게 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float TargetHeightOffset = 150.f;

	/** 화면 가장자리에서 띄울 여백 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float EdgeMargin = 24.f;

	/** 알약과 화살표 사이 간격 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float ArrowGap = 0.f;

	/** 디자이너 미리보기 거리(m). 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	int32 PreviewMeters = 32;

private:
	/** 정문을 화면 좌표로 바꿔서 MarkerBox · 화살표를 옮기고, 거리 글자를 바꾼다. */
	void UpdateMarker();

	/** 화살표를 알약 바깥 Direction 쪽에 붙이고 그 방향을 가리키게 돌린다. (화면 기준, 아래 = (0, 1)) */
	void PlaceArrow(const FVector2D& Direction);

	/** 거리 글자를 바꾼다. 숫자가 바뀔 때만 글자를 다시 쓴다. */
	void SetMeters(int32 Meters);

	/** GateTag가 붙은 액터를 찾아서 GateActor에 넣는다. */
	void FindGateByTag();

	/** 가운데에서 Direction 쪽으로 곧게 가다가, 반 크기가 Half인 네모의 테두리에 닿는 점 (가운데 기준 좌표) */
	static FVector2D PointOnBoxEdge(const FVector2D& Direction, const FVector2D& Half);

	/** 가리키는 정문 (약한 참조: 정문이 사라져도 여기서 붙잡고 있지 않게) */
	TWeakObjectPtr<AActor> GateActor;

	/** 켜져 있는지 */
	bool bMarkerActive = false;

	/** 지금 글자에 들어가 있는 거리(m). -1이면 아직 안 씀 */
	int32 ShownMeters = -1;
};