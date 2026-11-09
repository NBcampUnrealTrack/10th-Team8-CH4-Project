// QuitPostItWidget.cpp
#include "UI/QuitPostItWidget.h"
#include "UI/QuitTodoTabWidget.h"
#include "Components/DynamicEntryBox.h"

void UQuitPostItWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너: 탭은 각 탭의 Preview Active, 줄은 Dynamic Entry Box의 미리보기 줄이 보인다. 여기서는 건드리지 않는다.
	if (IsDesignTime())
	{
		return;
	}

	// 게임: 아직 어느 층 미션도 안 받았으니 비워 둔다.
	SetFloorTab(INDEX_NONE);
	if (TodoList)
	{
		TodoList->Reset();
	}
}

void UQuitPostItWidget::SetTodoList(int32 FloorIndex, const TArray<FQuitTodoEntry>& Entries)
{
	SetFloorTab(FloorIndex);

	if (!TodoList)
	{
		return;
	}

	// 있던 줄을 치우고(줄 위젯은 버리지 않고 다음에 다시 쓴다), 미션 수만큼 줄을 만든다.
	// 줄 모양(WBP_HUD_TodoRow)은 WBP에서 TodoList의 Entry Widget Class로 정해 둔다.
	TodoList->Reset();
	for (const FQuitTodoEntry& Entry : Entries)
	{
		if (UQuitTodoRowWidget* Row = TodoList->CreateEntry<UQuitTodoRowWidget>())
		{
			Row->SetEntry(Entry);
		}
	}
}

void UQuitPostItWidget::SetFloorTab(int32 FloorIndex)
{
	// 층 번호 순서대로 (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층)
	const TArray<UQuitTodoTabWidget*> Tabs = { TabB1.Get(), Tab1F.Get(), Tab2F.Get(), Tab3F.Get() };
	for (int32 Index = 0; Index < Tabs.Num(); ++Index)
	{
		if (Tabs[Index])
		{
			Tabs[Index]->SetActive(Index == FloorIndex);
		}
	}
}