#include "UI/QuitRankingWidget.h"

void UQuitRankingWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너일 때만 미리보기 정보로 채운다.
	// 게임에서는 빈 배열로 시작해서 줄을 모두 숨겨 두고, 진짜 정보가 오면 채운다.
	SetRanking(IsDesignTime() ? PreviewEntries : TArray<FQuitRankingEntry>());
}

void UQuitRankingWidget::SetRanking(const TArray<FQuitRankingEntry>& Entries)
{
	// 원본은 건드리지 않게 복사해서 게이지가 높은 순서로 정렬한다.
	// StableSort: 게이지가 같으면 들어온 순서를 그대로 지킨다.
	TArray<FQuitRankingEntry> Sorted = Entries;
	Sorted.StableSort([](const FQuitRankingEntry& A, const FQuitRankingEntry& B)
		{
			return A.Anger > B.Anger;
		});

	const TArray<UQuitRankingRowWidget*> Rows = { Row1.Get(), Row2.Get(), Row3.Get(), Row4.Get() };

	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		UQuitRankingRowWidget* Row = Rows[Index];
		if (!Row)
		{
			continue;
		}

		if (Sorted.IsValidIndex(Index))
		{
			// 순위는 1부터 시작한다.
			Row->SetEntry(Index + 1, Sorted[Index]);
			Row->ShowWidget();
		}
		else
		{
			// 사람이 4명보다 적으면 남는 줄은 숨긴다.
			Row->HideWidget();
		}
	}
}