// QuitNameplateComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "QuitNameplateComponent.generated.h"

class UQuitNameplateWidget;

/**
 * 머리 위 명찰을 띄우는 컴포넌트 (담당: UI 파트)
 * - 캐릭터에 붙이고 Widget Class에 WBP_Nameplate만 넣으면 된다. 화면 공간 · 크기 · 기준점은 이 컴포넌트가 정해 둔다.
 * - 카메라에서 멀어지면 명찰이 조금씩 작아지고 흐려지다가, 일정 거리 밖에서는 숨는다. (멀리 있는 명찰끼리 겹치지 않게)
 * - 내가 조종하는 캐릭터의 명찰은 숨긴다. (내 정보는 사원증 HUD에 있다)
 * - 게임 화면이 어두워지면(엘리베이터 이동 등 카메라 페이드) 명찰도 같이 흐려진다. 안 그러면 까만 화면 위에 명찰만 떠 있다.
 */
UCLASS(ClassGroup = (Quit), meta = (BlueprintSpawnableComponent))
class QUIT_API UQuitNameplateComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UQuitNameplateComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 이 컴포넌트가 띄운 명찰 위젯. 아직 없으면 None */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	UQuitNameplateWidget* GetNameplate() const;

protected:
	/** 이 거리(cm)까지는 원래 크기 · 진하게 보인다. (1000 = 10m) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float FadeStartDistance = 1000.f;

	/** 이 거리(cm)부터는 숨긴다. FadeStartDistance와 이 거리 사이에서 점점 작아지고 흐려진다. (2500 = 25m) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float HideDistance = 2500.f;

	/** 숨기 직전의 크기 배율 (0.75 = 원래의 75%) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float FarScale = 0.75f;

	/** 내가 조종하는 캐릭터의 명찰을 숨길지 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bHideForLocalPlayer = true;
};