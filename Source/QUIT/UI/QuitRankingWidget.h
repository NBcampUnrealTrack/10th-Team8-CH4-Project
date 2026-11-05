#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitRankingRowWidget.h"   // FQuitRankingEntry를 쓰려고
#include "QuitRankingWidget.generated.h"

/**
 * HUD의 "분노 게이지 순위" 칸 (WBP_HUD_Ranking의 부모, 담당: UI 파트)
 * - SetRanking에 사람들 정보를 넘기면 게이지가 높은 순서로 정렬해서 1 ~ 4줄에 채운다.
 * - 사람이 4명보다 적으면 남는 줄은 숨긴다.
 */
UCLASS(Abstract)
class QUIT_API UQuitRankingWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 순위를 다시 그린다. 순서 상관없이 넘기면 여기서 게이지 순으로 정렬한다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRanking(const TArray<FQuitRankingEntry>& Entries);

protected:
	/** 디자이너에서는 PreviewEntries로 미리보기를 그리고, 게임에서는 빈 상태로 시작한다. */
	virtual void NativePreConstruct() override;

	/** 1등 줄 (WBP 안 이름: Row1, WBP_HUD_RankingRow) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitRankingRowWidget> Row1;

	/** 2등 줄 (WBP 안 이름: Row2) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitRankingRowWidget> Row2;

	/** 3등 줄 (WBP 안 이름: Row3) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitRankingRowWidget> Row3;

	/** 4등 줄 (WBP 안 이름: Row4) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitRankingRowWidget> Row4;

	/** 에디터 미리보기용 정보. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TArray<FQuitRankingEntry> PreviewEntries;
};