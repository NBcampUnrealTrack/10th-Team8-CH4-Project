// QuitInventoryWidget.cpp
#include "UI/QuitInventoryWidget.h"
#include "UI/QuitIconSlotWidget.h"
#include "Components/Widget.h"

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

	// 0번 칸에 아이템이 들어오면 "Q 사용 · G 버리기" 안내를 보인다. (Icon이 None이면 칸이 비니까 숨김)
	if (SlotIndex == 0)
	{
		SetShown(HintPill, Icon != nullptr);
	}
}

void UQuitInventoryWidget::ClearSlot(int32 SlotIndex)
{
	if (UQuitIconSlotWidget* ItemSlot = GetItemSlot(SlotIndex))
	{
		ItemSlot->ClearItem();
	}

	// 0번 칸이 비면 Q · G로 할 게 없으니 안내도 숨긴다.
	if (SlotIndex == 0)
	{
		SetShown(HintPill, false);
	}
}

void UQuitInventoryWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너: 시안처럼 안내를 보인다. 게임: 칸이 비어서 시작하니(공용 아이콘 칸이 비움) 안내도 숨긴다.
	SetShown(HintPill, IsDesignTime());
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

void UQuitInventoryWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
