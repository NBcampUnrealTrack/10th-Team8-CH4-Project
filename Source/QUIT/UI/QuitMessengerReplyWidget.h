// QuitMessengerReplyWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitMessengerReplyWidget.generated.h"

class UBorder;
class UTextBlock;

// 답장을 골랐을 때 알리는 이벤트. 몇 번째 답장인지 같이 넘긴다. (0 = 1번, 1 = 2번, 2 = 3번)
// 답장 줄 · 메신저 창 · HUD가 같은 모양으로 쓴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuitReplySelected, int32, ReplyIndex);

/**
 * 사내 메신저 답장 줄 하나 (WBP_HUD_MessengerReply의 부모, 담당: UI 파트)
 * - 번호("1") + 답장 글자를 한 줄로 보여 준다. 마우스를 올리면 파란 테두리 · 연파랑 바탕 · 파란 번호로 바뀐다.
 * - 클릭하면 OnReplyClicked를 방송한다. 답장이 비어 있는 줄은 안 보이고 눌리지도 않는다.
 * - 버튼(UButton)을 쓰지 않고 줄 자체가 마우스를 받는다.
 *   버튼은 클릭할 때 키보드 포커스를 가져가서, 메신저 창이 받아야 하는 1 · 2 · 3 · Esc가 끊길 수 있어서다.
 * - 테두리는 엘리베이터 층 동그라미처럼 Border 두 겹으로 그린다. (바깥 Border 색 = 테두리 색, 바깥 Border 여백 = 테두리 두께)
 * - 몇 번째 줄인지(ReplyIndex)는 메신저 창이 줄 이름(ReplyRow1 ~ ReplyRow3)을 보고 정해 준다.
 */
UCLASS(Abstract)
class QUIT_API UQuitMessengerReplyWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 줄을 클릭하면 방송된다. (빈 줄이면 방송하지 않음) 메신저 창이 바인딩한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitReplySelected OnReplyClicked;

	/** 몇 번째 답장 줄인지 정한다. (0 = 1번) 번호 글자는 이 값 + 1로 쓴다. 메신저 창이 부른다. */
	void SetReplyIndex(int32 InReplyIndex);

	/** 답장 글자를 넣고 줄을 보인다. */
	void SetReply(const FText& InReply);

	/** 답장을 비우고 줄을 숨긴다. 자리는 그대로 차지해서 답장 칸 높이가 흔들리지 않는다. */
	void ClearReply();

	/** 답장이 들어 있으면 true */
	bool HasReply() const { return bHasReply; }

	/** 들어 있는 답장 글자 */
	const FText& GetReply() const { return Reply; }

	/** 마우스 올림 표시를 지운다. 창이 닫힐 때 메신저 창이 부른다. */
	void ClearHover();

	/** 줄은 마우스를 받아야 해서 Visible로 켠다. (부모 기본은 클릭이 통과하는 SelfHitTestInvisible) */
	virtual void ShowWidget() override;

protected:
	/** 디자이너에서는 Preview Hovered대로 칠하고, 게임에서는 기억해 둔 상태로 칠한다. */
	virtual void NativePreConstruct() override;

	/** 마우스가 줄에 올라왔을 때 */
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** 마우스가 줄에서 나갔을 때 */
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	/** 왼쪽 클릭: 답장이 있는 줄이면 OnReplyClicked를 방송한다. */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** 바깥 Border = 테두리 색. 이 Border의 Padding이 테두리 두께가 된다. (WBP 안 이름: ReplyRing) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> ReplyRing;

	/** 안쪽 Border = 바탕 색 (WBP 안 이름: ReplyFill) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> ReplyFill;

	/** 번호 "1" (WBP 안 이름: NumberText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NumberText;

	/** 답장 글자 (WBP 안 이름: ReplyText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReplyText;

	/** 평소: 테두리 #C9D0DA · 두께 1 · 바탕 흰색 · 번호 #5C636D */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor RingColor = FLinearColor(FColor(201, 208, 218));

	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float RingWidth = 1.f;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor FillColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NumberColor = FLinearColor(FColor(92, 99, 109));

	/** 마우스 올림: 테두리 #2F6FDE · 두께 2 · 바탕 #EAF1FE · 번호 #2F6FDE */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverRingColor = FLinearColor(FColor(47, 111, 222));

	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float HoverRingWidth = 2.f;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverFillColor = FLinearColor(FColor(234, 241, 254));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverNumberColor = FLinearColor(FColor(47, 111, 222));

	/** 디자이너 미리보기: 마우스를 올린 모습으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHovered = false;

private:
	/** 상태(답장 있음 · 마우스 올림)에 맞게 보이기 · 테두리 · 바탕 · 번호 색을 칠한다. (글자는 안 건드림) */
	void ApplyState();

	/** 몇 번째 줄인지 (0 = 1번) */
	int32 ReplyIndex = 0;

	/** 답장 글자 */
	FText Reply;

	/** 답장이 들어 있는지 */
	bool bHasReply = false;

	/** 마우스가 올라가 있는지 */
	bool bHovered = false;
};
