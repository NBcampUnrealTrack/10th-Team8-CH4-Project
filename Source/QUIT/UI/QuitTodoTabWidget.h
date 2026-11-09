// QuitTodoTabWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitTodoTabWidget.generated.h"

class UTextBlock;
class UWidget;

/**
 * 포스트잇 머리줄의 층 탭 하나 (WBP_HUD_TodoTab의 부모, 담당: UI 파트)
 * - "B1" · "1층" · "2층" · "3층" 글자를 보여 주고, 지금 보여 주는 층이면 빨간 동그라미를 친다.
 * - 탭 4개가 같은 WBP를 쓰고, 글자는 탭을 놓은 쪽 Details에서 칸마다 정한다.
 */
UCLASS(Abstract)
class QUIT_API UQuitTodoTabWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 동그라미를 칠지 정한다. (지금 보여 주는 층이면 true) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetActive(bool bActive);

protected:
	/** 글자를 넣고, 디자이너에서는 Preview Active대로 동그라미를 보여 준다. */
	virtual void NativePreConstruct() override;

	/** 층 글자 (WBP 안 이름: LabelText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	/** 빨간 동그라미 (WBP 안 이름: CircleFrame) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> CircleFrame;

	/** 탭 글자 (예: "2층"). 칸마다 Details에서 정한다 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText Label = FText::FromString(TEXT("1층"));

	/** 동그라미 친 탭 글자색 (#2E260A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ActiveColor = FLinearColor(FColor(46, 38, 10));

	/** 나머지 탭 글자색 (#8C7A3A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor InactiveColor = FLinearColor(FColor(140, 122, 58));

	/** 에디터 미리보기: 동그라미를 친 모습으로 볼지. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewActive = false;

private:
	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);
};