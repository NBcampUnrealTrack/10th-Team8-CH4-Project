#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitFloorWidget.generated.h"

class UBorder;

/**
 * HUD의 "현재 층" 칸 (WBP_HUD_Floor의 부모, 담당: UI 파트)
 * - B1 · 1 · 2 · 3 네 칸 중 지금 층 칸만 노란색으로 켠다.
 * - 층 번호: 0 = 지하 1층, 1 = 1층, 2 = 2층, 3 = 3층
 *   (나중에 팀 공용 층 enum이 생기면 그걸로 바꾼다)
 */
UCLASS(Abstract)
class QUIT_API UQuitFloorWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 지금 층을 표시한다. (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetFloor(int32 FloorIndex);

protected:
	/** 디자이너 미리보기에서도 PreviewFloor 칸이 켜져 보이게 한다. */
	virtual void NativePreConstruct() override;

	/** B1 칸. WBP 안에 "CellB1"이라는 이름의 Border가 있어야 한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CellB1;

	/** 1층 칸 (Border 이름: Cell1F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Cell1F;

	/** 2층 칸 (Border 이름: Cell2F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Cell2F;

	/** 3층 칸 (Border 이름: Cell3F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Cell3F;

	/** 에디터 미리보기에서 켜 둘 층. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	int32 PreviewFloor = 2;

	/** 지금 층 칸의 배경색 (노랑 #FFB020) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ActiveCellColor = FLinearColor(FColor(255, 176, 32));

	/** 나머지 칸의 배경색 (거의 투명한 흰색) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor InactiveCellColor = FLinearColor(1.f, 1.f, 1.f, 0.06f);

	/** 지금 층 칸의 글자색 (진한 갈색 #2A1E00) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ActiveTextColor = FLinearColor(FColor(42, 30, 0));

	/** 나머지 칸의 글자색 (회색 #7D8794) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor InactiveTextColor = FLinearColor(FColor(125, 135, 148));
};