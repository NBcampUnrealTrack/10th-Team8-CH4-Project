// QuitIconSlotWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitIconSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;
class UTexture2D;

/**
 * QUIT 공용 아이콘 칸 (WBP_Common_IconSlot의 부모, 담당: UI 파트)
 * - 네모 칸 하나에 아이콘 · 키 표시(예: Q) · 이름 · 꼬리표(예: 미션)를 보여 준다.
 * - 인벤토리처럼 "아이콘 하나를 보여 주는 칸"이 필요한 곳에 끼워 쓴다.
 * - 키 표시, 이름 표시 여부, 아이콘 크기는 칸을 놓은 위젯의 Details에서 칸마다 정한다.
 */
UCLASS(Abstract)
class QUIT_API UQuitIconSlotWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 칸에 아이콘과 이름을 넣는다. Icon이 비어 있으면(None) 빈 칸이 된다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetItem(UTexture2D* Icon, const FText& ItemName);

	/** 칸을 비운다. 아이콘 · 이름 · 꼬리표가 사라지고 칸 테두리와 키 표시만 남는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearItem();

	/** 오른쪽 위 꼬리표 글자를 바꾼다. (예: "미션") 빈 글자를 넣으면 꼬리표를 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetTag(const FText& NewTag);

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 키 표시 · 아이콘 크기를 정하고, 디자이너에서는 미리보기 값을 넣는다. */
	virtual void NativePreConstruct() override;

	/** 아이콘 그림 (WBP 안 이름: IconImage) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> IconImage;

	/** 아이템 이름. 없어도 된다. (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	/** 왼쪽 위 키 표시 상자. 없어도 된다. (WBP 안 이름: KeyBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> KeyBadge;

	/** 키 표시 글자. 없어도 된다. (WBP 안 이름: KeyText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> KeyText;

	/** 오른쪽 위 꼬리표 상자. 없어도 된다. (WBP 안 이름: TagBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TagBadge;

	/** 꼬리표 글자. 없어도 된다. (WBP 안 이름: TagText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TagText;

	/** 왼쪽 위에 보여 줄 키 (예: "Q"). 비워 두면 키 표시를 숨긴다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText KeyLabel;

	/** 아이템 이름을 칸 아래쪽에 보여 줄지 (큰 칸만 켠다) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bShowName = true;

	/** 아이콘 크기(px). 큰 칸 58, 작은 칸 36 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float IconSize = 58.f;

	/** 에디터 미리보기에서 보여 줄 아이콘. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TObjectPtr<UTexture2D> PreviewIcon;

	/** 에디터 미리보기에서 보여 줄 이름. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewName;

	/** 에디터 미리보기에서 보여 줄 꼬리표. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewTag;

private:
	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);
};