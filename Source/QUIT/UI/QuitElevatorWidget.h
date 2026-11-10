// QuitElevatorWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitElevatorFloorWidget.h"     // FOnQuitFloorSelected를 쓰려고
#include "QuitElevatorWidget.generated.h"

class UTextBlock;

/**
 * 엘리베이터 층 선택 창 (WBP_HUD_Elevator의 부모, 담당: UI 파트)
 * - 3층 · 2층 · 1층 · B1 줄을 보여 주고, 마우스로 고른 층을 OnFloorSelected로 방송한다.
 * - 지금 층에는 "현재 층", 사직서가 있는 층에는 "사직서" 꼬리표를 붙인다. (SetFloors)
 * - 누가 엘리베이터를 잡고 있으면(SetLocked) 잠김 카드 "깃충돌러가 엘리베이터를 잡고 있어요 · 4초"를 띄우고 줄을 잠근다.
 *   남은 초는 창이 세고, 시간이 다 되면 저절로 풀린다.
 * - 열고 닫는 건 HUD가 한다. (트리거 박스에 들어가면 열림 · 나가면 닫힘)
 * - 창은 클릭을 받는다. 줄이 아닌 창 바탕을 눌러도 클릭이 게임(몸통 박치기)으로 새지 않게 여기서 막는다.
 */
UCLASS(Abstract)
class QUIT_API UQuitElevatorWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 층을 고르면 방송된다. (지금 층 · 잠긴 줄은 줄이 먼저 걸러서 안 옴) HUD가 바인딩한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitFloorSelected OnFloorSelected;

	/** 지금 층 · 사직서가 있는 층 표시를 바꾼다. 모르거나 없으면 -1 (예: 사직서가 아직 안 나왔을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetFloors(int32 InCurrentFloor, int32 InLetterFloor);

	/** 창을 연다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenPanel();

	/** 창을 닫는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClosePanel();

	/** 창이 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsOpen() const;

	/** 누가 엘리베이터를 잡고 있다고 표시한다. 잠김 카드를 띄우고 줄을 잠근다.
	 *  Seconds가 지나면 저절로 풀린다. 창이 닫혀 있어도 기억해 뒀다가 열 때 남은 초로 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetLocked(const FText& HolderName, float Seconds);

	/** 잠김을 바로 푼다. (잡고 있던 사람이 중간에 손을 뗐을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearLock();

	/** 지금 잠겨 있으면 true (시간이 다 됐으면 false) */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsLocked() const;

	/** 창은 클릭을 받아야 해서 Visible로 켠다. (부모 기본은 클릭이 통과하는 SelfHitTestInvisible) */
	virtual void ShowWidget() override;

protected:
	/** 게임에서만 한 번 불린다. 줄 4개의 클릭 이벤트를 연결한다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너와 게임 둘 다에서 불린다. 줄마다 몇 층인지 정해 주고, 디자이너에서는 미리보기 층 · 잠김으로 칠한다. */
	virtual void NativePreConstruct() override;

	/** 잠겨 있는 동안 남은 초를 줄이고, 다 되면 잠김을 푼다. (창이 보일 때만 돈다) */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 창 바탕을 눌렀을 때 클릭을 여기서 끝낸다. (게임으로 안 넘김) */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** 지하 1층 줄 (WBP 안 이름: FloorB1Row) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitElevatorFloorWidget> FloorB1Row;

	/** 1층 줄 (WBP 안 이름: Floor1Row) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitElevatorFloorWidget> Floor1Row;

	/** 2층 줄 (WBP 안 이름: Floor2Row) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitElevatorFloorWidget> Floor2Row;

	/** 3층 줄 (WBP 안 이름: Floor3Row) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitElevatorFloorWidget> Floor3Row;

	/** 잠김 카드. 잠겼을 때만 보인다. (WBP 안 이름: LockCard) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> LockCard;

	/** 잠김 카드 글자: "깃충돌러가 엘리베이터를 잡고 있어요 · 4초" (WBP 안 이름: LockText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LockText;

	/** 잠김 글자 모양. {0} = 이름, {1} = 이/가 (받침 따라 저절로), {2} = 남은 초 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LockFormat = FText::FromString(TEXT("{0}{1} 엘리베이터를 잡고 있어요 · {2}초"));

	/** 디자이너 미리보기: 창을 보이게. WBP_HUD에 놓은 창은 꺼 두면 HUD 디자이너를 안 가린다. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewOpen = true;

	/** 디자이너 미리보기: 지금 층 (0 = B1 ~ 3 = 3층) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	int32 PreviewCurrentFloor = 2;

	/** 디자이너 미리보기: 사직서가 있는 층 (-1 = 없음) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	int32 PreviewLetterFloor = 2;

	/** 디자이너 미리보기: 잠긴 모습으로 보기 · 잡고 있는 사람 · 남은 초. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewLocked = false;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewHolderName = FText::FromString(TEXT("깃충돌러"));

	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0"))
	int32 PreviewLockSeconds = 4;

private:
	/** 줄이 클릭되었을 때: 그대로 OnFloorSelected로 알린다. */
	UFUNCTION()
	void HandleFloorClicked(int32 FloorIndex);

	/** 줄 4개를 층 번호 순서대로 (배열 0번 = B1, 3번 = 3층) */
	TArray<UQuitElevatorFloorWidget*> GetRows() const;

	/** 기억해 둔 지금 층 · 사직서 층으로 줄 4개를 칠한다. */
	void ApplyFloors();

	/** 잠김 카드를 보이거나 숨기고, 줄 4개를 잠그거나 푼다. */
	void ApplyLock();

	/** 남은 시간을 다시 재서 글자를 바꾸고, 다 됐으면 잠김을 푼다. */
	void UpdateLockCountdown();

	/** 잠김 글자를 바꾼다. 남은 초가 바뀔 때만 다시 쓴다. */
	void SetLockSeconds(int32 Seconds);

	/** 지금 게임 시각(초). 월드가 없으면 0 */
	double GetNow() const;

	/** 이름 뒤에 붙일 조사: 마지막 글자에 받침이 있으면 "이", 없으면 "가" (한글이 아니면 "가") */
	static FString SubjectParticle(const FString& Name);

	/** 지금 층 (-1 = 모름) */
	int32 CurrentFloor = INDEX_NONE;

	/** 사직서가 있는 층 (-1 = 없음) */
	int32 LetterFloor = INDEX_NONE;

	/** 열려 있는지 */
	bool bOpen = false;

	/** 잠겨 있는지 */
	bool bLockActive = false;

	/** 잡고 있는 사람 이름 */
	FText LockHolderName;

	/** 잠김이 풀리는 게임 시각(초). 남은 시간 대신 끝나는 시각을 기억해서, 창이 닫혀 있던 동안 지난 시간도 맞게 센다. */
	double LockEndTime = 0.0;

	/** 지금 글자에 들어가 있는 남은 초. -1이면 아직 안 씀 */
	int32 ShownLockSeconds = -1;
};