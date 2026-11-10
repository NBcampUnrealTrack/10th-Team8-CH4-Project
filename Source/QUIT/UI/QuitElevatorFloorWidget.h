// QuitElevatorFloorWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitElevatorFloorWidget.generated.h"

class UButton;
class UBorder;
class UTextBlock;
class UWidget;

// 층을 골랐을 때 알리는 이벤트. 고른 층을 같이 넘긴다. (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층)
// 층 줄 · 엘리베이터 창 · HUD가 같은 모양으로 쓴다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuitFloorSelected, int32, FloorIndex);

/**
 * 엘리베이터 창의 층 줄 하나 (WBP_HUD_ElevatorFloor의 부모, 담당: UI 파트)
 * - 동그란 층 버튼 + 층 이름 · 설명 + 꼬리표(현재 층 · 사직서 · 정문)를 한 줄로 보여 준다.
 * - 줄 전체가 버튼이다. 마우스를 올리면 파랗게 바뀌고, 클릭하면 OnFloorClicked를 방송한다.
 * - 지금 층이면 금색 동그라미 + "현재 층" 꼬리표. 지금 층 줄과 잠긴 줄은 마우스를 올려도, 눌러도 반응하지 않는다.
 * - 번호 · 이름 · 설명 · 정문 꼬리표는 줄을 놓은 곳(WBP_HUD_Elevator)의 Details에서 줄마다 정한다.
 *   몇 층 줄인지(FloorIndex)는 엘리베이터 창이 줄 이름을 보고 정해 준다.
 */
UCLASS(Abstract)
class QUIT_API UQuitElevatorFloorWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 줄이 클릭되면 방송된다. (지금 층 · 잠김이면 방송하지 않음) 엘리베이터 창이 바인딩한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitFloorSelected OnFloorClicked;

	/** 몇 층 줄인지 정한다. (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층) 엘리베이터 창이 부른다. */
	void SetFloorIndex(int32 InFloorIndex);

	/** 몇 층 줄인지 */
	int32 GetFloorIndex() const { return FloorIndex; }

	/** 지금 층인지 · 사직서가 이 층에 있는지에 맞게 다시 칠한다. */
	void SetFloorState(bool bInCurrent, bool bInHasLetter);

	/** 줄을 잠그거나 푼다. 잠기면 흐려지고 눌러도 반응하지 않는다. (누가 엘리베이터를 잡고 있을 때) */
	void SetLocked(bool bInLocked);

	/** 마우스 올림 표시를 지운다. 창이 닫힐 때 엘리베이터 창이 부른다. */
	void ClearHover();

