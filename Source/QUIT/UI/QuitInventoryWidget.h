// QuitInventoryWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitInventoryWidget.generated.h"

class UQuitIconSlotWidget;
class UTexture2D;

/**
 * HUD의 "인벤토리" 칸 (WBP_HUD_Inventory의 부모, 담당: UI 파트)
 * - 아이템 칸 2개를 보여 준다. 0번(큰 칸)이 Q로 사용 · G로 버리는 아이템, 1번(작은 칸)은 다음 아이템이다.
 * - 미션용 아이템이면 칸 오른쪽 위에 "미션" 꼬리표를 붙인다.
 * - 칸 하나하나는 공용 아이콘 칸(WBP_Common_IconSlot)이다.
 */
UCLASS(Abstract)
class QUIT_API UQuitInventoryWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** SlotIndex 칸(0 = 큰 칸, 1 = 작은 칸)에 아이템을 넣는다. Icon이 None이면 칸을 비운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetSlotItem(int32 SlotIndex, UTexture2D* Icon, const FText& ItemName, bool bIsMissionItem);

	/** SlotIndex 칸을 비운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearSlot(int32 SlotIndex);

protected:
	/** 0번 칸: 지금 쓰는 아이템, 큰 칸 (WBP 안 이름: ItemSlot0) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitIconSlotWidget> ItemSlot0;

	/** 1번 칸: 다음 아이템, 작은 칸 (WBP 안 이름: ItemSlot1) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitIconSlotWidget> ItemSlot1;

private:
	/** 번호에 맞는 칸을 돌려준다. 없는 번호면 nullptr */
	UQuitIconSlotWidget* GetItemSlot(int32 SlotIndex) const;
};