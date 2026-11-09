// QuitNameplateWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitNameplateWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UWidget;

/**
 * 캐릭터 머리 위 명찰 (WBP_Nameplate의 부모, 담당: UI 파트)
 * - 흰 명찰 왼쪽에 자리 색 띠, 그 옆에 닉네임을 보여 준다.
 * - 사직서를 들면 금색 테두리와 서류 아이콘, 스턴이면 빨간 "스턴" 꼬리표가 붙는다.
 * - 캐릭터에 붙인 WidgetComponent가 이 위젯을 띄우고, 캐릭터 쪽 코드가 아래 함수로 값을 넣는다.
 */
UCLASS(Abstract)
class QUIT_API UQuitNameplateWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 닉네임과 자리 색을 넣는다. (자리 색: 1번 파랑 · 2번 주황 · 3번 보라 · 4번 청록) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetPlayerInfo(const FText& PlayerName, FLinearColor SeatColor);

	/** 사직서를 들고 있는지. true면 금색 테두리 + 서류 아이콘 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetHasLetter(bool bHasLetter);

	/** 스턴 중인지. true면 빨간 "스턴" 꼬리표 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetStunned(bool bStunned);

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 값을, 게임에서는 기억해 둔 값을 화면에 칠한다. */
	virtual void NativePreConstruct() override;

	/** 맨 바깥 상자. 평소엔 투명하고, 사직서를 들면 금색이 돼서 명찰 둘레가 금색 테두리처럼 보인다. (WBP 안 이름: LetterFrame) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> LetterFrame;

	/** 왼쪽 자리 색 띠 (WBP 안 이름: SeatStripe) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> SeatStripe;

	/** 닉네임 (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** 사직서 아이콘. 없어도 된다. (WBP 안 이름: LetterIcon) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LetterIcon;

	/** 빨간 "스턴" 꼬리표. 없어도 된다. (WBP 안 이름: StunBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StunBadge;

	/** 사직서를 들었을 때 테두리 색 (사직서 금색 F5B82E) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LetterColor = FLinearColor(FColor(245, 184, 46));

	/** 에디터 미리보기에서 보여 줄 닉네임. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewName = FText::FromString(TEXT("TIL장인"));

	/** 에디터 미리보기에서 보여 줄 자리 색 (1번 자리 파랑 3D7BF0). 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor PreviewSeatColor = FLinearColor(FColor(61, 123, 240));

	/** 에디터 미리보기: 사직서를 든 모습으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHasLetter = false;

	/** 에디터 미리보기: 스턴 꼬리표 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewStunned = false;

private:
	/** 기억해 둔 값을 전부 화면에 칠한다. (이름 · 띠 색 · 금색 테두리 · 아이콘 · 스턴) */
	void ApplyState();

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 지금 보여 줄 값. 화면용 위젯이 다시 만들어져도 이 값으로 다시 칠한다. */
	FText CurrentName;
	FLinearColor CurrentSeatColor = FLinearColor::White;
	bool bCurrentHasLetter = false;
	bool bCurrentStunned = false;
};