protected:
	/** 게임에서만 한 번 불린다. 버튼의 클릭 · 마우스 올림 · 내림을 연결한다. */
	virtual void NativeOnInitialized() override;

	/** 디자이너와 게임 둘 다에서 불린다. 줄마다 정한 글자를 넣고, 디자이너에서는 미리보기 상태로 칠한다. */
	virtual void NativePreConstruct() override;

	/** 줄 전체를 덮는 버튼. 모양은 그리지 않고 클릭 · 마우스 올림만 받는다. (WBP 안 이름: RowButton, 루트) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RowButton;

	/** 줄 바탕. 상태마다 색이 바뀐다. (WBP 안 이름: RowFill) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> RowFill;

	/** 마우스를 올렸을 때만 보이는 파란 테두리 (WBP 안 이름: RowOutline) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> RowOutline;

	/** 동그라미 바깥 원 = 테두리 색. 안쪽 여백이 테두리 두께가 된다. (WBP 안 이름: CircleRing) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CircleRing;

	/** 동그라미 안쪽 원 = 채우기 색 (WBP 안 이름: CircleFill) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CircleFill;

	/** 동그라미 안 글자: "3" / "B1" (WBP 안 이름: NumberText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NumberText;

	/** 층 이름: "3층" (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** 층 설명: "부장실 · 회의실 4개 · 화장실". 없어도 된다. (WBP 안 이름: DescText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescText;

	/** "현재 층" 꼬리표. 없어도 된다. (WBP 안 이름: CurrentTag) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CurrentTag;

	/** "사직서" 꼬리표. 없어도 된다. (WBP 안 이름: LetterTag) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LetterTag;

	/** "정문" 꼬리표. 없어도 된다. (WBP 안 이름: GateTag) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> GateTag;

	/** 동그라미 안 글자 (예: "3", "B1") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText NumberLabel = FText::FromString(TEXT("1"));

	/** 층 이름 (예: "3층", "지하 1층") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText FloorName = FText::FromString(TEXT("1층"));

	/** 층 설명 (예: "부장실 · 회의실 4개 · 화장실") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText FloorDesc;

	/** 정문이 있는 층이면 체크 → "정문" 꼬리표를 늘 보여 준다. (1층) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bHasGate = false;

	/** 줄 바탕: 평소 (흰색 45%) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor RowColor = FLinearColor(1.f, 1.f, 1.f, 0.45f);

	/** 줄 바탕: 지금 층 (흰색 30%) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor CurrentRowColor = FLinearColor(1.f, 1.f, 1.f, 0.3f);

	/** 줄 바탕: 마우스를 올렸을 때 (파랑 #2F6FDE 18%) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverRowColor = FLinearColor(FColor(47, 111, 222, 46));

	/** 동그라미 평소: 테두리 #7B838E · 채우기 #E8EBEF · 글자 #1E2228 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor RingColor = FLinearColor(FColor(123, 131, 142));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor FillColor = FLinearColor(FColor(232, 235, 239));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NumberColor = FLinearColor(FColor(30, 34, 40));

	/** 동그라미 지금 층: 테두리 #FFB020 · 채우기 #F2E0B5 · 글자 #6B4A00 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor CurrentRingColor = FLinearColor(FColor(255, 176, 32));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor CurrentFillColor = FLinearColor(FColor(242, 224, 181));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor CurrentNumberColor = FLinearColor(FColor(107, 74, 0));

	/** 동그라미 마우스 올림: 테두리 #1F4FA8 · 채우기 #4F88EA · 글자 흰색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverRingColor = FLinearColor(FColor(31, 79, 168));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverFillColor = FLinearColor(FColor(79, 136, 234));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HoverNumberColor = FLinearColor::White;

	/** 동그라미 테두리 두께: 평소 / 지금 층 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float RingWidth = 3.f;

	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float CurrentRingWidth = 4.f;

	/** 잠겼을 때 줄 투명도 (0 ~ 1) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LockedOpacity = 0.45f;

	/** 디자이너 미리보기: 지금 층 / 사직서 있음 / 마우스 올림 / 잠김 모습으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewCurrent = false;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHasLetter = false;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHovered = false;

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewLocked = false;

private:
	/** 버튼이 눌렸을 때: 고를 수 있는 줄이면 OnFloorClicked를 방송한다. */
	UFUNCTION()
	void HandleClicked();

	/** 마우스가 줄에 올라왔을 때 / 나갔을 때 */
	UFUNCTION()
	void HandleHovered();

	UFUNCTION()
	void HandleUnhovered();

	/** 지금 층도 아니고 잠기지도 않았으면 true (마우스 올림 표시 · 클릭을 받는 줄) */
	bool CanSelect() const;

	/** 상태(지금 층 · 사직서 · 마우스 올림 · 잠김)에 맞게 바탕 · 테두리 · 동그라미 · 꼬리표를 칠한다. */
	void ApplyState();

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 몇 층 줄인지 (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층) */
	int32 FloorIndex = 1;

	/** 지금 층인지 */
	bool bCurrent = false;

	/** 사직서가 이 층에 있는지 */
	bool bHasLetter = false;

	/** 마우스가 올라가 있는지 */
	bool bHovered = false;

	/** 잠겼는지 */
	bool bLocked = false;
};