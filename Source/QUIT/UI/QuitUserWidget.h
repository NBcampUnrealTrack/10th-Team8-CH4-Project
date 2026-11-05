#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuitUserWidget.generated.h"

/**
 * QUIT의 모든 UI 위젯이 상속하는 공통 부모 (담당: UI 파트)
 * - 위젯 공통 기능(보이기 · 숨기기 등)을 여기에 모은다.
 * - 새 위젯 클래스를 만들 때 UserWidget 대신 이 클래스를 부모로 고른다.
 */
UCLASS()
class QUIT_API UQuitUserWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 위젯을 보이게 한다. 위젯 자신은 클릭을 막지 않고, 안에 든 버튼은 클릭된다. (SelfHitTestInvisible)
	 *  클릭을 받아야 하는 창은 이 함수를 override해서 Visible로 켠다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	virtual void ShowWidget();

	/** 위젯을 숨긴다. 화면에서 자리도 차지하지 않는다. (Collapsed) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	virtual void HideWidget();
};