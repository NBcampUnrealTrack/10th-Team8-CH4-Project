// QuitResultRowWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitResultRowWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;
class UWidget;

/**
 * 결과 화면 순위표 한 줄에 들어갈 정보 (담당: UI 파트)
 * 결과 화면을 띄우는 쪽(HUD 매니저)이 사람 수만큼 채워서 FQuitResultInfo의 Entries에 1등부터 순서대로 넣는다.
 * 횟수(미션 · 몸통 박치기 · 잔소리)는 아직 세는 곳이 없으면 -1로 두면 된다. 그 칸은 "-"로 보인다.
 */
USTRUCT(BlueprintType)
struct FQuitResultEntry
{
	GENERATED_BODY()

	/** 닉네임 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText PlayerName;

	/** 순위 (1부터) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 Rank = 1;

	/** 자리 번호 (1 ~ 4). 왼쪽 큰 사원증 카드의 "1번 자리"에 쓴다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "1", ClampMax = "4"))
	int32 SeatNumber = 1;

	/** 자리 색. 동그란 프로필과 사원증 카드 머리띠를 이 색으로 칠한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FLinearColor SeatColor = FLinearColor::White;

	/** 나인지. 맞으면 이름 옆에 "나"를 켠다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bIsMe = false;

	/** 퇴사에 성공했는지. true = "퇴사"(초록) + 줄 강조, false = "야근"(회색) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bQuit = false;

	/** 결과가 나온 뒤 방을 나간 사람인지. true면 결과 칸에 "출장 중"을 띄우고 줄을 흐리게 한다.
	 *  (퇴사에 성공한 사람은 나갔어도 "퇴사" 그대로. 이름은 서버가 결과에 적어 둔 이름을 쓴다) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bLeft = false;

	/** 최종 분노 게이지 (0 ~ 100) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 Anger = 0;

	/** 완료한 미션 수. -1 = 모름("-"로 보임) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 MissionCount = -1;

	/** 몸통 박치기를 맞힌 횟수. -1 = 모름 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 BodySlamCount = -1;

	/** 부장에게 걸려 잔소리 스턴을 받은 횟수. -1 = 모름 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	int32 NagCount = -1;
};

/**
 * 결과 화면 순위표의 한 줄 (WBP_Result_Row의 부모, 담당: UI 파트)
 * - 순위 동그라미 · 동그란 프로필 + 닉네임 + "나" · 결과("퇴사" / "야근") · 분노 게이지 막대 + 숫자 · 미션 · 몸통 박치기 · 잔소리를 보여 준다.
 * - 1 · 2 · 3등은 금 · 은 · 동 동그라미, 4등부터는 연한 동그라미에 테두리를 두른다.
 * - 퇴사한 사람의 줄은 연노랑 바탕 + 왼쪽 금색 막대로 강조한다.
 * - 결과 화면(WBP_Result)의 RankList(Dynamic Entry Box)가 사람 수만큼 만든다. RankList의 Entry Widget Class에 WBP_Result_Row를 넣는다.
 */
UCLASS(Abstract)
class QUIT_API UQuitResultRowWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 이 줄에 한 사람의 결과를 채운다. bLastRow면 아래 구분선을 숨긴다. (표의 맨 아래 줄) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetEntry(const FQuitResultEntry& Entry, bool bLastRow);

protected:
	/** 줄 바탕. 퇴사한 사람이면 연노랑, 아니면 투명 (WBP 안 이름: RowBg) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> RowBg;

	/** 왼쪽 금색 막대. 퇴사한 사람 줄에만 보인다. 없어도 된다. (WBP 안 이름: WinnerBar) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> WinnerBar;

	/** 순위 동그라미. 모양 · 색은 코드가 칠한다. (WBP 안 이름: RankBadge) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> RankBadge;

	/** 순위 숫자 (WBP 안 이름: RankText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RankText;

	/** 동그란 프로필. 바탕을 자리 색으로 칠한다. (WBP 안 이름: Avatar) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Avatar;

	/** 닉네임 (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** "나" 꼬리표. 없어도 된다. (WBP 안 이름: MeBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MeBadge;

	/** 결과 알약 바탕. 퇴사 = 연초록, 야근 = 연회색 (WBP 안 이름: ResultPill) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> ResultPill;

	/** 퇴사 아이콘(문). 퇴사한 사람만 보인다. 없어도 된다. (WBP 안 이름: QuitIcon) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> QuitIcon;

	/** 야근 아이콘(달). 퇴사 못 한 사람만 보인다. 없어도 된다. (WBP 안 이름: StayIcon) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StayIcon;

	/** 결과 글자 "퇴사" / "야근" (WBP 안 이름: ResultText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ResultText;

	/** 분노 게이지 막대 (WBP 안 이름: AngerBar) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> AngerBar;

	/** 분노 게이지 숫자 (WBP 안 이름: AngerText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AngerText;

	/** 완료한 미션 숫자. 칸을 빼도 된다. (WBP 안 이름: MissionText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MissionText;

	/** 미션 단위 "개". 숫자를 모르면 숨는다. (WBP 안 이름: MissionUnit) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MissionUnit;

	/** 몸통 박치기 숫자. 칸을 빼도 된다. (WBP 안 이름: BodySlamText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BodySlamText;

	/** 몸통 박치기 단위 "회" (WBP 안 이름: BodySlamUnit) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> BodySlamUnit;

	/** 잔소리 숫자. 칸을 빼도 된다. (WBP 안 이름: NagText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NagText;

	/** 잔소리 단위 "회" (WBP 안 이름: NagUnit) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NagUnit;

	/** 줄 아래 구분선. 맨 아래 줄에서는 숨는다. 없어도 된다. (WBP 안 이름: Divider) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Divider;

	/** 1 · 2 · 3등 동그라미 색 (금 #D9A21B · 은 #8E98A6 · 동 #B5793E) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TArray<FLinearColor> MedalColors = {
		FLinearColor(FColor(217, 162, 27)),
		FLinearColor(FColor(142, 152, 166)),
		FLinearColor(FColor(181, 121, 62))
	};

	/** 메달 동그라미의 숫자 색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor MedalTextColor = FLinearColor::White;

	/** 4등부터: 동그라미 바탕 #F2EFE9 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor OtherRankColor = FLinearColor(FColor(242, 239, 233));

	/** 4등부터: 동그라미 테두리 #D6D0C4 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor OtherRankOutlineColor = FLinearColor(FColor(214, 208, 196));

	/** 4등부터: 숫자 색 #5C636D */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor OtherRankTextColor = FLinearColor(FColor(92, 99, 109));

