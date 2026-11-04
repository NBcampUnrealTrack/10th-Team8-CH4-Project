#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitButtonWidget.generated.h"

class UButton;
class UTextBlock;
class UQuitButtonWidget;

// 버튼이 눌렸을 때 알리는 이벤트. 어떤 버튼이 눌렸는지 같이 넘긴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuitButtonClicked, UQuitButtonWidget*, ClickedButton);

/**
  QUIT 공용 버튼 (WBP_Common_Button의 부모, 담당: UI 파트)
  - 메인 메뉴, 로비 준비, 결과 화면, Esc 메뉴, 엘리베이터 층 버튼, 메신저 답장에 같이 쓴다.
  - 글자(Label)는 이 버튼을 놓은 위젯의 Details에서 칸마다 바꿀 수 있다.
  - 눌리면 OnClicked 이벤트를 방송한다. 쓰는 쪽에서 이 이벤트에 함수를 연결한다.
 */
UCLASS(Abstract)
class QUIT_API UQuitButtonWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 버튼이 눌리면 방송된다. 버튼을 쓰는 위젯에서 바인딩한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitButtonClicked OnClicked;

	/* 버튼 글자를 바꾼다. (예: 엘리베이터 층 번호, 메신저 답장 문구) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetLabel(const FText& NewLabel);

protected:
	/* 에디터 디자이너 미리보기에서도 불린다. Label을 글자에 넣어서 에디터에서도 바로 보이게 한다. */
	virtual void NativePreConstruct() override;

	/* 위젯이 처음 만들어질 때 한 번 불린다. 버튼 클릭 연결은 여기서 한 번만 한다. */
	virtual void NativeOnInitialized() override;

	/* 버튼에 표시할 글자. 이 버튼을 놓은 위젯의 Details에서 칸마다 따로 정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quit|UI")
	FText Label;

	/* WBP 안에 "Button"이라는 이름의 Button 위젯이 꼭 있어야 한다. (BindWidget: 이름으로 연결) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button;

	/* WBP 안에 "LabelText"라는 이름의 Text 위젯이 꼭 있어야 한다. (BindWidget: 이름으로 연결) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

private:
	/* Button이 눌리면 불린다. AddDynamic으로 연결하려면 UFUNCTION이어야 한다. */
	UFUNCTION()
	void HandleButtonClicked();
};