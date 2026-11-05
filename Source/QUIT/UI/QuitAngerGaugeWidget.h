#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitAngerGaugeWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UWidget;

/**
 * HUD의 "내 분노 게이지" 칸 (WBP_HUD_Anger의 부모, 담당: UI 파트)
 * - SetAnger(0 ~ 100)를 부르면 숫자와 안내 문장은 바로 바뀌고, 막대는 스르륵 차오른다.
 * - 100이 되면 MAX 표시를 켜고 "사직서를 들고 정문으로" 안내로 바뀐다.
 */
UCLASS(Abstract)
class QUIT_API UQuitAngerGaugeWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 분노 게이지 값을 바꾼다. (0 ~ 100, 범위를 벗어나면 잘라서 쓴다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetAnger(int32 NewAnger);

protected:
	/** 처음 그릴 때 불린다. 디자이너에서는 PreviewAnger, 게임에서는 0으로 시작한다. */
	virtual void NativePreConstruct() override;

	/** 매 프레임 불린다. 막대를 목표 값까지 조금씩 채운다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 게이지 막대. WBP 안에 "GaugeBar"라는 이름의 Progress Bar가 있어야 한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> GaugeBar;

	/** 현재 값 숫자 (예: "75"). WBP 안 이름: ValueText */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ValueText;

	/** 아래 안내 문장. WBP 안 이름: HintText */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HintText;

	/** 100일 때만 보이는 MAX 표시. WBP 안 이름: MaxBadge
	 *  BindWidgetOptional이라 WBP에 없어도 에러 없이 건너뛴다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MaxBadge;

	/** 게이지 최댓값 (퇴사 가능 기준) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	int32 MaxAnger = 100;

	/** 막대가 움직이는 속도. 1초에 몇 %씩 (0.5 = 1초에 50%) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float FillSpeed = 0.5f;

	/** 에디터 미리보기에서 보여 줄 값. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	int32 PreviewAnger = 75;

private:
	/** 막대가 가야 할 목표 비율 (0 ~ 1) */
	float TargetPercent = 0.f;

	/** 지금 막대에 그려진 비율 (0 ~ 1). 매 프레임 목표 비율을 따라간다. */
	float DisplayedPercent = 0.f;
};