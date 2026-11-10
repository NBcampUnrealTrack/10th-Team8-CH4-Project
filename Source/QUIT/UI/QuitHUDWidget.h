// QuitHUDWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitRankingRowWidget.h"        // FQuitRankingEntry를 쓰려고
#include "UI/QuitGameLogRowWidget.h"        // EQuitLogType을 쓰려고
#include "UI/QuitTodoRowWidget.h"           // FQuitTodoEntry를 쓰려고
#include "UI/QuitInteractPromptWidget.h"    // EQuitPromptKind를 쓰려고
#include "QuitHUDWidget.generated.h"

class UQuitTimerWidget;
class UQuitFloorWidget;
class UQuitLetterAlertWidget;
class UQuitAngerGaugeWidget;
class UQuitRankingWidget;
class UQuitInventoryWidget;
class UQuitSkillSlotWidget;
class UQuitIdCardWidget;
class UQuitGameLogWidget;
class UQuitPostItWidget;
class UQuitBannerWidget;
class UQuitGateMarkerWidget;
class UTexture2D;

/**
 * 게임 중 화면 전체 위젯 (WBP_HUD의 부모, 담당: UI 파트)
 * - 시간, 층, 사직서 알림, 분노 게이지, 순위, 인벤토리, 스킬 칸, 사원증, 게임 로그, 포스트잇, 상호작용 안내를 자식 위젯으로 들고 있다.
 * - 다른 코드는 이 클래스의 함수만 부르면 된다. 실제 표시는 각 칸 위젯이 한다.
 * - 사직서를 들었는지(SetHoldingLetter)에 따라 화면 상태가 바뀐다. (평소: 몸통 박치기만 / 든 동안: 몸통 박치기 잠김 + 구르기)
 * - 사직서를 막 들었을 때(false → true)는 "사직서 획득!" 배너가 저절로 뜬다.
 * - 사직서를 든 동안에는 정문 위치 표시("1층 정문 32m")도 켜진다. 정문은 QuitGate 태그가 붙은 액터.
 * - 층 번호: 0 = 지하 1층, 1 = 1층, 2 = 2층, 3 = 3층
 */
