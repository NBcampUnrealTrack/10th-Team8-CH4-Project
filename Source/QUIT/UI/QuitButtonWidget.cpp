#include "UI/QuitButtonWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UQuitButtonWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너에서도 Label이 바로 보이도록 글자에 넣는다.
	if (LabelText)
	{
		LabelText->SetText(Label);
	}
}

void UQuitButtonWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 버튼이 눌리면 HandleButtonClicked가 불리도록 연결한다.
	if (Button)
	{
		Button->OnClicked.AddDynamic(this, &UQuitButtonWidget::HandleButtonClicked);
	}
}

void UQuitButtonWidget::SetLabel(const FText& NewLabel)
{
	Label = NewLabel;

	if (LabelText)
	{
		LabelText->SetText(Label);
	}
}

void UQuitButtonWidget::HandleButtonClicked()
{
	// 이 버튼을 쓰는 쪽(메뉴, 로비 등)에 "이 버튼이 눌렸다"고 알린다.
	OnClicked.Broadcast(this);
}