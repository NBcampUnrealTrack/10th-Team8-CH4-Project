// QuitMissionMarkerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitMissionMarkerWidget.generated.h"

class UWidget;

/**
 * 미션 물건 위 화살표 (WBP_HUD_MissionMarker의 부모, 담당: UI 파트)
 * - 화살표(Arrow)를 위아래로 계속 왔다 갔다 하게 한다. 자리 · 보이기 · 투명도는 미션 화살표 컴포넌트(QuitMissionMarkerComponent)가 정한다.
 * - 화살표가 맨 아래에 있을 때가 원래 자리다. 거기서 위로만 올라갔다 내려온다. (화살표 끝이 물건 속으로 파고들지 않게)
 * - 디자이너에서도 움직여서 WBP를 열어 두고 높이 · 빠르기를 바로 맞춰 볼 수 있다.
 */
UCLASS(Abstract)
class QUIT_API UQuitMissionMarkerWidget : public UQuitUserWidget
{
	GENERATED_BODY()

protected:
	/** 매 프레임 화살표를 위아래로 옮긴다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 위아래로 움직일 화살표 묶음. 그림은 아래를 향하게 두고, 끝이 맨 아래에 닿게 놓는다. (WBP 안 이름: Arrow) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Arrow;

	/** 얼마나 높이 올라갔다 오나 (px) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float BobHeight = 10.f;

	/** 한 번 올라갔다 내려오는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.1"))
	float BobPeriod = 1.f;

private:
	/** 0 ~ BobPeriod를 계속 도는 시간 */
	float BobTime = 0.f;
};
