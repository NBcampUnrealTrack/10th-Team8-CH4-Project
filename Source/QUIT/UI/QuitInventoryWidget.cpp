// QuitInventoryWidget.cpp
#include "UI/QuitInventoryWidget.h"
#include "UI/QuitIconSlotWidget.h"

void UQuitInventoryWidget::SetSlotItem(int32 SlotIndex, UTexture2D* Icon, const FText& ItemName, bool bIsMissionItem)
{
	UQuitIconSlotWidget* ItemSlot = GetItemSlot(SlotIndex);
	if (ItemSlot == nullptr)
	{
		return;
	}

	ItemSlot->SetItem(Icon, ItemName);

	// 아이템이 있고 미션용일 때만 "미션" 꼬리표를 붙인다.
	const bool bShowMissionTag = (Icon != nullptr) && bIsMissionItem;
	ItemSlot->SetTag(bShowMissionTag ? FText::FromString(TEXT("미션")) : FText::GetEmpty());
}

void UQuitInventoryWidget::ClearSlot(int32 SlotIndex)
{
	if (UQuitIconSlotWidget* ItemSlot = GetItemSlot(SlotIndex))
	{
		ItemSlot->ClearItem();
	}
}

UQuitIconSlotWidget* UQuitInventoryWidget::GetItemSlot(int32 SlotIndex) const
{
	switch (SlotIndex)
	{
	case 0:
		return ItemSlot0;
	case 1:
		return ItemSlot1;
	default:
		return nullptr;   // 칸은 2개뿐이다.
	}
}