	/** 퇴사 알약 바탕 #E3F5EA */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor QuitPillColor = FLinearColor(FColor(227, 245, 234));

	/** 퇴사 알약 글자 #1F7A47 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor QuitTextColor = FLinearColor(FColor(31, 122, 71));

	/** 야근 알약 바탕 #ECEEF1 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor StayPillColor = FLinearColor(FColor(236, 238, 241));

	/** 야근 알약 글자 #3E4652 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor StayTextColor = FLinearColor(FColor(62, 70, 82));

	/** 출장 중(결과가 나온 뒤 나간 사람) 알약 바탕 #F2EFE9 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LeftPillColor = FLinearColor(FColor(242, 239, 233));

	/** 출장 중 알약 글자 #8E877A */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor LeftTextColor = FLinearColor(FColor(142, 135, 122));

	/** 나간 사람 줄의 불투명도. 낮을수록 흐리다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0", ClampMax = "1"))
	float LeftRowOpacity = 0.55f;

	/** 퇴사한 사람 줄 바탕 #FFF8E4 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor WinnerRowColor = FLinearColor(FColor(255, 248, 228));

	/** 나머지 줄 바탕. 투명이라 순위표 흰 바탕이 그대로 보인다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalRowColor = FLinearColor::Transparent;

	/** 결과 글자: 퇴사 성공 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText QuitLabel = FText::FromString(TEXT("퇴사"));

	/** 결과 글자: 퇴사 못 함 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText StayLabel = FText::FromString(TEXT("야근"));

	/** 결과 글자: 결과가 나온 뒤 방을 나감 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LeftLabel = FText::FromString(TEXT("출장 중"));

	/** 횟수를 모를 때(-1) 쓰는 글자 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText UnknownCountText = FText::FromString(TEXT("-"));

private:
	/** 횟수 칸을 채운다. 0 이상이면 숫자 + 단위, -1이면 "-"만 보이고 단위는 숨긴다. */
	void SetCount(UTextBlock* NumberText, UWidget* UnitWidget, int32 Count) const;

	/** 위젯이 있으면 bShow에 따라 보이거나 숨긴다. */
	static void SetShown(UWidget* Widget, bool bShow);
};
