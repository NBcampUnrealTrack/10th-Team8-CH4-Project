// QuitInventoryWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitInventoryWidget.generated.h"

class UQuitIconSlotWidget;
class UTexture2D;
class UWidget;

/**
 * HUD의 "인벤토리" 칸 (WBP_HUD_Inventory의 부모, 담당: UI 파트)
 * - 아이템 칸 2개를 보여 준다. 0번(큰 칸)은 일반 아이템(Q로 사용 · G로 버림), 1번(작은 칸)은 미션 아이템이다.
 * - 미션용 아이템이면 칸 오른쪽 위에 "미션" 꼬리표를 붙인다.
 * - 0번 칸이 비어 있으면 "Q 사용 · G 버리기" 안내를 숨긴다. (누를 게 없는데 누르라고 하지 않게)
 * - 칸 하나하나는 공용 아이콘 칸(WBP_Common_IconSlot)이다.
 * - 칸에 무엇을 넣을지는 HUD 매니저(AQuitHUD)가 내 PlayerState의 아이템을 보고 정한다.
 */
UCLASS(Abstract)
class QUIT_API UQuitInventoryWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** SlotIndex 칸(0 = 큰 칸: 일반 아이템, 1 = 작은 칸: 미션 아이템)에 아이템을 넣는다. Icon이 None이면 칸을 비운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetSlotItem(int32 SlotIndex, UTexture2D* Icon, const FText& ItemName, bool bIsMissionItem);

	/** SlotIndex 칸을 비운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearSlot(int32 SlotIndex);

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 안내를 보이고, 게임에서는 빈 칸으로 시작하니 숨긴다. */
	virtual void NativePreConstruct() override;

	/** 0번 칸: 일반 아이템 (커피 · 간식처럼 Q로 쓰는 것), 큰 칸 (WBP 안 이름: ItemSlot0) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitIconSlotWidget> ItemSlot0;

	/** 1번 칸: 미션 아이템 (미션 장소에 들고 가는 것), 작은 칸 (WBP 안 이름: ItemSlot1) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitIconSlotWidget> ItemSlot1;

	/** "Q 사용 · G 버리기" 안내 상자. 0번 칸에 아이템이 있을 때만 보인다. 없어도 된다. (WBP 안 이름: HintPill) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HintPill;

private:
	/** 번호에 맞는 칸을 돌려준다. 없는 번호면 nullptr */
	UQuitIconSlotWidget* GetItemSlot(int32 SlotIndex) const;

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);
};
