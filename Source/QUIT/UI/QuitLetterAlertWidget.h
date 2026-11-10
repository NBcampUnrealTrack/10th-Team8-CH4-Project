#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitLetterAlertWidget.generated.h"

class UBorder;
class UTextBlock;

/**
 * HUD의 "사직서 위치 알림" 칸 (WBP_HUD_LetterAlert의 부모, 담당: UI 파트)
 * 상태는 다섯 가지다.
 * - 아직 사직서가 안 나옴: 숨김 (게임 시작 때 자동으로 숨김, 다시 숨길 때는 HideWidget)
 * - 처음 나타남: ShowLetterAppeared (예: "사직서가 2층 사무실에 나타났어요")
 * - 바닥에 떨어져 있음: ShowLetterOnFloor
 * - 다른 사람이 들고 있음: ShowLetterHolder (어두운 바탕)
 * - 내가 들고 있음: ShowMyLetter (노란 바탕)
 * 층 번호: 0 = 지하 1층, 1 = 1층, 2 = 2층, 3 = 3층. 몇 층인지 모르면 -1을 넘긴다. (층 글자를 빼고 보여 준다)
 */
UCLASS(Abstract)
class QUIT_API UQuitLetterAlertWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 사직서가 처음 나타났을 때 (예: "사직서가 2층 사무실에 나타났어요") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterAppeared(int32 FloorIndex);

	/** 사직서가 바닥에 떨어져 있을 때 (예: "사직서가 2층 바닥에 떨어져 있어요") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterOnFloor(int32 FloorIndex);

	/** 다른 회사원이 들고 있을 때 (예: "사직서 · 깃충돌러가 들고 있음 · 2층") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterHolder(const FText& HolderName, int32 FloorIndex);

	/** 내가 들고 있을 때. 노란 바탕으로 바뀐다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowMyLetter();

protected:
	/** 게임이 시작되면 숨겨 둔다. 사직서가 나오기 전에는 보일 필요가 없어서. */
	virtual void NativeOnInitialized() override;

	/** 알약 모양 바탕. WBP 안에 "PillBorder"라는 이름의 Border가 있어야 한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> PillBorder;

	/** 알림 문장. WBP 안에 "AlertText"라는 이름의 Text가 있어야 한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AlertText;

	/** 사직서가 처음 나타나는 곳 ("2층 사무실에 나타났어요"의 "사무실") */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText AppearPlace = FText::FromString(TEXT("사무실"));

	/** 평소 바탕색 (어두운 남색, HUD 다른 칸과 같은 색) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalPillColor = FLinearColor(0.06f, 0.07f, 0.09f, 0.86f);

	/** 내가 들고 있을 때 바탕색 (노랑 #F5B82E) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor MyPillColor = FLinearColor(FColor(245, 184, 46));

	/** 평소 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalTextColor = FLinearColor::White;

	/** 내가 들고 있을 때 글자색 (진한 갈색 #2A1E00) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor MyTextColor = FLinearColor(FColor(42, 30, 0));

private:
	/** 문장 · 바탕색 · 글자색을 한 번에 바꾸고, 숨겨져 있었으면 다시 보이게 한다. */
	void ApplyAlert(const FString& Message, bool bIsMine);
};