// QuitIconSlotWidget.cpp
#include "UI/QuitIconSlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UQuitIconSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 키 표시: KeyLabel이 비어 있으면 상자째 숨긴다.
	if (KeyText)
	{
		KeyText->SetText(KeyLabel);
	}
	SetShown(KeyBadge, !KeyLabel.IsEmpty());

	// 아이콘 크기: 칸마다 Details에서 정한 값으로 맞춘다.
	if (IconImage)
	{
		IconImage->SetDesiredSizeOverride(FVector2D(IconSize, IconSize));
	}

	// 디자이너에서는 미리보기 값을 넣고, 게임에서는 빈 칸으로 시작한다.
	if (IsDesignTime())
	{
		SetItem(PreviewIcon, PreviewName);
		SetTag(PreviewTag);
	}
	else
	{
		ClearItem();
	}
}

void UQuitIconSlotWidget::SetItem(UTexture2D* Icon, const FText& ItemName)
{
	// 아이콘이 없으면 빈 칸으로 만든다.
	if (Icon == nullptr)
	{
		ClearItem();
		return;
	}

	if (IconImage)
	{
		// 그림만 바꾼다. (false = 텍스처 원래 크기에 맞추지 않고 IconSize를 그대로 쓴다)
		IconImage->SetBrushFromTexture(Icon, false);
	}
	SetShown(IconImage, true);

	// 이름은 bShowName이 켜져 있고 이름이 있을 때만 보인다.
	if (NameText)
	{
		NameText->SetText(ItemName);
	}
	SetShown(NameText, bShowName && !ItemName.IsEmpty());
}

void UQuitIconSlotWidget::ClearItem()
{
	SetShown(IconImage, false);
	SetShown(NameText, false);
	SetTag(FText::GetEmpty());
}

void UQuitIconSlotWidget::SetTag(const FText& NewTag)
{
	if (TagText)
	{
		TagText->SetText(NewTag);
	}
	SetShown(TagBadge, !NewTag.IsEmpty());
}

void UQuitIconSlotWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}