// QuitScoreboardGroupWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitTodoRowWidget.h"           // FQuitTodoEntry를 쓰려고 (미션 줄은 포스트잇 줄과 같은 구조체)
#include "QuitScoreboardGroupWidget.generated.h"

class UTextBlock;
class UImage;
class UBorder;
class UWidget;
class UDynamicEntryBox;
class UTexture2D;

/**
 * Tab 점수판의 미션 묶음 (담당: UI 파트)
 * 층 미션은 층 번호와 같은 순서다. (0 = 지하 1층 ~ 3 = 3층)
 */
UENUM(BlueprintType)
enum class EQuitMissionGroup : uint8
{
	B1			UMETA(DisplayName = "지하 1층"),
	Floor1		UMETA(DisplayName = "1층"),
	Floor2		UMETA(DisplayName = "2층"),
	Floor3		UMETA(DisplayName = "3층"),
	Elevator	UMETA(DisplayName = "엘리베이터"),
	Anywhere	UMETA(DisplayName = "곳곳")
};

/**
 * Tab 점수판 미션 한 줄 (담당: UI 파트)
 * 어느 묶음에 넣을지 + 줄 내용(포스트잇 줄과 같은 FQuitTodoEntry)
 */
USTRUCT(BlueprintType)
struct FQuitScoreboardMission
{
	GENERATED_BODY()

	/** 넣을 묶음 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	EQuitMissionGroup Group = EQuitMissionGroup::B1;

	/** 줄 내용: 번호 · 이름 · 점수 · 상태(열림 · 지금 가능 · 완료) · 작은 글씨 · 다시 열림까지 남은 초 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FQuitTodoEntry Entry;
};

/**
 * Tab 점수판의 미션 묶음 하나 (WBP_Scoreboard_Group의 부모, 담당: UI 파트)
 * - 머리: 배지("B1" 글자 또는 아이콘) · 제목("지하 1층") · 장소("서버실 · 방송실 · 창고") · "지금 여기"
 * - 미션 줄은 MissionList(Dynamic Entry Box)가 만든다. 줄 모양(WBP_Scoreboard_MissionRow)은 WBP에서 Entry Widget Class로 정한다.
 *   (포스트잇 목록과 같은 방식. 줄 위젯은 버리지 않고 다음에 다시 쓴다)
 * - 같은 WBP를 WBP_Scoreboard에 6번 놓고, 묶음마다 Details에서 Group · 배지 · 제목 · 장소만 바꾼다.
 * - 내가 있는 층이면 테두리 · 바탕 · 배지를 파랗게 하고 "지금 여기"를 켠다.
 * - 미션이 하나도 없는 묶음(지금 맵에 미션을 안 놓은 층)은 숨긴다.
 */
UCLASS(Abstract)
class QUIT_API UQuitScoreboardGroupWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 이 묶음의 미션 줄을 넣는다. (이미 번호 순으로 정렬해서 넘긴다) 비어 있으면 묶음째 숨긴다. (bHideWhenEmpty) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetEntries(const TArray<FQuitTodoEntry>& Entries);

	/** 내가 있는 층인지. 맞으면 파랗게 + "지금 여기" */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetHere(bool bInHere);

	/** 이 묶음이 무슨 묶음인지. 점수판이 미션을 나눠 줄 때 본다. */
	EQuitMissionGroup GetGroup() const { return Group; }

protected:
	/** 배지 · 제목 · 장소를 칠한다. 디자이너에서는 Preview Here 모양도 보여 준다. */
	virtual void NativePreConstruct() override;

	/** 미션 줄 목록. 줄은 코드가 만든다. (WBP 안 이름: MissionList, Dynamic Entry Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> MissionList;

	/** 제목 "지하 1층" (WBP 안 이름: TitleText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	/** 장소 "서버실 · 방송실 · 창고". 없어도 된다. (WBP 안 이름: AreaText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AreaText;

	/** 배지 바탕. 내가 있는 층이면 파랗게. 없어도 된다. (WBP 안 이름: BadgeBox) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> BadgeBox;

	/** 배지 글자 "B1". 없어도 된다. (WBP 안 이름: BadgeText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BadgeText;

	/** 배지 아이콘 (엘리베이터 · 곳곳). 없어도 된다. (WBP 안 이름: BadgeIcon) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> BadgeIcon;

	/** "지금 여기" 꼬리표. 없어도 된다. (WBP 안 이름: HereBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HereBadge;

	/** 묶음 테두리 (안쪽 GroupFill을 감싸는 Border, 안쪽 여백 1 = 테두리 두께). 없어도 된다. (WBP 안 이름: GroupFrame) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> GroupFrame;

	/** 묶음 바탕 (GroupFrame 안의 Border). 없어도 된다. (WBP 안 이름: GroupFill) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> GroupFill;

	/** 어떤 묶음인지. WBP_Scoreboard에 놓은 묶음마다 다르게 고른다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quit|UI")
	EQuitMissionGroup Group = EQuitMissionGroup::B1;

	/** 배지 글자 ("B1", "1", "2", "3"). BadgeIconTexture를 넣으면 글자 대신 아이콘이 나온다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText Badge = FText::FromString(TEXT("B1"));

	/** 배지 아이콘 (엘리베이터 · 곳곳). 비워 두면 Badge 글자를 쓴다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TObjectPtr<UTexture2D> BadgeIconTexture;

	/** 제목 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText Title = FText::FromString(TEXT("지하 1층"));

	/** 장소. 비워 두면 줄을 숨긴다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText Area = FText::FromString(TEXT("서버실 · 방송실 · 창고"));

	/** 미션이 하나도 없으면 묶음을 숨길지 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bHideWhenEmpty = true;

	/** 테두리 색: 보통 / 내가 있는 층 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalFrameColor = FLinearColor(1.f, 1.f, 1.f, 0.08f);

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HereFrameColor = FLinearColor(FColor(91, 155, 255));

	/** 바탕 색: 보통 / 내가 있는 층 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalFillColor = FLinearColor(1.f, 1.f, 1.f, 0.04f);

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HereFillColor = FLinearColor(FColor(91, 155, 255, 20));

	/** 배지 바탕 색: 보통 / 내가 있는 층 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalBadgeColor = FLinearColor(FColor(58, 64, 74));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HereBadgeColor = FLinearColor(FColor(91, 155, 255));

	/** 배지 글자 · 아이콘 색: 보통 / 내가 있는 층 (파란 바탕 위는 진한 남색) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalBadgeInkColor = FLinearColor(FColor(245, 246, 248));

	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor HereBadgeInkColor = FLinearColor(FColor(14, 27, 51));

	/** 디자이너 미리보기: 내가 있는 층 모양으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewHere = false;

private:
	/** 배지 · 제목 · 장소 글자를 넣는다. */
	void ApplyLabels();

	/** bHere에 맞게 색 · "지금 여기"를 바꾼다. */
	void ApplyHere();

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 지금 내가 있는 층인지 */
	bool bHere = false;
};
