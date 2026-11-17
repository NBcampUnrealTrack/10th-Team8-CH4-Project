// QuitMissionMarkerComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "QuitMissionMarkerComponent.generated.h"

/**
 * 미션 물건 위에 뜨는 화살표 컴포넌트 (담당: UI 파트)
 * - AQuitHUD가 게임 중에 미션 액터마다 하나씩 붙인다. 명찰과 같은 방법이라 미션 BP는 안 고치고, 내 컴퓨터에서만 보인다. (복제 안 함)
 * - 어느 미션에 띄울지는 HUD가 0.1초마다 정해서 SetMarkerWanted로 알려 준다. (포스트잇 목록과 같은 규칙)
 * - 얼마나 진하게 보일지는 이 컴포넌트가 매 프레임 정한다. 내 캐릭터가 ShowDistance 안이면 진하게, HideDistance 밖이면 숨는다.
 * - 화면 공간 위젯이라 멀리 있어도 같은 크기로 보이고, 위젯의 아래 가운데(화살표 끝)가 컴포넌트 위치에 붙는다.
 */
UCLASS(ClassGroup = (Quit), meta = (BlueprintSpawnableComponent))
class QUIT_API UQuitMissionMarkerComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UQuitMissionMarkerComponent();

	/** 위젯을 만든 직후. 숨긴 채로 시작하게 한다. */
	virtual void InitWidget() override;

	/** 매 프레임 거리를 재서 투명도를 정한다. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 이 미션에 화살표를 띄워도 되는지. HUD가 정한다. false가 되면 거리와 상관없이 흐려지면서 숨는다. */
	void SetMarkerWanted(bool bWanted) { bMarkerWanted = bWanted; }

	/** 보이는 거리를 바꾼다. (HUD가 BP_QuitHUD에 적힌 값을 붙일 때 넣는다) */
	void SetFadeDistances(float InShowDistance, float InHideDistance);

protected:
	/** 내 캐릭터가 이 거리(cm) 안이면 진하게 보인다. (600 = 6m) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float ShowDistance = 600.f;

	/** 이 거리(cm)부터는 숨는다. ShowDistance와 이 거리 사이에서는 점점 흐려진다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float HideDistance = 900.f;

	/** 나타나고 사라지는 빠르기. 1초에 투명도가 이만큼 바뀐다. (4 = 0.25초 만에 다 나타남) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.1"))
	float FadeSpeed = 4.f;

private:
	/** HUD가 띄워도 된다고 했는지 */
	bool bMarkerWanted = false;

	/** 지금 투명도 (0 = 안 보임 ~ 1). 목표 값으로 FadeSpeed만큼씩 다가간다. */
	float CurrentOpacity = 0.f;
};
