#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitRankingRowWidget.generated.h"

class UTextBlock;
class UImage;
class UProgressBar;
class UWidget;

/**
 * 분노 게이지 순위 한 줄에 들어갈 정보 (담당: UI 파트)
 * 다른 코드는 이 구조체를 사람 수만큼 채워서 HUD의 SetRanking에 넘기면 된다.
 */
USTRUCT(BlueprintType)
struct FQuitRankingEntry
{
	GENERATED_BODY()

	/** 닉네임 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText PlayerName;

	/** 분노 게이지 (0 ~ 100) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 Anger = 0;

	/** 자리 색. 점과 작은 막대를 이 색으로 칠한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FLinearColor SeatColor = FLinearColor::White;

	/** 나인지. 맞으면 이름 옆에 "(나)"를 켠다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bIsMe = false;

	/** 사직서를 들고 있는지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bHasLetter = false;

	/** 스턴 중인지 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bIsStunned = false;
};

/**
 * 분노 게이지 순위의 한 줄 (WBP_HUD_RankingRow의 부모, 담당: UI 파트)
 * 순위 · 자리 색 점 · 닉네임 · (나) · 사직서/스턴 표시 · 값 · 작은 막대를 보여 준다.
 */
UCLASS(Abstract)
class QUIT_API UQuitRankingRowWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 이 줄에 순위와 한 사람의 정보를 채운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetEntry(int32 Rank, const FQuitRankingEntry& Entry);

protected:
	/** 순위 숫자 (WBP 안 이름: RankText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RankText;

	/** 자리 색 점 (WBP 안 이름: ColorDot) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ColorDot;

	/** 닉네임 (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** 분노 게이지 값 (WBP 안 이름: ValueText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ValueText;

	/** 작은 막대 (WBP 안 이름: MiniBar) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> MiniBar;

	/** "(나)" 표시. 없어도 된다. (WBP 안 이름: MeText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MeText;

	/** 사직서 표시. 없어도 된다. (WBP 안 이름: LetterBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LetterBadge;

	/** 스턴 표시. 없어도 된다. (WBP 안 이름: StunBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StunBadge;

private:
	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);
};