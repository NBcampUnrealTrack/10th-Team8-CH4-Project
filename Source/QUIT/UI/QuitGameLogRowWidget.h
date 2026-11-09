// QuitGameLogRowWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitGameLogRowWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;
class UTexture2D;

/**
 * 게임 로그 종류 (담당: UI 파트)
 * - 종류마다 아이콘과 색이 다르다. 모양은 WBP_HUD_LogRow의 Class Defaults에서 정한다.
 * - 로그를 보내는 쪽은 종류 하나만 고르면 된다. (다른 파트는 이 헤더를 include해서 쓴다)
 */
UENUM(BlueprintType)
enum class EQuitLogType : uint8
{
	/** 전체 안내. 이름 없이 쓴다. (예: "사직서가 2층 사무실에 나타났어요") 금색 종 */
	System		UMETA(DisplayName = "안내"),

	/** 미션 완료 (예: "커피 머신 고장 내기 +10") 초록 체크 */
	Mission		UMETA(DisplayName = "미션 완료"),

	/** 사직서 획득 (예: "사직서 획득!") 금색 서류 + 금색 테두리 */
	Letter		UMETA(DisplayName = "사직서"),

	/** 스턴 (예: "부장에게 걸림 · 잔소리 스턴") 빨간 말풍선 */
	Stun		UMETA(DisplayName = "스턴"),

	/** 몸통 박치기 (예: "몸통 박치기에 맞아 사직서를 놓침") 주황 */
	BodySlam	UMETA(DisplayName = "몸통 박치기")
};

/**
 * 로그 종류 하나의 모양 (아이콘 · 색)
 * - 색은 시안 색이 기본값으로 들어 있다. Class Defaults에서 아이콘만 넣으면 된다.
 */
USTRUCT(BlueprintType)
struct FQuitLogStyle
{
	GENERATED_BODY()

	FQuitLogStyle() = default;

	/** 종류마다 기본 색을 다르게 넣으려고 만든 생성자 */
	FQuitLogStyle(FColor InIconColor, FColor InMessageColor, bool bInHighlight)
		: IconColor(InIconColor)
		, MessageColor(InMessageColor)
		, bHighlight(bInHighlight)
	{
	}

	/** 아이콘 (흰색 PNG). IconColor로 칠해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	TObjectPtr<UTexture2D> Icon = nullptr;

	/** 아이콘 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FLinearColor IconColor = FLinearColor::White;

	/** 내용 글자색 (기본 #D0D5DC) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FLinearColor MessageColor = FLinearColor(FColor(208, 213, 220));

	/** 줄에 금색 테두리를 켤지 (사직서처럼 중요한 로그) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bHighlight = false;
};

/**
 * 게임 로그 한 줄에 들어갈 정보 (담당: UI 파트)
 */
USTRUCT(BlueprintType)
struct FQuitLogEntry
{
	GENERATED_BODY()

	/** 로그 종류. 아이콘 · 색이 여기서 정해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	EQuitLogType Type = EQuitLogType::System;

	/** 누가 했는지 (예: "TIL장인"). 비우면 이름 없이 내용만 나온다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText PlayerName;

	/** 내용 (예: "커피 머신 고장 내기 +10") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText Message;

	/** 일어난 시각. 남은 근무 시간 "MM:SS" (예: "04:15"). HUD가 자동으로 넣는다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText TimeText;
};

/**
 * 게임 로그 한 줄 (WBP_HUD_LogRow의 부모, 담당: UI 파트)
 * - 시각 · 종류 아이콘 · 이름 · 내용을 한 줄로 보여 준다.
 * - 종류에 따라 아이콘, 아이콘 색, 내용 글자색, 금색 테두리가 바뀐다.
 */
UCLASS(Abstract)
class QUIT_API UQuitGameLogRowWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 이 줄에 로그 하나를 채운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetEntry(const FQuitLogEntry& Entry);

protected:
	/** 디자이너에서는 미리보기 값으로 한 줄을 채운다. */
	virtual void NativePreConstruct() override;

	/** 시각 (WBP 안 이름: TimeText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimeText;

	/** 종류 아이콘 (WBP 안 이름: TypeIcon) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> TypeIcon;

	/** 누가 (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** 내용 (WBP 안 이름: MessageText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	/** 금색 강조 테두리. 없어도 된다. (WBP 안 이름: HighlightFrame) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HighlightFrame;

	/** 안내 모양 (금색 종 #F5B82E, 내용 #FFD27A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FQuitLogStyle SystemStyle = FQuitLogStyle(FColor(245, 184, 46), FColor(255, 210, 122), false);

	/** 미션 완료 모양 (초록 체크 #5BE39A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FQuitLogStyle MissionStyle = FQuitLogStyle(FColor(91, 227, 154), FColor(208, 213, 220), false);

	/** 사직서 모양 (금색 서류 #F5B82E, 내용 #FFD27A, 금색 테두리) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FQuitLogStyle LetterStyle = FQuitLogStyle(FColor(245, 184, 46), FColor(255, 210, 122), true);

	/** 스턴 모양 (빨간 말풍선 #FF8A8E) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FQuitLogStyle StunStyle = FQuitLogStyle(FColor(255, 138, 142), FColor(208, 213, 220), false);

	/** 몸통 박치기 모양 (주황 #FFB27A) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FQuitLogStyle BodySlamStyle = FQuitLogStyle(FColor(255, 178, 122), FColor(208, 213, 220), false);

	/** 에디터 미리보기: 종류. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	EQuitLogType PreviewType = EQuitLogType::Mission;

	/** 에디터 미리보기: 이름. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewName = FText::FromString(TEXT("TIL장인"));

	/** 에디터 미리보기: 내용. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewMessage = FText::FromString(TEXT("커피 머신 고장 내기 +10"));

	/** 에디터 미리보기: 시각. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewTime = FText::FromString(TEXT("04:30"));

private:
	/** 종류에 맞는 모양을 고른다. */
	const FQuitLogStyle& GetStyle(EQuitLogType Type) const;

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);
};