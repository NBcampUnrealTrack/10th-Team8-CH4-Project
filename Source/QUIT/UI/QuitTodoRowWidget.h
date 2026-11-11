// QuitTodoRowWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitTodoRowWidget.generated.h"

class UTextBlock;
class UWidget;

/**
 * 포스트잇 미션 한 줄의 상태 (담당: UI 파트)
 */
UENUM(BlueprintType)
enum class EQuitTodoState : uint8
{
	/** 할 수 있음. 평소 모양 */
	Open	UMETA(DisplayName = "열림"),

	/** 지금 바로 할 수 있음 (예: 필요한 아이템을 들고 있음). 빨간 동그라미로 강조 */
	Ready	UMETA(DisplayName = "지금 가능"),

	/** 누가 끝내서 잠김. 줄을 긋고, 다시 열릴 때까지 남은 초를 센다 */
	Done	UMETA(DisplayName = "완료")
};

/**
 * 포스트잇 미션 한 줄에 들어갈 정보 (담당: UI 파트)
 */
USTRUCT(BlueprintType)
struct FQuitTodoEntry
{
	GENERATED_BODY()

	/** 미션 번호 (예: 7 → "7. 사내 메신저로 수다") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 Number = 0;

	/** 미션 이름 (예: "사내 메신저로 수다") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText Title;

	/** 점수 (예: 10 → "+10") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 Score = 0;

	/** 상태 (열림 · 지금 가능 · 완료) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	EQuitTodoState State = EQuitTodoState::Open;

	/** 제목 아래 작은 글씨 한 줄. 비우면 숨긴다.
	 *  (예: 열림 "음료수 필요 · 1층 자판기" / 지금 가능 "서류 들고 있음 → 파쇄기로!" / 완료 "깃충돌러 완료", "내가 함") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText SubText;

	/** 완료일 때 다시 열리기까지 남은 초 (예: 40 → "0:40 뒤 다시 열림"). 받은 순간부터 줄이 스스로 센다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	float ReopenSeconds = 0.f;
};

/**
 * 포스트잇 "오늘의 할 일"의 미션 한 줄 (WBP_HUD_TodoRow의 부모, 담당: UI 파트)
 * - "7. 사내 메신저로 수다  +10"과 아래 작은 글씨 한 줄을 보여 준다.
 * - 지금 가능: 빨간 동그라미 / 완료: 가로줄 + 흐린 글자 + "0:40 뒤 다시 열림" 카운트다운
 * - 카운트다운이 끝나면 스스로 "열림"으로 돌아간다. (서버가 새 목록을 보내면 그걸로 바뀐다)
 * - 남은 초를 빼 나가지 않고 "다시 열리는 시각"을 기억해서 센다. 줄이 숨어 있는 동안(사직서를 든 동안
 *   포스트잇 목록이 숨음)은 Tick이 멈추는데, 다시 보일 때 그동안 지난 시간까지 맞게 계산된다.
 */
UCLASS(Abstract)
class QUIT_API UQuitTodoRowWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 이 줄에 미션 하나를 채운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetEntry(const FQuitTodoEntry& InEntry);

protected:
	/** 디자이너에서는 Preview State에 맞는 예시를 보여 준다. */
	virtual void NativePreConstruct() override;

	/** 완료 상태일 때만, 다시 열리는 시각까지 남은 초를 새로 계산한다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** "7. 사내 메신저로 수다" (WBP 안 이름: TitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** "+10" (WBP 안 이름: ScoreText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;

	/** 아래 작은 글씨 (WBP 안 이름: SubText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SubText;

	/** 완료일 때 긋는 가로줄. 없어도 된다. (WBP 안 이름: StrikeLine) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StrikeLine;

	/** 지금 가능일 때 치는 빨간 동그라미. 없어도 된다. (WBP 안 이름: ReadyCircle) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ReadyCircle;

	/** 평소 글자색 (#2E260A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalColor = FLinearColor(FColor(46, 38, 10));

	/** 흐린 글자색: 완료 줄, 작은 글씨 (#6B5A1E) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor FadedColor = FLinearColor(FColor(107, 90, 30));

	/** 지금 가능일 때 작은 글씨 색 (#A3242B) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor ReadyColor = FLinearColor(FColor(163, 36, 43));

	/** 에디터 미리보기: 어떤 상태 모양을 볼지. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	EQuitTodoState PreviewState = EQuitTodoState::Open;

private:
	/** Entry 내용대로 글자 · 색 · 가로줄 · 동그라미를 바꾼다. */
	void ApplyEntry();

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 초를 "0:40"처럼 바꾼다. (소수점 올림) */
	static FString FormatMinSec(float Seconds);

	/** 지금 보여 주는 미션. 완료면 ReopenSeconds가 계속 줄어든다 */
	FQuitTodoEntry Entry;

	/** 다시 열리는 시각 (World 시간, 초). 0이면 세지 않는다. (완료가 아니거나 남은 초가 없음) */
	double ReopenAtTime = 0.0;
};