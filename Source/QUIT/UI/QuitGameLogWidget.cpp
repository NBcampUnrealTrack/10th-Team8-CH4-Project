// QuitGameLogWidget.cpp
#include "UI/QuitGameLogWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리

void UQuitGameLogWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 5줄을 모두 켠다. 줄마다 Details에 넣은 Preview 값이 보이고, 흐려지는 정도만 여기서 맞춘다.
		const TArray<UQuitGameLogRowWidget*> Rows = GetRows();
		for (int32 Index = 0; Index < Rows.Num(); ++Index)
		{
			if (Rows[Index])
			{
				Rows[Index]->SetRenderOpacity(GetRowOpacity(Index));
				Rows[Index]->ShowWidget();
			}
		}
		return;
	}

	// 게임: 로그 없이 시작한다. (줄을 모두 숨김)
	Entries.Reset();
	Refresh();
}

void UQuitGameLogWidget::AddLog(const FQuitLogEntry& Entry)
{
	// 새 로그를 맨 앞(맨 위 줄)에 넣고, 5줄이 넘으면 가장 오래된 것부터 버린다.
	Entries.Insert(Entry, 0);
	if (Entries.Num() > MaxRows)
	{
		Entries.SetNum(MaxRows);
	}
	Refresh();
	PlayUISound(AddSound);

	// 새 로그(맨 위 줄)는 왼쪽에서 밀려 들어온다. 줄마다 흐린 정도(투명도)가 정해져 있어서 자리만 움직인다.
	PlayMotion(Row1, 0.24f, 0.f, 1.f, FVector2D(-40.f, 0.f), -1.f);
}

void UQuitGameLogWidget::ClearLog()
{
	Entries.Reset();
	Refresh();
}

void UQuitGameLogWidget::Refresh()
{
	const TArray<UQuitGameLogRowWidget*> Rows = GetRows();

	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		UQuitGameLogRowWidget* Row = Rows[Index];
		if (!Row)
		{
			continue;
		}

		if (Entries.IsValidIndex(Index))
		{
			Row->SetEntry(Entries[Index]);
			// 아래 줄(오래된 로그)일수록 조금씩 흐리게
			Row->SetRenderOpacity(GetRowOpacity(Index));
			Row->ShowWidget();
		}
		else
		{
			// 로그가 5개보다 적으면 남는 줄은 숨긴다.
			Row->HideWidget();
		}
	}
}

TArray<UQuitGameLogRowWidget*> UQuitGameLogWidget::GetRows() const
{
	return { Row1.Get(), Row2.Get(), Row3.Get(), Row4.Get(), Row5.Get() };
}

float UQuitGameLogWidget::GetRowOpacity(int32 Index) const
{
	return FMath::Clamp(1.f - FadePerRow * Index, 0.f, 1.f);
}