UCLASS(Abstract)
class QUIT_API UQuitHUDWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 남은 근무 시간을 바꾼다. (초 단위, 예: 252 → "04:12") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRemainingTime(float RemainingSeconds);

	/** 현재 층을 바꾼다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetCurrentFloor(int32 FloorIndex);

	/** 사직서 알림: 바닥에 떨어져 있음 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterOnFloor(int32 FloorIndex);

	/** 사직서 알림: 다른 회사원이 들고 있음 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterHolder(const FText& HolderName, int32 FloorIndex);

	/** 사직서 알림: 내가 들고 있음 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowMyLetter();

	/** 사직서 알림 숨기기 (사직서가 아직 안 나왔을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideLetterAlert();

	/** 내 분노 게이지를 바꾼다. (0 ~ 100) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetAnger(int32 NewAnger);

	/** 분노 게이지 순위를 바꾼다. 순서 상관없이 넘기면 게이지 순으로 정렬해서 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRanking(const TArray<FQuitRankingEntry>& Entries);

	/** 인벤토리 칸에 아이템을 넣는다. (SlotIndex 0 = 큰 칸: Q 사용 · G 버리기, 1 = 작은 칸: 다음 아이템) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetInventorySlot(int32 SlotIndex, UTexture2D* Icon, const FText& ItemName, bool bIsMissionItem);

	/** 인벤토리 칸을 비운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearInventorySlot(int32 SlotIndex);

	/** 몸통 박치기 쿨타임을 시작한다. (Duration 0 = 칸에 정해 둔 쿨타임, 기본 1.5초) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void StartBodySlamCooldown(float Duration = 0.f);

	/** 구르기 쿨타임을 시작한다. (Duration 0 = 칸에 정해 둔 쿨타임) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void StartRollCooldown(float Duration = 0.f);

	/** 내 사원증 정보를 넣는다. (닉네임, 자리 번호 1 ~ 4, 자리 색) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMyIdCard(const FText& PlayerName, int32 SeatNumber, FLinearColor SeatColor);

	/** 내 사원증에 스턴을 보여 준다. (예: "잔소리 스턴", 3초) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowMyStun(const FText& StunName, float Seconds);

	/** 내 사원증의 스턴 표시를 끈다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearMyStun();

	/** 게임 로그에 한 줄 추가한다. 시각은 지금 남은 근무 시간으로 자동으로 붙는다.
	 *  (예: 미션 완료, "TIL장인", "커피 머신 고장 내기 +10" / 이름 없는 안내는 PlayerName을 비운다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddLog(EQuitLogType Type, const FText& PlayerName, const FText& Message);

	/** 게임 로그를 모두 지운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearLog();

	/** 포스트잇 "오늘의 할 일"을 바꾼다. FloorIndex 층 탭에 동그라미를 치고 그 층 미션을 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetTodoList(int32 FloorIndex, const TArray<FQuitTodoEntry>& Entries);

	/** 상호작용 안내를 띄운다. (예: 꾹 누르기, "서버실 전원 내리기" / 아이템 필요면 LockedHint "리모컨 필요 · 3층 부장실") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowInteractPrompt(EQuitPromptKind Kind, const FText& MissionName, const FText& LockedHint);

	/** 상호작용 꾹 누르기 진행을 바꾼다. (0 ~ 1) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetInteractHoldProgress(float Progress);

	/** 상호작용 연타 진행을 바꾼다. (예: 7, 12) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetInteractMashProgress(int32 Count, int32 MaxCount);

	/** 상호작용 안내를 숨긴다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideInteractPrompt();

	/** 내가 사직서를 들었는지에 따라 화면을 바꾼다.
	 *  true:  몸통 박치기 잠김 · 구르기 칸 나타남 · 사직서 알림 "내가 들고 있어요" · 정문 위치 표시 켜짐
	 *  false: 몸통 박치기 다시 사용 · 구르기 칸 숨김 · 정문 위치 표시 꺼짐
	 *         (놓은 뒤 사직서가 어디 있는지는 ShowLetterOnFloor / ShowLetterHolder로 따로 바꾼다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetHoldingLetter(bool bHolding);

	/** 지금 사직서를 든 화면이면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsHoldingLetter() const;

	/** "사직서 획득!" 배너를 띄운다. 아래 줄은 마지막으로 받은 분노 게이지로 고른다.
	 *  (100이면 LetterBannerReadyText, 아니면 LetterBannerNotReadyText)
	 *  SetHoldingLetter(true)로 사직서를 막 들었을 때 저절로 불리니까, 보통은 따로 부를 일이 없다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterBanner();

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 상태를, 게임에서는 기억해 둔 상태를 칠한다. */
	virtual void NativePreConstruct() override;

	/** 남은 근무 시간 칸 (WBP_HUD 안 이름: TimerWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTimerWidget> TimerWidget;

	/** 현재 층 칸 (WBP_HUD 안 이름: FloorWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitFloorWidget> FloorWidget;

	/** 사직서 알림 칸 (WBP_HUD 안 이름: LetterAlertWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitLetterAlertWidget> LetterAlertWidget;

	/** 내 분노 게이지 칸 (WBP_HUD 안 이름: AngerWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitAngerGaugeWidget> AngerWidget;

	/** 분노 게이지 순위 칸 (WBP_HUD 안 이름: RankingWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitRankingWidget> RankingWidget;

	/** 인벤토리 칸 (WBP_HUD 안 이름: InventoryWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitInventoryWidget> InventoryWidget;

	/** 몸통 박치기 칸 (WBP_HUD 안 이름: BodySlamSlot) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitSkillSlotWidget> BodySlamSlot;

	/** 구르기 칸 (WBP_HUD 안 이름: RollSlot) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitSkillSlotWidget> RollSlot;

	/** 내 사원증 칸 (WBP_HUD 안 이름: IdCardWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitIdCardWidget> IdCardWidget;

	/** 게임 로그 칸 (WBP_HUD 안 이름: GameLogWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGameLogWidget> GameLogWidget;

	/** 포스트잇 칸 (WBP_HUD 안 이름: PostItWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitPostItWidget> PostItWidget;

	/** 상호작용 안내 칸 (WBP_HUD 안 이름: InteractWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitInteractPromptWidget> InteractWidget;

	/** 화면 가운데 위쪽 큰 알림 (WBP_HUD 안 이름: BannerWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitBannerWidget> BannerWidget;

	/** 정문 위치 표시. 화면 전체를 덮는다. (WBP_HUD 안 이름: GateMarker) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGateMarkerWidget> GateMarker;

	/** 사직서 배너 제목 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LetterBannerTitle = FText::FromString(TEXT("사직서 획득!"));

	/** 사직서 배너 아래 줄: 분노 게이지가 이미 100일 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LetterBannerReadyText = FText::FromString(TEXT("분노 게이지 100 · 정문으로 달려요!"));

	/** 사직서 배너 아래 줄: 분노 게이지가 아직 100이 아닐 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LetterBannerNotReadyText = FText::FromString(TEXT("분노 게이지를 100까지 채우고 정문으로!"));

	/** 디자이너 미리보기: 사직서를 든 화면으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHoldingLetter = false;

private:
	/** 마지막으로 받은 남은 근무 시간(초). 게임 로그 시각을 찍을 때 쓴다. */
	float LastRemainingSeconds = 0.f;

	/** 마지막으로 받은 분노 게이지(0 ~ 100). 사직서 배너 아래 줄을 고를 때 쓴다. */
	int32 LastAnger = 0;

	/** 지금 사직서를 든 화면인지. 위젯이 다시 만들어져도 이 값으로 다시 칠한다. */
	bool bHoldingLetter = false;
};