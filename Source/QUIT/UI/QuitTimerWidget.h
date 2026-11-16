#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitTimerWidget.generated.h"

class UTextBlock;

/**
 * HUD의 "남은 근무 시간" 칸 (WBP_HUD_Timer의 부모, 담당: UI 파트)
 * - SetRemainingTime(초)를 부르면 "MM:SS" 형식으로 보여 준다.
 * - 남은 시간이 WarningSeconds 이하가 되면 글자를 경고색으로 바꾼다.
 */
UCLASS(Abstract)
class QUIT_API UQuitTimerWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 남은 시간을 초 단위로 받아서 표시한다. (예: 252 → "04:12") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRemainingTime(float RemainingSeconds);

protected:
	/** 시간 숫자를 보여 줄 Text. WBP 안에 "TimeText"라는 이름으로 있어야 한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimeText;

	/** 남은 시간이 이 값(초) 이하가 되면 경고색으로 바꾼다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float WarningSeconds = 60.f;

	/** 평소 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalColor = FLinearColor::White;

	/** 경고 글자색 (빨강) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor WarningColor = FLinearColor(1.f, 0.3f, 0.25f);

	/** 남은 시간이 WarningSeconds 아래로 처음 내려갈 때 한 번 내는 소리 (퇴근 1분 전 알람). 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> WarningSound;

private:
	/** 지난번에 경고색이었는지. 평소 → 경고로 바뀌는 순간에만 소리를 낸다. */
	bool bWasWarning = false;
};