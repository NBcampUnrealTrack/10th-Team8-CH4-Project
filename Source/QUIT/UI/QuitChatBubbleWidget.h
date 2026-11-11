// QuitChatBubbleWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitChatBubbleWidget.generated.h"

class UTextBlock;
class UWidget;

/**
 * 사내 메신저 말풍선 한 줄 (WBP_HUD_ChatBubble의 부모, 담당: UI 파트)
 * - 상대 말: 왼쪽에 동그란 프로필 + 흰 말풍선 / 내 말: 오른쪽에 파란 말풍선
 * - 두 모양을 WBP에 다 만들어 두고, 누구 말인지에 따라 한쪽 줄만 보인다. (안 쓰는 줄은 Collapsed라 높이도 안 차지함)
 * - 메신저 창이 대화 목록(Dynamic Entry Box)의 줄로 만들어 쓴다. 다른 코드가 직접 만들 일은 없다.
 */
UCLASS(Abstract)
class QUIT_API UQuitChatBubbleWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 말풍선 글자와 누구 말인지 정한다. bInMine true = 내 말(오른쪽 파랑), false = 상대 말(왼쪽 흰색) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMessage(const FText& InMessage, bool bInMine);

protected:
	/** 디자이너에서는 Preview Mine으로 모양만 바꿔 본다. (글자는 WBP에 적은 예시 그대로)
	 *  게임에서는 기억해 둔 말풍선으로 다시 칠한다. */
	virtual void NativePreConstruct() override;

	/** 상대 말 줄: 프로필 + 흰 말풍선 (WBP 안 이름: TheirsRow, Horizontal Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> TheirsRow;

	/** 상대 말 글자 (WBP 안 이름: TheirsText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TheirsText;

	/** 내 말 줄: 오른쪽 파란 말풍선 (WBP 안 이름: MineRow, Horizontal Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MineRow;

	/** 내 말 글자 (WBP 안 이름: MineText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MineText;

	/** 디자이너 미리보기: 내 말(오른쪽 파랑) 모양으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewMine = false;

private:
	/** 기억해 둔 글자 · 누구 말인지대로 한쪽 줄만 보이고, 그 줄에 글자를 넣는다. */
	void ApplyMessage();

	/** 내 말이면 오른쪽 줄만, 상대 말이면 왼쪽 줄만 보인다. */
	void ApplyRows();

	/** 말풍선 글자 */
	FText Message;

	/** 내 말인지 */
	bool bMine = false;
};
