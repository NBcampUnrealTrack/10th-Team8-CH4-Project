// QuitTodoRowWidget.cpp
#include "UI/QuitTodoRowWidget.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void UQuitTodoRowWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (!IsDesignTime())
	{
		// 게임: 내용은 포스트잇(QuitPostItWidget)이 SetEntry로 채운다.
		return;
	}

	// 디자이너: Preview State에 맞는 시안 예시로 채운다.
	FQuitTodoEntry Preview;
	Preview.State = PreviewState;
	switch (PreviewState)
	{
	case EQuitTodoState::Ready:
		Preview.Number = 12;
		Preview.Title = FText::FromString(TEXT("중요 서류 파쇄하기"));
		Preview.Score = 20;
		Preview.SubText = FText::FromString(TEXT("서류 들고 있음 → 파쇄기로!"));
		break;

	case EQuitTodoState::Done:
		Preview.Number = 11;
		Preview.Title = FText::FromString(TEXT("복합기 종이 걸리게 하기"));
		Preview.Score = 10;
		Preview.SubText = FText::FromString(TEXT("깃충돌러 완료"));
		Preview.ReopenSeconds = 40.f;
		break;

	default:
		Preview.Number = 9;
		Preview.Title = FText::FromString(TEXT("콘센트에 액체 흘리기"));
		Preview.Score = 20;
		Preview.SubText = FText::FromString(TEXT("음료수 필요 · 1층 자판기"));
		break;
	}
	SetEntry(Preview);
}

void UQuitTodoRowWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 디자이너 미리보기는 멈춰 있게 하고, 완료(카운트다운 중)가 아니면 할 일이 없다.
	if (IsDesignTime() || Entry.State != EQuitTodoState::Done || ReopenAtTime <= 0.0)
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 남은 초 = 다시 열리는 시각 - 지금. 빼 나가지 않고 매번 새로 계산해서, 숨어 있던 동안 지난 시간도 들어간다.
	const int32 SecondsBefore = FMath::CeilToInt(Entry.ReopenSeconds);
	Entry.ReopenSeconds = FMath::Max(static_cast<float>(ReopenAtTime - World->GetTimeSeconds()), 0.f);

	if (Entry.ReopenSeconds <= 0.f)
	{
		// 다시 열림: 평소 모양으로 돌아간다. 작은 글씨("깃충돌러 완료")는 이제 맞지 않으니 지운다.
		Entry.State = EQuitTodoState::Open;
		Entry.SubText = FText::GetEmpty();
		ReopenAtTime = 0.0;
		ApplyEntry();
	}
	else if (FMath::CeilToInt(Entry.ReopenSeconds) != SecondsBefore)
	{
		// 초 숫자가 바뀔 때만 글자를 다시 쓴다.
		ApplyEntry();
	}
}

void UQuitTodoRowWidget::SetEntry(const FQuitTodoEntry& InEntry)
{
	Entry = InEntry;

	// 완료면 "몇 초 남았는지" 대신 "언제 다시 열리는지"를 기억해 둔다.
	// 줄이 숨어 있는 동안(사직서를 든 동안 포스트잇 목록이 숨음)은 Tick이 멈추는데,
	// 시각을 기억해 두면 다시 보일 때 그동안 지난 시간까지 맞게 계산된다. (엘리베이터 잠김 카드와 같은 방식)
	const UWorld* World = GetWorld();
	ReopenAtTime = (World && Entry.State == EQuitTodoState::Done && Entry.ReopenSeconds > 0.f)
		? World->GetTimeSeconds() + Entry.ReopenSeconds
		: 0.0;

	ApplyEntry();
}

void UQuitTodoRowWidget::ApplyEntry()
{
	const bool bDone = (Entry.State == EQuitTodoState::Done);
	const bool bReady = (Entry.State == EQuitTodoState::Ready);

	// 제목 "7. 사내 메신저로 수다" · 점수 "+10". 완료면 둘 다 흐리게
	const FSlateColor TitleColor(bDone ? FadedColor : NormalColor);
	if (TitleText)
	{
		TitleText->SetText(FText::FromString(FString::Printf(TEXT("%d. %s"), Entry.Number, *Entry.Title.ToString())));
		TitleText->SetColorAndOpacity(TitleColor);
	}
	if (ScoreText)
	{
		ScoreText->SetText(FText::FromString(FString::Printf(TEXT("+%d"), Entry.Score)));
		ScoreText->SetColorAndOpacity(TitleColor);
	}

	// 작은 글씨: 완료면 뒤에 "· 0:40 뒤 다시 열림"을 붙인다.
	FString Sub = Entry.SubText.ToString();
	if (bDone && Entry.ReopenSeconds > 0.f)
	{
		const FString Reopen = FString::Printf(TEXT("%s 뒤 다시 열림"), *FormatMinSec(Entry.ReopenSeconds));
		Sub = Sub.IsEmpty() ? Reopen : FString::Printf(TEXT("%s · %s"), *Sub, *Reopen);
	}
	if (SubText)
	{
		SubText->SetText(FText::FromString(Sub));
		SubText->SetColorAndOpacity(FSlateColor(bReady ? ReadyColor : FadedColor));
	}
	SetShown(SubText, !Sub.IsEmpty());

	// 완료: 가로줄 / 지금 가능: 빨간 동그라미
	SetShown(StrikeLine, bDone);
	SetShown(ReadyCircle, bReady);
}

void UQuitTodoRowWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

FString UQuitTodoRowWidget::FormatMinSec(float Seconds)
{
	const int32 Total = FMath::Max(0, FMath::CeilToInt(Seconds));
	return FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
}