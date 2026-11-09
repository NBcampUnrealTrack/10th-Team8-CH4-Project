// QuitTodoTabWidget.cpp
#include "UI/QuitTodoTabWidget.h"
#include "Components/TextBlock.h"

void UQuitTodoTabWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (LabelText)
	{
		LabelText->SetText(Label);
	}

	// 디자이너: Preview Active대로 보여 준다.
	// 게임: 동그라미 없이 시작하고, 포스트잇이 SetActive로 정한다.
	SetActive(IsDesignTime() ? bPreviewActive : false);
}

void UQuitTodoTabWidget::SetActive(bool bActive)
{
	SetShown(CircleFrame, bActive);
	if (LabelText)
	{
		LabelText->SetColorAndOpacity(FSlateColor(bActive ? ActiveColor : InactiveColor));
	}
}

void UQuitTodoTabWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}