// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FrameWork/QTTypes.h"              // EQTMatchPhase · EQTLetterState를 쓰려고 (성은님 파트)
#include "UI/QuitRankingRowWidget.h"        // FQuitRankingEntry를 쓰려고
#include "UI/QuitGameLogRowWidget.h"        // EQuitLogType을 쓰려고
#include "QuitHUD.generated.h"

class UQuitHUDWidget;
class UQuitNameplateComponent;
class UQuitNameplateWidget;
class UWidget;
class UTexture2D;
class UItemDefinition;
class APawn;
class APlayerState;
class AQTGameState;
class AQTPlayerState;

/**
  QUIT의 HUD 매니저 (담당: UI 파트)
  - 내 화면에 띄울 UI 위젯을 만들고 들고 있는다.
  - 마우스 커서와 입력 모드(게임 조작 ↔ UI 클릭)를 바꾸는 함수를 제공한다.
  - HUD는 로컬 플레이어(이 컴퓨터에서 조작하는 플레이어)에게만 생긴다.
	리슨 서버의 방장 컴퓨터에도 HUD는 방장 것 하나뿐이다.
  - 게임 값(AQTGameState · AQTPlayerState)을 0.1초마다 읽어서, 바뀐 것만 HUD 위젯에 넣는다.
	남은 시간 · 지금 층 · 분노 게이지 · 순위 · 사원증 · 사직서 상태 · 게임 로그 · 인벤토리
  - 이벤트를 기다리지 않고 직접 읽는 이유: 클라이언트는 값이 복제되는 순서가 매번 달라서
	접속 직후나 GameState가 늦게 오면 이벤트를 놓칠 수 있다. 복제된 값은 언제 읽어도 최신이라 놓칠 일이 없다.
  - 메신저 창이 열려 있는 동안 부장(BossTag 태그가 붙은 액터)과의 거리를 보고,
	BossWarningDistance 안이면 메신저에 부장 경고 띠 "부장 접근 중 · 6m"를 띄운다.
  - 모든 회사원 캐릭터 머리 위 명찰에 이름 · 자리 색 · 사직서 · 스턴을 넣는다. (0.1초마다, 바뀐 것만 다시 칠함)
	캐릭터에 명찰 컴포넌트가 없으면 이 컴퓨터에서만 보이는 명찰을 HUD가 직접 붙인다. → 캐릭터 BP를 고치지 않아도 된다.
	(내 캐릭터 명찰은 명찰 컴포넌트가 숨긴다. 내 정보는 사원증에 있어서)
  - 내 인벤토리 두 칸에 들고 있는 아이템의 아이콘 · 이름을 넣는다. (0번 칸 = 일반 아이템: Q 사용 · G 버리기, 1번 칸 = 미션 아이템)
	아이콘 · 이름은 아이템 DA(UItemDefinition)의 Icon · DisplayName을 쓴다. 아이템이 바뀐 칸만 다시 채운다.
  - QT 게임 모드가 아닌 맵(GameState가 AQTGameState가 아님)에서는 게임 값을 읽지 않는다. → 테스트 키만으로 확인할 수 있다.
	부장 경고만은 GameState 없이 태그로 부장을 찾아서, 테스트 맵에서도 돈다.

  사용법: BP_QuitHUD의 HUDWidgetClass에 WBP_HUD를 넣고,
		  GameMode의 HUD Class를 BP_QuitHUD로 지정한다.
 */
UCLASS()
class QUIT_API AQuitHUD : public AHUD
{
	GENERATED_BODY()

public:
	/** 층 위치 · 자리 색 기본값을 넣는다. */
	AQuitHUD();

	/** 게임 조작 모드: 커서를 숨기고 입력을 게임에만 보낸다. (창을 닫을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetGameInputMode();

	/** UI 조작 모드: 커서를 보이고 UI 클릭을 받는다. 이동 같은 게임 입력도 계속 받는다.
	 *  (엘리베이터 창을 열 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetUIInputMode();

	/** UI 전용 모드: 커서를 보이고, 키보드 · 마우스를 UI에만 보낸다. 이동 · 시점 같은 게임 입력은 멈춘다.
	 *  키보드는 FocusWidget이 받는다. (메신저 창을 열 때: Esc · 답장 1 · 2 · 3을 창이 받음) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetUIOnlyInputMode(UWidget* FocusWidget);

	/** 지금 화면에 떠 있는 게임 HUD 위젯. 아직 안 만들어졌으면 nullptr */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	UQuitHUDWidget* GetHUDWidget() const { return HUDWidget; }

protected:
	virtual void BeginPlay() override;

