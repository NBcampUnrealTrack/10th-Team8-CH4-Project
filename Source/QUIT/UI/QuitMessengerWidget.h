// QuitMessengerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitMessengerWidget.generated.h"

class UDynamicEntryBox;
class UScrollBox;
class UTextBlock;

// 플레이어가 메신저 창을 Esc로 닫으려 할 때 알리는 이벤트 (미션 취소)
// 메신저 창 · HUD가 같은 모양으로 쓴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuitMessengerCancelled);

/**
 * 사내 메신저 창 (WBP_HUD_Messenger의 부모, 담당: UI 파트)
 * - 미션 7 "사내 메신저로 수다": 자기 자리에서 E를 누르면 열리는 대화창이다.
 * - 왼쪽은 대화 상대 목록, 오른쪽은 대화. 말풍선은 AddMessage로 하나씩 아래에 붙고, 넘치면 맨 아래로 저절로 스크롤된다.
 * - 열려 있는 동안 키보드는 이 창이 받는다. Esc를 누르면 OnCancelRequested로 HUD에 알린다.
 *   창은 HUD가 닫는다. (닫을 때 커서 · 입력 모드도 같이 게임으로 돌려놔야 해서)
 * - 화면 전체를 덮고 클릭을 받는다. 창 밖을 눌러도 클릭이 게임으로 새지 않고, 키보드 포커스도 이 창에 남는다.
 * - 다른 코드는 HUD 함수(OpenMessenger · CloseMessenger · AddMessengerMessage)로 쓴다.
 */
UCLASS(Abstract)
class QUIT_API UQuitMessengerWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 플레이어가 Esc를 누르면 방송된다. HUD가 바인딩해서 창을 닫고 밖(미션 쪽)에 알린다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitMessengerCancelled OnCancelRequested;

	/** 창을 연다. 지난번 대화는 지우고 빈 대화로 시작한다.
	 *  PartnerName: 대화 상대 이름 (예: "옆 팀 김대리"). 비우면 WBP에 적어 둔 이름을 쓴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenPanel(const FText& PartnerName);

	/** 창을 닫는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClosePanel();

	/** 창이 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsOpen() const;

	/** 대화 맨 아래에 말풍선을 붙이고 맨 아래로 스크롤한다.
	 *  bMine true = 내 말(오른쪽 파란 말풍선), false = 상대 말(왼쪽 흰 말풍선) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddMessage(const FText& Message, bool bMine);

	/** 창은 클릭을 받아야 해서 Visible로 켠다. (부모 기본은 클릭이 통과하는 SelfHitTestInvisible) */
	virtual void ShowWidget() override;

protected:
	/** 게임에서만 한 번 불린다. 키보드 포커스를 받을 수 있게 하고, WBP에 적어 둔 상대 이름을 기억해 둔다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너에서는 미리보기 대화를 깔아 보여 주고, 게임에서는 닫혀 있으면 숨긴다. */
	virtual void NativePreConstruct() override;

	/** 키보드 입력. Esc = 닫아 달라고 HUD에 알린다. (답장 1 · 2 · 3은 2단계에서 여기에 붙인다) */
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** 창 바탕이나 창 밖을 눌렀을 때 클릭을 여기서 끝낸다. (게임으로 안 넘김) */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** 왼쪽 목록 맨 위, 지금 대화 중인 상대 이름 (WBP 안 이름: PartnerNameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PartnerNameText;

	/** 대화 칸. 말풍선이 넘치면 스크롤된다. (WBP 안 이름: ChatScroll, Scroll Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ChatScroll;

	/** 말풍선 목록. 말풍선은 코드가 만든다. (WBP 안 이름: ChatList, Dynamic Entry Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> ChatList;

	/** 디자이너 미리보기: 창을 보이게. WBP_HUD에 놓은 창은 꺼 두면 HUD 디자이너를 안 가린다. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewOpen = true;

	/** 디자이너 미리보기 대화. 0번 · 2번 · 4번…은 상대 말, 1번 · 3번…은 내 말. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TArray<FText> PreviewMessages = {
		FText::FromString(TEXT("오늘도 야근이에요?")),
		FText::FromString(TEXT("저 오늘 퇴사할 거예요")),
		FText::FromString(TEXT("에이 또 그런다… 진짜요?"))
	};

private:
	/** 열려 있는지 */
	bool bOpen = false;

	/** WBP에 적어 둔 상대 이름. 이름을 비워서 열면 이 이름으로 돌아간다. */
	FText DefaultPartnerName;
};
