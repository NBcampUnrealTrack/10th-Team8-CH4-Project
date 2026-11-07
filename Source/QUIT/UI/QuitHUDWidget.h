// QuitHUDWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitRankingRowWidget.h"   // FQuitRankingEntry를 쓰려고
#include "QuitHUDWidget.generated.h"

class UQuitTimerWidget;
class UQuitFloorWidget;
class UQuitLetterAlertWidget;
class UQuitAngerGaugeWidget;
class UQuitRankingWidget;
class UQuitInventoryWidget;
class UQuitSkillSlotWidget;
class UQuitIdCardWidget;
class UTexture2D;

/**
 * 게임 중 화면 전체 위젯 (WBP_HUD의 부모, 담당: UI 파트)
 * - 시간, 층, 사직서 알림, 분노 게이지, 순위, 인벤토리, 스킬 칸, 사원증을 자식 위젯으로 들고 있다.
 * - 다른 코드는 이 클래스의 함수만 부르면 된다. 실제 표시는 각 칸 위젯이 한다.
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

protected:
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
};