	/** 게임이 시작되면 만들 HUD 위젯 클래스. BP_QuitHUD에서 WBP_HUD를 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI")
	TSubclassOf<UQuitHUDWidget> HUDWidgetClass;

	/** 게임 값을 몇 초마다 읽을지. 시계는 초 단위로만 바뀌어서 0.1초면 충분하다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game", meta = (ClampMin = "0.02"))
	float RefreshInterval = 0.1f;

	/** 층마다 가운데 위치 (배열 0번 = B1, 1 = 1층, 2 = 2층, 3 = 3층).
	 *  캐릭터와 가장 가까운 점의 층을 그 캐릭터가 있는 층으로 본다. (높이는 안 보고 X · Y만 본다)
	 *  MainMap은 층이 위아래로 쌓인 게 아니라 Y축으로 나란히 놓여 있다. 기본값은 MainMap 층별 바닥 가운데. (생성자에서 넣음)
	 *  맵에서 층 위치가 바뀌면 BP_QuitHUD의 Class Defaults에서 고친다.
	 *  비워 두면 층을 계산하지 않는다. (층은 테스트 키로만 바뀜) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game")
	TArray<FVector> FloorCenters;

	/** 사직서가 처음 나타나는 층 (2층 사무실 가운데 탁자) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game", meta = (ClampMin = "0", ClampMax = "3"))
	int32 LetterSpawnFloor = 2;

	/** 자리 색 (배열 0번 = 1번 자리). 기본값은 시안 로비 사원증 색: 파랑 #3D7BF0 · 주황 #E8742A · 보라 #9A63F0 · 청록 #1FA898 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game")
	TArray<FLinearColor> SeatColors;

	/** 매치가 시작되기 전에 시계에 보여 줄 시간(초). 기본 12분 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game", meta = (ClampMin = "0"))
	float WaitingTimeSeconds = 720.f;

	/** 분노 게이지가 오르면 "미션 완료 +10" 로그를 남긴다.
	 *  미션 쪽에서 미션 이름으로 로그를 남기게 되면 끈다. (같은 일이 로그에 두 번 나오지 않게) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game")
	bool bLogAngerGain = true;

	/** 메신저 창이 열려 있는 동안 부장과의 거리를 보고 경고 띠를 저절로 켜고 끈다.
	 *  미션 쪽에서 직접 ShowMessengerBossWarning을 부르게 되면 끈다. (둘이 서로 덮어쓰지 않게) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game")
	bool bAutoBossWarning = true;

	/** 부장을 찾는 태그. 부장 액터의 Actor 쪽 Tags에 이 이름이 있어야 한다. (Component Tags 말고) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game")
	FName BossTag = TEXT("QuitBoss");

	/** 부장이 이 거리(m) 안에 들어오면 메신저에 경고 띠를 띄운다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Game", meta = (ClampMin = "0.0"))
	float BossWarningDistance = 15.f;

	/** 머리 위 명찰 위젯. BP_QuitHUD에서 WBP_Nameplate를 넣는다. 비워 두면 명찰을 쓰지 않는다.
	 *  캐릭터에 명찰 컴포넌트(QuitNameplateComponent)가 없으면 이 위젯으로 명찰을 붙인다. 있으면 그걸 쓴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Nameplate")
	TSubclassOf<UQuitNameplateWidget> NameplateWidgetClass;

	/** HUD가 붙이는 명찰의 높이(cm). 캐릭터 가운데(캡슐 중심)에서 위로. 명찰의 아래 끝이 이 높이에 온다.
	 *  캐릭터 키에 맞춰 BP_QuitHUD에서 조절한다. (캐릭터 BP에 직접 붙인 명찰은 그 컴포넌트 위치를 따른다) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Nameplate")
	float NameplateHeight = 120.f;

	/** 아이템 DA의 Icon이 비어 있을 때 인벤토리 칸에 대신 보여 줄 그림. BP_QuitHUD에서 Icon_Unknown을 넣는다.
	 *  비워 두면 아이콘 없는 아이템을 주웠을 때 칸이 빈 것처럼 보인다. (들고 있는데 안 보이면 Q를 눌러야 하는지 모름) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Inventory")
	TObjectPtr<UTexture2D> MissingItemIcon;

private:
	/** 게임 값을 읽어서 바뀐 것만 HUD에 넣는다. RefreshInterval마다 불린다. */
	void RefreshFromGame();

	/** 남은 시간 · 근무 시작 / 끝 로그 */
	void RefreshMatch(const AQTGameState* GameState);

	/** 내 캐릭터가 있는 층 */
	void RefreshMyFloor();

	/** 분노 게이지 · 순위 · 사원증 · 게이지 로그 */
	void RefreshPlayers(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState);

	/** 사직서 알림 · 사직서 든 화면 · 사직서 로그 */
	void RefreshLetter(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState);

	/** 메신저 창이 열려 있으면 부장과의 거리를 보고 경고 띠를 켜고 끈다. GameState가 없어도 돈다. */
	void RefreshBossWarning();

	/** 모든 회사원 명찰에 이름 · 자리 색 · 사직서 · 스턴을 넣는다. 명찰이 없는 캐릭터에는 붙인다. */
	void RefreshNameplates(const AQTGameState* GameState);

