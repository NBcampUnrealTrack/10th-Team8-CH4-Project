// QuitElevatorWidget.cpp
#include "UI/QuitElevatorWidget.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void UQuitElevatorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 줄이 클릭되면 HandleFloorClicked가 불리게 연결한다.
	for (UQuitElevatorFloorWidget* Row : GetRows())
	{
		if (Row)
		{
			Row->OnFloorClicked.AddDynamic(this, &UQuitElevatorWidget::HandleFloorClicked);
		}
	}
}

void UQuitElevatorWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 줄마다 몇 층인지 정해 준다. (줄 이름 FloorB1Row ~ Floor3Row 순서 = 0 ~ 3)
	const TArray<UQuitElevatorFloorWidget*> Rows = GetRows();
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		if (Rows[Index])
		{
			Rows[Index]->SetFloorIndex(Index);
		}
	}

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 층 · 잠김으로 칠하고, Preview Open을 끄면 숨긴다.
		SetFloors(PreviewCurrentFloor, PreviewLetterFloor);
		bLockActive = bPreviewLocked;
		LockHolderName = PreviewHolderName;
		ShownLockSeconds = -1;
		ApplyLock();
		SetLockSeconds(PreviewLockSeconds);
		SetVisibility(bPreviewOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		return;
	}

	// 게임: 기억해 둔 층 · 잠김으로 다시 칠하고, 닫혀 있으면 숨긴다.
	ApplyFloors();
	ApplyLock();
	if (!bOpen)
	{
		HideWidget();
	}
}

void UQuitElevatorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 디자이너 미리보기는 멈춰 있게 둔다.
	if (!IsDesignTime())
	{
		UpdateLockCountdown();
	}
}

void UQuitElevatorWidget::SetFloors(int32 InCurrentFloor, int32 InLetterFloor)
{
	CurrentFloor = InCurrentFloor;
	LetterFloor = InLetterFloor;
	ApplyFloors();
}

void UQuitElevatorWidget::OpenPanel()
{
	const bool bWasOpen = bOpen;
	bOpen = true;

	// 닫혀 있던 동안 잠김 시간이 지났을 수 있으니, 보이기 전에 다시 잰다.
	UpdateLockCountdown();
	ShowWidget();

	// 닫혀 있다가 열릴 때: 살짝 작고 아래에 있다가 톡 튀어나온다.
	if (!bWasOpen)
	{
		PlayMotion(this, 0.2f, 0.f, 0.94f, FVector2D(0.f, 16.f), 0.f, EQuitMotionEase::OutBack);
	}
}

void UQuitElevatorWidget::ClosePanel()
{
	bOpen = false;

	// 다음에 열 때 마우스 올림 표시가 남아 있지 않게 지운다.
	for (UQuitElevatorFloorWidget* Row : GetRows())
	{
		if (Row)
		{
			Row->ClearHover();
		}
	}

	HideWidget();
}

bool UQuitElevatorWidget::IsOpen() const
{
	return bOpen;
}

void UQuitElevatorWidget::SetLocked(const FText& HolderName, float Seconds)
{
	LockHolderName = HolderName;
	LockEndTime = GetNow() + FMath::Max(Seconds, 0.f);
	bLockActive = true;
	ShownLockSeconds = -1;   // 이름이 바뀌었을 수 있으니 글자를 새로 쓰게 한다.

	ApplyLock();
	UpdateLockCountdown();
}

void UQuitElevatorWidget::ClearLock()
{
	bLockActive = false;
	ApplyLock();
}

bool UQuitElevatorWidget::IsLocked() const
{
	// 창이 닫혀 있으면 Tick이 안 돌아서 bLockActive가 남아 있을 수 있다. 끝나는 시각으로 한 번 더 본다.
	return bLockActive && (LockEndTime > GetNow());
}

void UQuitElevatorWidget::ShowWidget()
{
	SetVisibility(ESlateVisibility::Visible);
}

FReply UQuitElevatorWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);

	// 줄(버튼)이 아닌 창 바탕을 눌렀을 때만 여기까지 온다. 받아서 끝내야 게임으로 안 넘어간다.
	return FReply::Handled();
}

void UQuitElevatorWidget::HandleFloorClicked(int32 FloorIndex)
{
	OnFloorSelected.Broadcast(FloorIndex);
}

TArray<UQuitElevatorFloorWidget*> UQuitElevatorWidget::GetRows() const
{
	return { FloorB1Row.Get(), Floor1Row.Get(), Floor2Row.Get(), Floor3Row.Get() };
}

void UQuitElevatorWidget::ApplyFloors()
{
	for (UQuitElevatorFloorWidget* Row : GetRows())
	{
		if (Row)
		{
			const int32 Floor = Row->GetFloorIndex();
			Row->SetFloorState(Floor == CurrentFloor, Floor == LetterFloor);
		}
	}
}

void UQuitElevatorWidget::ApplyLock()
{
	// 잠김 카드: 잠겼을 때만 보인다.
	if (LockCard)
	{
		LockCard->SetVisibility(bLockActive ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	// 줄: 잠기면 흐려지고 눌러도 반응하지 않는다. (줄의 SetLocked)
	for (UQuitElevatorFloorWidget* Row : GetRows())
	{
		if (Row)
		{
			Row->SetLocked(bLockActive);
		}
	}
}

void UQuitElevatorWidget::UpdateLockCountdown()
{
	if (!bLockActive)
	{
		return;
	}

	// 시간이 다 되면 저절로 풀린다.
	const double Remaining = LockEndTime - GetNow();
	if (Remaining <= 0.0)
	{
		ClearLock();
		return;
	}

	// 남은 초는 올림해서 보여 준다. (3.2초 남았으면 "4초")
	SetLockSeconds(FMath::CeilToInt32(Remaining));
}

void UQuitElevatorWidget::SetLockSeconds(int32 Seconds)
{
	if (!LockText || Seconds == ShownLockSeconds)
	{
		return;
	}

	ShownLockSeconds = Seconds;
	const FText Particle = FText::FromString(SubjectParticle(LockHolderName.ToString()));
	LockText->SetText(FText::Format(LockFormat, LockHolderName, Particle, FText::AsNumber(Seconds)));
}

double UQuitElevatorWidget::GetNow() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

FString UQuitElevatorWidget::SubjectParticle(const FString& Name)
{
	// 한글 완성형(가 ~ 힣)은 (글자 - '가') % 28 이 0이 아니면 받침이 있다.
	// 예: "깃충돌러"(러, 받침 없음) → "가" / "TIL장인"(인, 받침 ㄴ) → "이"
	if (!Name.IsEmpty())
	{
		const TCHAR Last = Name[Name.Len() - 1];
		if (Last >= 0xAC00 && Last <= 0xD7A3 && (Last - 0xAC00) % 28 != 0)
		{
			return TEXT("이");
		}
	}
	return TEXT("가");
}