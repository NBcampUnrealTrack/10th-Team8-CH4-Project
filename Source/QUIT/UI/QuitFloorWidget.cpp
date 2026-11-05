#include "UI/QuitFloorWidget.h"
#include "Components/Border.h"

void UQuitFloorWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너에서도 PreviewFloor 칸이 켜진 모습으로 보이게 한다.
	SetFloor(PreviewFloor);
}

void UQuitFloorWidget::SetFloor(int32 FloorIndex)
{
	// 칸들을 층 번호 순서대로 담는다. (배열 0번 = B1, 3번 = 3층)
	const TArray<UBorder*> Cells = { CellB1.Get(), Cell1F.Get(), Cell2F.Get(), Cell3F.Get() };

	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		UBorder* Cell = Cells[Index];
		if (!Cell)
		{
			continue;
		}

		// 지금 층 칸이면 노란 배경, 아니면 거의 투명한 배경
		const bool bIsCurrent = (Index == FloorIndex);
		Cell->SetBrushColor(bIsCurrent ? ActiveCellColor : InactiveCellColor);

		// Border의 Content Color는 안에 든 Text 색에 곱해진다.
		// Text를 흰색으로 두면 여기서 정한 색이 그대로 보인다.
		Cell->SetContentColorAndOpacity(bIsCurrent ? ActiveTextColor : InactiveTextColor);
	}
}