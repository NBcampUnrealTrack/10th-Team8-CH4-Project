// QuitHUDWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitRankingRowWidget.h"        // FQuitRankingEntry를 쓰려고
#include "UI/QuitGameLogRowWidget.h"        // EQuitLogType을 쓰려고
#include "UI/QuitTodoRowWidget.h"           // FQuitTodoEntry를 쓰려고
#include "UI/QuitInteractPromptWidget.h"    // EQuitPromptKind를 쓰려고
#include "UI/QuitElevatorWidget.h"          // FOnQuitFloorSelected를 쓰려고
#include "UI/QuitMessengerWidget.h"         // FOnQuitMessengerCancelled를 쓰려고
#include "UI/QuitResultWidget.h"            // FQuitResultInfo · FOnQuitResultButtonClicked를 쓰려고
#include "UI/QuitLobbyWidget.h"             // FQuitLobbyInfo · FOnQuitLobbyButtonClicked를 쓰려고
#include "UI/QuitMenuWidget.h"              // FOnQuitMenuRequest를 쓰려고
#include "InputCoreTypes.h"                 // FKey (메뉴를 닫는 두 번째 키)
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
class UQuitElevatorTransitionWidget;
class UTexture2D;
class AQuitHUD;

/**
 * 게임 중 화면 전체 위젯 (WBP_HUD의 부모, 담당: UI 파트)
 * - 시간, 층, 사직서 알림, 분노 게이지, 순위, 인벤토리, 스킬 칸, 사원증, 게임 로그, 포스트잇, 상호작용 안내를 자식 위젯으로 들고 있다.
 * - 다른 코드는 이 클래스의 함수만 부르면 된다. 실제 표시는 각 칸 위젯이 한다.
 * - 사직서를 들었는지(SetHoldingLetter)에 따라 화면 상태가 바뀐다.
 *   (평소: 몸통 박치기만 · 포스트잇 미션 목록 / 든 동안: 몸통 박치기 잠김 + 구르기 · 포스트잇 탈출 체크리스트)
 * - 사직서를 막 들었을 때(false → true)는 "사직서 획득!" 배너가 저절로 뜬다.
 * - 사직서가 나오기 전에는 몸통 박치기 칸도 잠겨 있다("사직서가 나오면 사용 가능"). 사직서가 나오면 HUD 매니저가 SetSkillsUnlocked(true)로 푼다.
 *   (캐릭터 코드도 사직서가 나와야 스킬이 나간다. 칸이 "사용 가능"인데 안 나가는 일이 없게 같은 기준을 쓴다)
 * - 탈출 조건은 분노 게이지 100 + 사직서. 사직서는 게이지와 상관없이 들 수 있지만, 정문 위치 표시("1층 정문 32m")는
 *   둘 다 갖췄을 때만 켜진다. 든 채로 게이지가 100이 되는 순간에는 "퇴사 가능!" 배너가 뜬다. 정문은 QuitGate 태그가 붙은 액터.
 * - 엘리베이터 층 선택 창을 열고 닫는다(OpenElevatorPanel · CloseElevatorPanel). 고른 층은 OnElevatorFloorSelected로 알린다.
 *   누가 엘리베이터를 잡고 있으면 SetElevatorLocked로 잠김 카드를 띄우고 층 버튼을 잠근다.
 *   층을 고르면 게임 화면이 짧게 어두워지고, 다 어두워진 뒤에 고른 층을 알린다(그 사이 순간이동이 안 보이게).
 *   이동 중에 현재 층이 바뀌면(SetCurrentFloor) 도착으로 보고 밝아지면서 "1층 로비 · 정문" 카드를 보여 준다.
 * - 사내 메신저 창을 열고 닫는다(OpenMessenger · CloseMessenger). 말풍선은 AddMessengerMessage로 하나씩 붙인다.
 *   열려 있는 동안은 키보드 · 마우스를 메신저 창만 받는다(캐릭터가 못 움직임). 플레이어가 Esc로 닫으면 OnMessengerCancelled로 알린다.
 *   답장 버튼은 SetMessengerReplies로 채우고(최대 3개), 플레이어가 고르면 OnMessengerReplySelected(번호)로 알린다.
 *   수다 진행 "수다 ●●○ 2 / 3 · 끝까지 하면 +10"은 SetMessengerProgress로 바꾼다.
 *   부장이 가까이 오면 창에 경고 띠 "부장 접근 중 · 6m"를 띄운다(ShowMessengerBossWarning). 보통은 HUD 매니저가 거리를 보고 저절로 부른다.
 *   창이 열린 채로 스턴에 걸리면(ShowMyStun) 창이 닫히고, Esc로 닫았을 때처럼 OnMessengerCancelled로 알린다.
 * - 경기가 끝나면 결과 화면을 띄운다(ShowResult). 화면 전체를 덮고, 열려 있던 엘리베이터 · 메신저 창과 상호작용 안내는 닫는다.
 *   떠 있는 동안 키보드 · 마우스는 결과 화면만 받는다. 나가기 · 로비로 돌아가기 버튼은 OnResultLeaveClicked · OnResultLobbyClicked로 알린다.
 * - 경기 시작 전(대기 시간)에는 로비 화면을 띄운다(ShowLobby). 화면 전체를 덮고, 떠 있는 동안 키보드 · 마우스는 로비만 받는다.
 *   준비 · 나가기 버튼은 OnLobbyReadyClicked · OnLobbyLeaveClicked로 알린다. 들어옴 · 나감 · 준비 소식은 AddLobbyNotice로 한 줄씩 붙인다.
 * - 분노 게이지 순위 칸은 평소엔 숨겨 두고(WBP에서 Visibility Collapsed) Tab으로 켜고 끈다.
 *   (ToggleRanking · ShowRanking · HideRanking. 키는 HUD 매니저가 받는다)
 *   포스트잇 "오늘의 할 일"도 같이 펴고 접는다. 평소엔 순위 칸 숨김 + 포스트잇 접힘(머리줄만), Tab을 누르면 둘 다 펼쳐진다.
 * - Esc 메뉴를 열고 닫는다(OpenMenu · CloseMenu. 키는 HUD 매니저가 받는다). 화면 전체를 덮고 모든 칸보다 위에 뜬다.
 *   게임은 멈추지 않고, 떠 있는 동안 키보드 · 마우스는 메뉴만 받는다. 결과 화면 · 로비 · 메신저가 떠 있으면 열지 않는다.
 *   메뉴가 떠 있는 동안 밑의 창(엘리베이터 등)이 열리고 닫혀도 입력 모드는 그대로 두고, 메뉴를 닫을 때 밑에 떠 있는 창에 맞게 돌려놓는다.
 *   결과 화면 · 로비 · 메신저가 뜨면 메뉴는 닫힌다. 방 나가기를 확인하면 OnMenuLeaveClicked로 알린다.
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

	/** 현재 층을 바꾼다. (엘리베이터 창의 "현재 층"도 이 값으로 표시한다)
	 *  엘리베이터로 이동하는 중에 층이 바뀌면 도착 연출(밝아짐 + 도착 층 카드)도 띄운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetCurrentFloor(int32 FloorIndex);

	/** 사직서 알림: 처음 나타남 (예: "사직서가 2층 사무실에 나타났어요") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterAppeared(int32 FloorIndex);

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

	/** 내 분노 게이지를 바꾼다. (0 ~ 100)
	 *  사직서를 든 채로 100이 되는 순간이면 "퇴사 가능!" 배너를 띄우고 정문 위치 표시를 켠다.
	 *  100 이상이면 포스트잇 탈출 체크리스트의 "분노 게이지 100 채우기"에 줄을 긋는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetAnger(int32 NewAnger);

	/** 분노 게이지 순위를 바꾼다. 순서 상관없이 넘기면 게이지 순으로 정렬해서 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetRanking(const TArray<FQuitRankingEntry>& Entries);

	/** Tab: 순위 칸 + 포스트잇을 같이 펴고 접는다. 펼쳤으면 true를 돌려준다. (순위 값이 하나도 없으면 순위 칸은 안 뜨고 포스트잇만 펴진다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	bool ToggleRanking();

	/** 분노 게이지 순위 칸을 보이고 포스트잇을 편다. 클릭은 막지 않는다.
	 *  순위 값이 하나도 없으면(테스트 맵에서 아직 안 넣었을 때) 빈 판은 띄우지 않는다. 값이 들어오면 그때 뜬다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowRanking();

	/** 분노 게이지 순위 칸을 숨기고(자리도 차지하지 않음) 포스트잇을 접는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideRanking();

	/** 분노 게이지 순위 칸이 떠 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsRankingShown() const;

	/** 인벤토리 칸에 아이템을 넣는다. (SlotIndex 0 = 큰 칸: Q 사용 · G 버리기, 1 = 작은 칸: 미션 아이템) */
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

	/** 내 사원증에 스턴을 보여 준다. (예: "잔소리 스턴", 3초)
	 *  메신저 창이 열려 있으면 창을 닫고 OnMessengerCancelled로 알린다. (스턴 동안은 수다를 못 떨어서 미션 취소) */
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
	 *  true:  몸통 박치기 잠김 · 구르기 칸 나타남 · 사직서 알림 "내가 들고 있어요" · 분노 게이지가 100이면 정문 위치 표시 켜짐
	 *         · 포스트잇이 탈출 체크리스트("분노 게이지 100 채우기" · "사직서 들고 정문으로!")로 바뀜
	 *  false: 몸통 박치기 다시 사용(사직서가 나오기 전이면 계속 잠김) · 구르기 칸 숨김 · 정문 위치 표시 꺼짐 · 포스트잇이 미션 목록으로 돌아옴
	 *         (놓은 뒤 사직서가 어디 있는지는 ShowLetterOnFloor / ShowLetterHolder로 따로 바꾼다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetHoldingLetter(bool bHolding);

	/** 지금 사직서를 든 화면이면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsHoldingLetter() const;

	/** 스킬이 풀렸는지(사직서가 나왔는지)에 따라 몸통 박치기 칸을 잠그고 푼다.
	 *  false: 몸통 박치기 잠김 + "사직서가 나오면 사용 가능"(SkillsLockedReason) / true: 다시 사용 (사직서를 든 동안은 그대로 잠김)
	 *  처음엔 잠긴 채로 시작한다. 사직서가 나오면 HUD 매니저가 true로 불러 주니까, 보통은 따로 부를 일이 없다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetSkillsUnlocked(bool bUnlocked);

	/** "사직서 획득!" 배너를 띄운다. 아래 줄은 마지막으로 받은 분노 게이지로 고른다.
	 *  (100이면 LetterBannerReadyText, 아니면 LetterBannerNotReadyText)
	 *  SetHoldingLetter(true)로 사직서를 막 들었을 때 저절로 불리니까, 보통은 따로 부를 일이 없다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLetterBanner();

	/** 엘리베이터 창에서 층을 고르면, 게임 화면이 다 어두워진 뒤(약 0.25초 뒤) 방송된다. (0 = B1, 1 = 1층, 2 = 2층, 3 = 3층)
	 *  창은 고르자마자 닫힌다. 텔레포트하는 쪽(엘리베이터 담당)에서 바인딩해서, 받자마자 순간이동시키면 된다.
	 *  도착은 따로 알릴 필요 없다. 캐릭터가 옮겨지면 HUD 매니저가 층을 다시 계산해서 SetCurrentFloor를 부른다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitFloorSelected OnElevatorFloorSelected;

	/** 엘리베이터 층 선택 창을 연다. 마우스 커서가 보이고 층을 클릭할 수 있다. (트리거 박스에 들어갈 때)
	 *  "현재 층"은 SetCurrentFloor로, "사직서"는 ShowLetter… 함수들로 받은 층을 HUD가 기억해 두었다가 보여 준다.
	 *  엘리베이터로 이동하는 중(화면이 어두워졌다가 밝아지는 동안)에는 열리지 않는다. 도착 카드가 떠 있으면 지우고 연다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenElevatorPanel();

	/** 엘리베이터 층 선택 창을 닫는다. 커서를 숨기고 게임 조작으로 돌아간다. (트리거 박스에서 나갈 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void CloseElevatorPanel();

	/** 엘리베이터 창이 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsElevatorPanelOpen() const;

	/** 엘리베이터를 다른 사람이 잡고 있을 때 부른다. (꾹 누르기 미션 "오래 잡아두기")
	 *  창에 "깃충돌러가 엘리베이터를 잡고 있어요 · 4초" 카드가 뜨고 층 버튼이 잠긴다. Seconds가 지나면 저절로 풀린다.
	 *  창이 닫혀 있어도 기억해 뒀다가 열 때 남은 초로 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetElevatorLocked(const FText& HolderName, float Seconds);

	/** 엘리베이터 잠김을 바로 푼다. (잡고 있던 사람이 중간에 손을 뗐을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearElevatorLock();

	/** 엘리베이터가 지금 잠겨 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsElevatorLocked() const;

	/** 메신저 창이 수다를 다 못 끝내고 닫히면 방송된다. (미션 취소)
	 *  플레이어가 Esc를 눌렀을 때, 창이 열린 채로 스턴에 걸렸을 때(ShowMyStun: 부장에게 걸림 · 몸통 박치기에 맞음).
	 *  방송될 때 창은 이미 닫혀 있고 커서도 숨겨져 있다. 미션 담당이 바인딩해서 미션을 취소하면 된다. (스턴은 따로 볼 필요 없음)
	 *  CloseMessenger로 닫을 때(수다 완료)는 방송하지 않는다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitMessengerCancelled OnMessengerCancelled;

	/** 사내 메신저 창을 연다. (미션 7: 자기 자리에서 E) 지난번 대화는 지우고 빈 대화로 연다.
	 *  열려 있는 동안 커서가 보이고, 키보드 · 마우스는 메신저 창만 받는다. → 캐릭터가 못 움직이고, Esc를 누르면 닫힌다.
	 *  PartnerName: 대화 상대 이름 (예: "옆 팀 김대리"). 비우면 WBP에 적어 둔 이름 그대로 */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void OpenMessenger(const FText& PartnerName);

	/** 사내 메신저 창을 닫는다. 커서를 숨기고 게임 조작으로 돌아간다. (수다를 끝냈을 때)
	 *  이걸로 닫으면 OnMessengerCancelled는 방송하지 않는다. 스턴에 걸렸을 때는 ShowMyStun이 알아서 닫는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void CloseMessenger();

	/** 메신저 창이 열려 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsMessengerOpen() const;

	/** 메신저 대화 맨 아래에 말풍선을 붙인다. 대화가 넘치면 저절로 맨 아래로 스크롤된다. (OpenMessenger 다음에 부른다)
	 *  bMine true = 내 말(오른쪽 파란 말풍선), false = 상대 말(왼쪽 흰 말풍선 + 동그란 프로필) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddMessengerMessage(const FText& Message, bool bMine);

	/** 메신저에서 답장을 고르면 방송된다. (클릭 또는 1 · 2 · 3 키, 0 = 1번 답장)
	 *  방송될 때 고른 답장은 이미 내 말풍선으로 붙어 있고, 답장 버튼은 숨겨져 있다. (두 번 고르기 방지)
	 *  미션 담당이 바인딩해서 진행을 올리고, 상대의 다음 말(AddMessengerMessage) · 다음 답장(SetMessengerReplies)을 넣으면 된다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitReplySelected OnMessengerReplySelected;

	/** 메신저 답장 버튼을 채운다. 최대 3개(1 · 2 · 3번), 남는 줄은 숨는다.
	 *  빈 배열이면 답장을 모두 숨긴다. (상대가 말하는 중) 창을 열면 비워지니까 OpenMessenger 다음에 부른다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMessengerReplies(const TArray<FText>& Replies);

	/** 메신저 수다 진행을 바꾼다. 예: (2, 3, 10) → "수다 ●●○ 2 / 3 · 끝까지 하면 +10"
	 *  Total이 0이면 진행 표시를 숨긴다. 창을 열면 비워지니까 OpenMessenger 다음에 부른다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMessengerProgress(int32 Done, int32 Total, int32 Reward);

	/** 메신저 창에 부장 경고 띠를 띄운다. Meters = 부장까지 거리(m) → "부장 접근 중 · 6m  걸리면 잔소리 스턴, 창이 닫혀요"
	 *  거리가 바뀔 때마다 다시 부르면 숫자만 바뀐다. 창을 열면 띠는 꺼진 채로 시작한다.
	 *  보통은 HUD 매니저가 창이 열려 있는 동안 부장(QuitBoss 태그가 붙은 액터)과의 거리를 보고 저절로 부른다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowMessengerBossWarning(float Meters);

	/** 메신저 창의 부장 경고 띠를 숨긴다. (부장이 멀어졌을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideMessengerBossWarning();

	/** 결과 화면에서 "나가기"를 누르면 방송된다. 방을 나가서 메인 메뉴로 가는 건 받는 쪽(게임 쪽)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitResultButtonClicked OnResultLeaveClicked;

	/** 결과 화면에서 "로비로 돌아가기"를 누르면 방송된다. 로비로 옮기는 건 받는 쪽(게임 쪽)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitResultButtonClicked OnResultLobbyClicked;

	/** 경기 결과 화면을 띄운다. (경기가 끝났을 때)
	 *  화면 전체를 덮고, 커서가 보이고, 키보드 · 마우스는 결과 화면만 받는다. → 캐릭터가 못 움직인다.
	 *  열려 있던 엘리베이터 · 메신저 창과 상호작용 안내는 닫는다. 메신저는 미션 취소를 알리지 않는다. (경기가 끝나서)
	 *  테스트할 때는 Info 핀에 Make Preview Result(시안의 4명)를 연결하면 된다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowResult(const FQuitResultInfo& Info);

	/** 결과 화면을 닫고 게임 조작으로 돌아간다.
	 *  보통은 로비로 이동하면서 맵이 바뀌어 저절로 사라지니 부를 일이 거의 없다. (테스트용) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideResult();

	/** 결과 화면이 떠 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsResultShown() const;

	/** 로비에서 "준비" / "준비 취소"를 누르면 방송된다. 준비 상태를 서버에 알리는 건 받는 쪽(게임 쪽)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitLobbyButtonClicked OnLobbyReadyClicked;

	/** 로비에서 "나가기"를 누르면 방송된다. 방을 나가서 메인 메뉴로 가는 건 받는 쪽(게임 쪽)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitLobbyButtonClicked OnLobbyLeaveClicked;

	/** 로비 채팅 칸에서 Enter로 보내면 방송된다. 서버로 보내는 건 받는 쪽(HUD 매니저)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitLobbyChatSubmitted OnLobbyChatSubmitted;

	/** 로비 화면을 띄우거나, 이미 떠 있으면 내용만 바꾼다. (경기 시작 전 대기 시간)
	 *  처음 띄울 때 화면 전체를 덮고, 커서가 보이고, 키보드 · 마우스는 로비만 받는다. → 캐릭터가 못 움직인다.
	 *  테스트할 때는 Info 핀에 Make Preview Lobby(시안의 4명)를 연결하면 된다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowLobby(const FQuitLobbyInfo& Info);

	/** 로비 화면을 닫고 게임 조작으로 돌아간다. (경기가 시작될 때 HUD 매니저가 부른다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideLobby();

	/** 로비 화면이 떠 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsLobbyShown() const;

	/** 로비 소식 한 줄을 붙인다. 예: "깃충돌러 님이 들어왔어요 · 2 / 4" (보통은 HUD 매니저가 저절로 부른다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddLobbyNotice(const FText& Message);

	/** 로비 소식을 모두 지운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearLobbyNotices();

	/** 로비 채팅 한 줄을 붙인다. 이름은 자리 색. bIsMe = 내가 보낸 글 (소리 없이 맨 아래로) (보통은 HUD 매니저가 저절로 부른다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddLobbyChat(const FText& PlayerName, const FText& Message, FLinearColor NameColor, bool bIsMe);

	/** 로비 채팅 칸을 켜고 끈다. (내 채팅 연결이 오면 HUD 매니저가 켠다) */
	void SetLobbyChatEnabled(bool bEnabled);

	/** 로비 채팅 칸을 보이거나 숨긴다. (HUD 매니저의 bEnableLobbyChat) */
	void SetLobbyChatShown(bool bShown);

	/** Esc 메뉴에서 방 나가기를 확인하면 방송된다. 메인 메뉴로 가는 건 받는 쪽(HUD 매니저)이 한다. */
	UPROPERTY(BlueprintAssignable, Category = "Quit|UI")
	FOnQuitMenuRequest OnMenuLeaveClicked;

	/** Esc 메뉴를 연다. 열었으면 true. 결과 화면 · 로비 · 메신저가 떠 있으면 열지 않는다. (그 창들도 화면을 덮고 키를 받는다)
	 *  떠 있는 동안 키보드 · 마우스는 메뉴만 받는다. 게임은 계속되고 내 캐릭터만 멈춘다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	bool OpenMenu();

	/** Esc 메뉴를 닫고, 밑에 떠 있는 창에 맞게 입력 모드를 돌려놓는다. (아무것도 없으면 게임 조작) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void CloseMenu();

	/** Esc 메뉴가 떠 있으면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsMenuOpen() const;

	/** Esc 메뉴의 "지금 방" 칸. RoomName이 비어 있으면(방이 없는 테스트 맵) 칸을 숨긴다. (보통은 HUD 매니저가 부른다) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetMenuRoom(const FText& RoomName, int32 PlayerCount, int32 MaxPlayers);

	/** 메뉴가 떠 있을 때 Esc처럼 "뒤로"로 쓸 두 번째 키. HUD 매니저가 시작할 때 메뉴를 여는 두 번째 키(PIE 테스트용 End)를 넣는다. */
	void SetMenuAltKey(const FKey& Key);

protected:
	/** 게임에서만 한 번 불린다. 엘리베이터 창의 층 선택 이벤트, 이동 연출의 "다 어두워짐" 알림, 메신저 창의 Esc · 답장 선택,
	 *  결과 화면 · 로비 · Esc 메뉴의 버튼을 연결한다. */
	virtual void NativeOnInitialized() override;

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

	/** 분노 게이지 순위 칸. 평소엔 숨겨 두고 Tab으로 켜고 끈다. 처음 상태는 WBP에서 정한 Visibility(Collapsed)를 따른다.
	 *  (WBP_HUD 안 이름: RankingWidget) */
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

	/** 엘리베이터 층 선택 창. 평소엔 숨어 있다. (WBP_HUD 안 이름: ElevatorWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitElevatorWidget> ElevatorWidget;

	/** 사내 메신저 창. 평소엔 숨어 있다. 화면 전체를 덮는다. (WBP_HUD 안 이름: MessengerWidget) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitMessengerWidget> MessengerWidget;

	/** 엘리베이터 이동 연출(화면 어두워짐 + 도착 층 카드). 화면 전체를 덮는다. (WBP_HUD 안 이름: ElevatorTransition) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitElevatorTransitionWidget> ElevatorTransition;

	/** 경기 결과 화면. 평소엔 숨어 있다. 화면 전체를 덮고, 모든 칸보다 위(Hierarchy 맨 아래)에 둔다. (WBP_HUD 안 이름: ResultWidget)
	 *  Optional: 아직 안 넣었어도 WBP_HUD가 컴파일된다. (결과 화면을 만드는 중에 합치기를 해도 HUD가 안 깨지게) 없으면 ShowResult가 아무것도 안 한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UQuitResultWidget> ResultWidget;

	/** 로비 화면. 경기 시작 전에만 뜬다. 화면 전체를 덮고, 결과 화면 바로 아래(ZOrder 150)에 둔다. (WBP_HUD 안 이름: LobbyWidget)
	 *  Optional: 아직 안 넣었어도 WBP_HUD가 컴파일된다. 없으면 ShowLobby가 아무것도 안 한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UQuitLobbyWidget> LobbyWidget;

	/** Esc 메뉴. 평소엔 숨어 있다. 화면 전체를 덮고, 결과 화면보다도 위(ZOrder 300)에 둔다. (WBP_HUD 안 이름: MenuWidget)
	 *  Optional: 아직 안 넣었어도 WBP_HUD가 컴파일된다. 없으면 Esc를 눌러도 아무 일 없다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UQuitMenuWidget> MenuWidget;

	/** 사직서 배너 제목 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LetterBannerTitle = FText::FromString(TEXT("사직서 획득!"));

	/** 사직서 배너 아래 줄: 분노 게이지가 이미 100일 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LetterBannerReadyText = FText::FromString(TEXT("분노 게이지 100 · 정문으로 달려요!"));

	/** 사직서 배너 아래 줄: 분노 게이지가 아직 100이 아닐 때 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText LetterBannerNotReadyText = FText::FromString(TEXT("분노 게이지를 100까지 채우고 정문으로!"));

	/** 사직서를 든 채로 분노 게이지가 100이 된 순간 배너 제목. 아래 줄은 LetterBannerReadyText */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText QuitReadyBannerTitle = FText::FromString(TEXT("퇴사 가능!"));

	/** 퇴사할 수 있는 분노 게이지. 이 값 이상 + 사직서 = 탈출 조건 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 QuitAnger = 100;

	/** 사직서가 나오기 전 몸통 박치기 칸의 잠김 이유. Shift+Enter로 줄을 바꿀 수 있다.
	 *  (사직서를 든 동안의 잠김 이유는 BodySlamSlot의 Details → Locked Reason) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (MultiLine = "true"))
	FText SkillsLockedReason = FText::FromString(TEXT("사직서가 나오면\n사용 가능"));

	/** 디자이너 미리보기: 사직서를 든 화면으로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewHoldingLetter = false;

	/** 디자이너 미리보기: 사직서가 나오기 전 화면으로 보기(몸통 박치기 잠김). 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewSkillsLocked = false;

private:
	/** 엘리베이터 창에서 층을 골랐을 때: 창을 닫고 화면을 어둡게 한다. 고른 층은 다 어두워질 때까지 기억해 둔다. */
	UFUNCTION()
	void HandleElevatorFloorSelected(int32 FloorIndex);

	/** 이동 연출에서 화면이 다 어두워졌을 때: 기억해 둔 층을 OnElevatorFloorSelected로 알린다. */
	void HandleElevatorScreenDark();

	/** 메신저 창에서 Esc를 눌렀을 때: 미션 취소(CancelMessenger) */
	UFUNCTION()
	void HandleMessengerCancelRequested();

	/** 메신저 창이 열려 있으면 닫고(커서도 숨김) OnMessengerCancelled로 알린다. Esc와 스턴이 같이 쓴다. */
	void CancelMessenger();

	/** 메신저 창에서 답장을 골랐을 때: 그대로 OnMessengerReplySelected로 알린다. */
	UFUNCTION()
	void HandleMessengerReplySelected(int32 ReplyIndex);

	/** 결과 화면에서 "나가기"를 눌렀을 때: 그대로 OnResultLeaveClicked로 알린다. */
	UFUNCTION()
	void HandleResultLeaveClicked();

	/** 결과 화면에서 "로비로 돌아가기"를 눌렀을 때: 그대로 OnResultLobbyClicked로 알린다. */
	UFUNCTION()
	void HandleResultLobbyClicked();

	/** 로비에서 "준비" / "준비 취소"를 눌렀을 때: 그대로 OnLobbyReadyClicked로 알린다. */
	UFUNCTION()
	void HandleLobbyReadyClicked();

	/** 로비에서 "나가기"를 눌렀을 때: 그대로 OnLobbyLeaveClicked로 알린다. */
	UFUNCTION()
	void HandleLobbyLeaveClicked();

	/** 로비 채팅 칸에서 Enter로 보냈을 때: 그대로 OnLobbyChatSubmitted로 알린다. */
	UFUNCTION()
	void HandleLobbyChatSubmitted(const FString& Message);

	/** Esc 메뉴에서 계속하기 · Esc를 눌렀을 때: 메뉴를 닫는다. */
	UFUNCTION()
	void HandleMenuCloseRequested();

	/** Esc 메뉴에서 방 나가기를 확인했을 때: 그대로 OnMenuLeaveClicked로 알린다. */
	UFUNCTION()
	void HandleMenuLeaveRequested();

	/** 메뉴를 닫은 뒤: 밑에 떠 있는 창에 맞는 입력 모드로 돌려놓는다.
	 *  결과 화면 · 로비 · 메신저 = UI 전용(그 창이 키를 받음), 엘리베이터 창 = UI + 게임, 아무것도 없으면 게임 조작 */
	void RestoreInputMode();

	/** 사직서가 있는 층을 기억하고, 엘리베이터 창이 열려 있으면 바로 바꾼다. */
	void SetLetterFloor(int32 FloorIndex);

	/** 엘리베이터 창이 열려 있으면 지금 층 · 사직서 층 표시를 다시 넣는다. (닫혀 있으면 열 때 넣는다) */
	void RefreshElevatorFloors();

	/** true: 마우스 커서를 보이고 UI 클릭을 받는다. false: 커서를 숨기고 게임 조작으로 돌아간다. */
	void SetCursorMode(bool bShowCursor);

	/** 내 화면의 HUD 매니저(AQuitHUD). 커서 · 입력 모드를 바꿀 때 쓴다. 없으면 nullptr */
	AQuitHUD* GetQuitHUD() const;

	/** 정문 위치 표시를 탈출 조건(사직서 + 분노 게이지 100)을 갖췄을 때만 켠다. */
	void RefreshGateMarker();

	/** 몸통 박치기 칸을 지금 상태에 맞게 잠그고 푼다. 못 쓰는 이유가 두 가지라 이유 문장도 같이 고른다.
	 *  사직서를 든 동안 → 칸의 Locked Reason / 사직서가 나오기 전 → SkillsLockedReason / 둘 다 아니면 풀림 */
	void RefreshBodySlamLock();

	/** 마지막으로 받은 남은 근무 시간(초). 게임 로그 시각을 찍을 때 쓴다. */
	float LastRemainingSeconds = 0.f;

	/** 마지막으로 받은 분노 게이지(0 ~ 100). 사직서 배너 아래 줄 · 정문 위치 표시를 정할 때 쓴다. */
	int32 LastAnger = 0;

	/** 지금 사직서를 든 화면인지. 위젯이 다시 만들어져도 이 값으로 다시 칠한다. */
	bool bHoldingLetter = false;

	/** 스킬이 풀렸는지(사직서가 나왔는지). 처음엔 잠김. 위젯이 다시 만들어져도 이 값으로 다시 칠한다. */
	bool bSkillsUnlocked = false;

	/** 지금 층. SetCurrentFloor로 받은 값 (-1 = 아직 모름) */
	int32 CurrentFloor = INDEX_NONE;

	/** 사직서가 있는 층. ShowLetter… 함수들로 받은 값 (-1 = 모름 · 아직 없음) */
	int32 LetterFloor = INDEX_NONE;

	/** 사직서를 내가 들고 있는지. 들고 있으면 내가 층을 옮길 때 사직서 층도 같이 바뀐다. */
	bool bLetterWithMe = false;

	/** 엘리베이터에서 고른 층. 화면이 다 어두워지면 알리고 지운다. (-1 = 고른 층 없음) */
	int32 PendingElevatorFloor = INDEX_NONE;

	/** 순위 값이 하나라도 들어왔는지. 없으면 Tab을 눌러도 빈 판을 띄우지 않는다. */
	bool bHasRankingEntries = false;

	/** Tab으로 펼친 상태인지 (순위 칸 + 포스트잇). 순위 칸이 실제로 떠 있는지와 따로 기억한다.
	 *  순위 값이 없어서 순위 칸이 못 뜬 테스트 맵에서도 포스트잇은 Tab으로 펴고 접을 수 있게 */
	bool bTabInfoShown = false;
};