	/** 캐릭터의 명찰 컴포넌트. 없으면 이 컴퓨터에서만 보이는 명찰을 붙여서 돌려준다. (NameplateWidgetClass가 비어 있으면 붙이지 않음) */
	UQuitNameplateComponent* FindOrAddNameplate(APawn* Pawn) const;

	/** 내 인벤토리 두 칸. 들고 있는 아이템이 바뀐 칸만 다시 채운다. (줍기 · Q 사용 · G 버리기) */
	void RefreshInventory(const AQTPlayerState* MyPlayerState);

	/** 인벤토리 칸 하나에 아이템의 아이콘 · 이름을 넣는다. Item이 nullptr이면 칸을 비운다. */
	void FillInventorySlot(int32 SlotIndex, const UItemDefinition* Item, bool bIsMissionItem);

	/** 게임 로그 한 줄. 처음 한 번 다 읽기 전에는 남기지 않는다. (접속하자마자 지난 일이 쏟아지지 않게) */
	void AddGameLog(EQuitLogType Type, const FText& PlayerName, const FText& Message);

	/** 위치가 몇 층인지. FloorCenters가 비어 있으면 -1 */
	int32 GetFloorAt(const FVector& Location) const;

	/** 플레이어가 몇 층에 있는지. 캐릭터가 없거나 모르면 -1 */
	int32 GetPlayerFloor(const APlayerState* PlayerState) const;

	/** 자리 색. 자리 번호가 범위 밖이면 흰색 */
	FLinearColor GetSeatColor(int32 SeatNumber) const;

	/** 자리 번호(1 ~ 4). 먼저 들어온 순서(PlayerId가 작은 순)로 정해서 모든 컴퓨터에서 같은 번호가 나온다. */
	static int32 GetSeatNumber(const AQTGameState* GameState, const APlayerState* PlayerState);

	/** 화면에 보일 이름. 이름이 아직 안 왔으면 "회사원 2"처럼 자리 번호로 */
	static FText GetDisplayName(const AQTGameState* GameState, const APlayerState* PlayerState);

	/** 순위 두 개가 같은지. 같으면 다시 그리지 않는다. */
	static bool IsSameRanking(const TArray<FQuitRankingEntry>& A, const TArray<FQuitRankingEntry>& B);

	/** 만들어 둔 HUD 위젯. UPROPERTY로 들고 있어야 가비지 컬렉션에 지워지지 않는다. */
	UPROPERTY()
	TObjectPtr<UQuitHUDWidget> HUDWidget;

	/** 게임 값 읽기 타이머 */
	FTimerHandle RefreshTimer;

	// ↓ 지난번에 읽은 값. 이번 값과 비교해서 바뀐 것만 HUD에 넣는다.

	/** 처음 한 번 다 읽었는지. 이게 true가 된 뒤부터 로그를 남긴다. */
	bool bSnapshotReady = false;

	/** 지난번 매치 상태 */
	EQTMatchPhase LastPhase = EQTMatchPhase::WaitingToStart;

	/** 끝 로그를 이미 남겼는지 */
	bool bEndLogged = false;

	/** 지난번 내 층 (-1 = 아직 안 넣음) */
	int32 LastMyFloor = INDEX_NONE;

	/** 지난번 내 분노 게이지 (-1 = 아직 안 넣음) */
	int32 LastMyAnger = INDEX_NONE;

	/** 지난번 사원증 이름 · 자리 번호 */
	FText LastIdCardName;
	int32 LastIdCardSeat = 0;

	/** 플레이어별 지난번 분노 게이지. 처음 보는 플레이어인지도 이걸로 안다. */
	TMap<TWeakObjectPtr<APlayerState>, int32> LastAngers;

	/** "분노 게이지 100 · 퇴사 가능" 로그를 이미 남긴 플레이어 */
	TSet<TWeakObjectPtr<APlayerState>> QuitReadyPlayers;

	/** 지난번 순위 */
	TArray<FQuitRankingEntry> LastRanking;

	/** 지난번 사직서: 풀렸는지 · 상태 · 들고 있던 사람 */
	bool bLastLetterReleased = false;
	EQTLetterState LastLetterState = EQTLetterState::Locked;
	TWeakObjectPtr<APlayerState> LastLetterHolder;

	/** 들고 있던 사람이 마지막으로 있던 층. 떨어뜨렸을 때 몇 층에 떨어졌는지 보여 주려고 */
	int32 LastHolderFloor = INDEX_NONE;

	/** 지난번 인벤토리 칸에 넣은 아이템 (General = 0번 칸, Mission = 1번 칸)
	 *  아이템 DA는 에셋이라 HUD가 붙잡아 둘 필요가 없어서 약한 포인터로 무엇이었는지만 기억한다. */
	TWeakObjectPtr<const UItemDefinition> LastGeneralItem;
	TWeakObjectPtr<const UItemDefinition> LastMissionItem;

	/** 찾아 둔 부장. 아직 못 찾았거나 없어지면 다음에 다시 찾는다. */
	TWeakObjectPtr<AActor> BossActor;
};
