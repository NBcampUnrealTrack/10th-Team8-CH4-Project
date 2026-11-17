// QuitPostItWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitTodoRowWidget.h"   // FQuitTodoEntry를 쓰려고
#include "QuitPostItWidget.generated.h"

class UDynamicEntryBox;
class UQuitTodoTabWidget;
class USizeBox;
class UTextBlock;
class UWidget;
class USoundBase;

/**
 * HUD 왼쪽 포스트잇 "오늘의 할 일" (WBP_HUD_PostIt의 부모, 담당: UI 파트)
 * - 머리줄의 층 탭(B1 · 1층 · 2층 · 3층) 중 지금 보여 주는 층에 빨간 동그라미를 친다.
 * - 그 층 미션을 받은 수만큼 줄로 만든다. 층마다 미션 수가 달라서 Dynamic Entry Box를 쓴다.
 * - 사직서를 든 동안(SetHoldingLetter)은 층 탭 · 미션 목록 · 꼬리글 대신 탈출 체크리스트를 보여 준다.
 *   "분노 게이지 100 채우기"(100이 되면 줄을 긋는다) + 빨간 "사직서 들고 정문으로!". 종이도 시안처럼 좁아진다.
 * - 접었다 펼 수 있다(SetFolded). 접으면 제목 · 층 탭과 꼬리글("Tab: 펼치기 · 순위")만 남고 미션 목록 · 체크리스트가 숨는다.
 *   HUD가 Tab(순위 칸)과 같이 접고 편다. 게임은 접힌 채로 시작한다. (화면을 가리지 않게. 가까운 미션은 화살표가 알려 줌)
 */
UCLASS(Abstract)
class QUIT_API UQuitPostItWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 포스트잇 내용을 바꾼다. FloorIndex 층 탭에 동그라미를 치고, 그 층 미션을 위에서부터 보여 준다.
	 *  (층 번호: 0 = B1, 1 = 1층, 2 = 2층, 3 = 3층) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetTodoList(int32 FloorIndex, const TArray<FQuitTodoEntry>& Entries);

	/** 사직서를 들었는지에 따라 포스트잇을 바꾼다. 든 동안은 미션 목록 대신 탈출 체크리스트를 보여 준다.
	 *  (미션 목록은 지우지 않고 숨기기만 해서, 놓으면 보던 목록이 그대로 다시 나온다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetHoldingLetter(bool bHolding);

	/** 분노 게이지가 100이 됐는지. true면 체크리스트의 "분노 게이지 100 채우기"에 줄을 긋는다.
	 *  사직서를 안 든 동안에도 기억해 뒀다가, 들었을 때 바로 맞는 모양으로 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetAngerFull(bool bFull);

	/** 포스트잇을 접거나 편다. 접으면 제목 · 층 탭과 꼬리글만 남는다.
	 *  bPlayEffects: 펼 때 목록이 살짝 내려오며 나타나는 움직임과 접고 펴는 소리. 시작할 때 맞춰 두는 것처럼 조용히 바꿀 때는 false */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetFolded(bool bInFolded, bool bPlayEffects = true);

	/** 지금 접혀 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsFolded() const;

protected:
	/** 게임에서는 동그라미 없이, 미션 줄 없이 시작한다. 디자이너에서는 Preview Holding으로 체크리스트 모양을 미리 본다. */
	virtual void NativePreConstruct() override;

	/** 미션 줄 목록. 줄은 코드가 만든다. (WBP 안 이름: TodoList, Dynamic Entry Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> TodoList;

	/** "B1" 탭 (WBP 안 이름: TabB1, WBP_HUD_TodoTab) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> TabB1;

	/** "1층" 탭 (WBP 안 이름: Tab1F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> Tab1F;

	/** "2층" 탭 (WBP 안 이름: Tab2F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> Tab2F;

	/** "3층" 탭 (WBP 안 이름: Tab3F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> Tab3F;

	/** 꼬리글 "엘리베이터 · 곳곳 미션은 Tab에서" (WBP 안 이름: FooterText). 사직서를 든 동안 숨긴다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> FooterText;

	/** 종이 폭을 정하는 Size Box (WBP 안 이름: PaperSize). 사직서를 든 동안 HoldPaperWidth로 좁힌다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> PaperSize;

	/** 탈출 체크리스트 묶음 (WBP 안 이름: HoldChecklist, Vertical Box). 사직서를 든 동안만 보인다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> HoldChecklist;

	/** "분노 게이지 100 채우기" (WBP 안 이름: HoldAngerText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HoldAngerText;

	/** "분노 게이지 100 채우기" 위에 긋는 가로줄 (WBP 안 이름: HoldAngerStrike). 분노 게이지 100이면 보인다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> HoldAngerStrike;

	/** 사직서를 든 동안 종이 폭 (시안 320). 평소 폭은 WBP에서 PaperSize에 넣은 값을 그대로 쓴다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float HoldPaperWidth = 320.f;

	/** 체크리스트 글자색: 아직 못 함 (#2E260A, 미션 줄 평소 색과 같음) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor TodoColor = FLinearColor(FColor(46, 38, 10));

	/** 체크리스트 글자색: 다 함 (#6B5A1E, 미션 줄 완료 색과 같음) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor DoneColor = FLinearColor(FColor(107, 90, 30));

	/** 디자이너 미리보기: 사직서를 든 모양(탈출 체크리스트)으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHolding = false;

	/** 디자이너 미리보기: 분노 게이지 100(줄 그은 모양)으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewAngerFull = true;

	/** 디자이너 미리보기: 접힌 모양으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewFolded = false;

	/** 꼬리글: 접혔을 때 (펴는 법) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText FoldedFooterText = FText::FromString(TEXT("Tab: 펼치기 · 순위"));

	/** 꼬리글: 펼쳤을 때 (접는 법) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText UnfoldedFooterText = FText::FromString(TEXT("Tab: 접기"));

	/** 펼 때 소리. 비우면 안 난다. (예: SFX_UI_PaperOpen) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> UnfoldSound;

	/** 접을 때 소리. 비우면 안 난다. (예: SFX_UI_PaperClose) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> FoldSound;

private:
	/** FloorIndex 탭에만 동그라미를 친다. (범위 밖 숫자면 전부 끈다) */
	void SetFloorTab(int32 FloorIndex);

	/** 기억해 둔 상태(bHoldingLetter · bAngerFull · bFolded)대로 탭 · 목록 · 꼬리글 · 체크리스트 · 종이 폭을 바꾼다. */
	void ApplyHoldState();

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 지금 사직서를 든 모양인지 */
	bool bHoldingLetter = false;

	/** 분노 게이지가 100인지 (체크리스트 첫 줄에 줄을 긋는지) */
	bool bAngerFull = false;

	/** 지금 접혀 있는지. 게임은 접힌 채로 시작한다. (디자이너에서는 Preview Folded를 따름) */
	bool bFolded = true;

	/** 평소 종이 폭. 처음 한 번 PaperSize에서 읽어 둔다. (음수 = 아직 안 읽음, 0 = WBP에서 폭을 정하지 않음) */
	float NormalPaperWidth = -1.f;
};
