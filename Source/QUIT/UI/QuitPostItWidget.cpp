// QuitPostItWidget.cpp
#include "UI/QuitPostItWidget.h"
#include "UI/QuitTodoTabWidget.h"
#include "Components/DynamicEntryBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

void UQuitPostItWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 디자이너: 탭은 각 탭의 Preview Active, 줄은 Dynamic Entry Box의 미리보기 줄이 보인다.
	// Preview Holding을 켜면 사직서를 든 모양(탈출 체크리스트)으로 바꿔서 본다.
	if (IsDesignTime())
	{
		bHoldingLetter = bPreviewHolding;
		bAngerFull = bPreviewAngerFull;
		ApplyHoldState();
		return;
	}

	// 게임: 아직 어느 층 미션도 안 받았으니 비워 둔다.
	SetFloorTab(INDEX_NONE);
	if (TodoList)
	{
		TodoList->Reset();
	}

	// 기억해 둔 상태(처음엔 사직서 없음)로 맞춘다. → 시작하면 체크리스트가 숨고 미션 목록 자리가 보인다.
	ApplyHoldState();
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
	// 사직서를 든 동안 목록을 받아도 그대로 채워 둔다. (숨겨져 있다가 놓으면 바로 보인다)
	TodoList->Reset();
	for (const FQuitTodoEntry& Entry : Entries)
	{
		if (UQuitTodoRowWidget* Row = TodoList->CreateEntry<UQuitTodoRowWidget>())
		{
			Row->SetEntry(Entry);
		}
	}
}

void UQuitPostItWidget::SetHoldingLetter(bool bHolding)
{
	bHoldingLetter = bHolding;
	ApplyHoldState();
}

void UQuitPostItWidget::SetAngerFull(bool bFull)
{
	bAngerFull = bFull;
	ApplyHoldState();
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

void UQuitPostItWidget::ApplyHoldState()
{
	// 평소 종이 폭은 처음 한 번만 읽어 둔다. (든 동안 좁혔다가 놓으면 이 폭으로 되돌린다)
	// 폭을 바꾸기 전에 읽어야 해서, 폭을 바꾸는 이 함수 맨 앞에서 읽는다. (HUD가 먼저 불러도 안전하게)
	if (PaperSize && NormalPaperWidth < 0.f)
	{
		NormalPaperWidth = PaperSize->GetWidthOverride();
	}

	// 사직서를 든 동안: 층 탭 · 미션 목록 · 꼬리글을 숨기고 탈출 체크리스트를 보인다.
	// 제목 "오늘의 할 일"은 둘 다에서 그대로 쓴다.
	const bool bShowTodo = !bHoldingLetter;
	SetShown(TabB1, bShowTodo);
	SetShown(Tab1F, bShowTodo);
	SetShown(Tab2F, bShowTodo);
	SetShown(Tab3F, bShowTodo);
	SetShown(TodoList, bShowTodo);
	SetShown(FooterText, bShowTodo);
	SetShown(HoldChecklist, bHoldingLetter);

	// "분노 게이지 100 채우기": 100이면 줄을 긋고 흐리게 한다. (미션 줄의 완료 모양과 같게)
	if (HoldAngerText)
	{
		HoldAngerText->SetColorAndOpacity(FSlateColor(bAngerFull ? DoneColor : TodoColor));
	}
	SetShown(HoldAngerStrike, bAngerFull);

	// 종이 폭: 든 동안은 시안처럼 좁게. 내용이 두 줄뿐이라 평소 폭이면 빈 종이가 많이 남는다.
	if (PaperSize)
	{
		if (bHoldingLetter)
		{
			PaperSize->SetWidthOverride(HoldPaperWidth);
		}
		else if (NormalPaperWidth > 0.f)
		{
			PaperSize->SetWidthOverride(NormalPaperWidth);
		}
		else
		{
			// WBP에서 폭을 정하지 않았으면(0) 원래대로 내용만큼의 폭으로 둔다.
			PaperSize->ClearWidthOverride();
		}
	}
}

void UQuitPostItWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
