// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FrameWork/QTTypes.h"              // EQTMatchPhase · EQTLetterState를 쓰려고 (성은님 파트)
#include "UI/QuitRankingRowWidget.h"        // FQuitRankingEntry를 쓰려고
#include "UI/QuitGameLogRowWidget.h"        // EQuitLogType을 쓰려고
#include "UI/QuitTodoRowWidget.h"           // FQuitTodoEntry를 쓰려고
#include "UI/QuitLobbyWidget.h"             // FQuitLobbyInfo를 쓰려고
#include "InputCoreTypes.h"                 // FKey · EKeys (순위 칸을 켜고 끄는 키)
#include "QuitHUD.generated.h"

class UQuitHUDWidget;

class UUserWidget;
class UQTGameInstance;

class UQuitNameplateComponent;
class UQuitNameplateWidget;
class UQuitMissionMarkerComponent;
class UQuitMissionMarkerWidget;
class UWidget;
class UTexture2D;
class UItemDefinition;
class APawn;
class APlayerState;
class AQTGameState;
class AQTPlayerState;
class AMissionActor;
class UMaterialInterface;
class APostProcessVolume;
class UWorld;
class USoundBase;
class UAudioComponent;
class UQuitMissionSoundComponent;

/** 로비 소식용으로 HUD가 기억해 두는 참가자 한 명 (지난번에 본 이름 · 준비 상태 · 들어온 시각). 블루프린트에는 안 보인다. */
struct FQuitLobbyMember
{
	/** 지난번에 본 이름. 나갔을 때 "○○ 님이 나갔어요"에 쓴다. (나간 뒤에는 PlayerState가 없어서) */
	FText Name;

	/** 지난번에 본 준비 상태. 바뀌면 "준비했어요" / "준비를 취소했어요" */
	bool bReady = false;

	/** 처음 본 시각(이 컴퓨터 시계). "들어왔어요"는 이 시각에서 조금 지난 뒤에 띄운다. */
	double JoinTime = 0.0;

	/** "들어왔어요"를 이미 띄웠는지 */
	bool bJoinAnnounced = false;
};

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
  - 경기가 끝나면 결과 화면을 띄운다. 순위 · 분노 게이지 · 누가 퇴사했는지는 서버가 정한 결과(FQTMatchResult)를 그대로 쓰고,
	방 이름은 방장 닉네임으로 "TIL장인의 방"처럼 만든다. 결과 화면의 "나가기"를 누르면 메인 메뉴 맵으로 돌아간다.
  - 메인 메뉴에서 정한 닉네임(UQuitNicknameSubsystem)으로 내 이름을 바꿔 달라고 서버에 요청한다. (맵이 열릴 때 한 번)
  - 포스트잇 "오늘의 할 일"에 내가 있는 층의 미션을 넣는다. (열림 · 지금 가능(필요한 아이템을 듦) · 완료(쿨타임, 다시 열림까지 카운트다운))
	엘리베이터 · 곳곳(여러 층) 미션도 그 미션이 놓인 층 포스트잇에 나온다. 한 층에 같은 번호가 여러 개면 한 줄로 합친다.
  - Tab(RankingKey)을 누르면 분노 게이지 순위 칸을 켜고 끈다. 키는 HUD가 직접 받는다. (캐릭터 BP · 입력 에셋을 고치지 않음)
	bRankingHoldToShow를 켜면 누르고 있는 동안만 보인다.
  - Esc(MenuKey)를 누르면 Esc 메뉴를 연다. 키는 HUD가 직접 받는다. PIE에서는 Esc가 플레이를 멈춰서(에디터 단축키) MenuAltKey(End)로도 연다.
	메뉴를 열 때 "지금 방" 칸(방 이름 · 인원)을 넣고, 떠 있는 동안 0.1초마다 인원을 다시 넣는다.
	메뉴에서 방 나가기를 확인하면 메인 메뉴 맵으로 간다. (결과 화면 · 로비의 나가기와 같은 방법)
  - 지금 E를 누르면 반응할 물건에 외곽선을 그린다. (근처에서 에임을 대면 켜짐, 내 화면에서만)
	미션은 미션 쪽 E 판정과, 아이템 · 사직서는 캐릭터 줍기 판정과 같은 규칙으로 골라서 "외곽선이 켜진 물건 = E를 누르면 실행되는 것"이 되게 한다.
  - 경기 시작 전(대기 시간)에는 로비 화면을 띄운다. 참가자 카드(자리 순) · 방 이름 · 인원 · 준비 상태를 넣고,
	들어옴 · 나감 · 준비를 로비 소식으로 한 줄씩 남긴다. 경기가 시작되면 로비를 닫는다.
	준비 상태는 서버가 바꿔서 복제하는 PlayerState의 준비 값(성은님 파트 is_ready)을 읽고, 준비 버튼은 server_set_ready로 서버에 보낸다.
  - 미션 물건 · 바닥 아이템 위에 위아래로 움직이는 화살표를 띄운다. (가까이 가면 진해지고, 내 층 것만, 내 화면에서만)
	미션은 포스트잇에 나오는 것 중 지금 할 수 있는 것, 아이템은 맵에 놓인 것(사직서는 뺌). 다시 나온 아이템도 0.1초마다 찾아서 저절로 붙는다.
  - 소리: 로비(대기 시간) · 경기 중 배경음을 경기 단계에 맞춰 바꿔 틀고(앞 곡은 줄어들고 새 곡은 커짐), 결과 화면이 뜨면 결과 음악을 한 번 튼다.
	내 인벤토리에 아이템이 들어올 때 · 내 분노 게이지가 오를 때(미션 성공) · 내가 스턴에 걸리거나 들고 있던 사직서를 잃을 때 효과음을 낸다.
	모두 내 화면에서만 나는 2D 소리다. 배경음 에셋은 Sound Class를 SC_BGM으로 해 둬서 설정 창 배경음 슬라이더를, 효과음은 효과음 슬라이더를 따른다.
	경기 중에는 사무실 소음(앰비언스)을 작게 깔아 둔다.
	미션 소리(하는 동안 · 연타 · 끝냄 · 다시 열림)는 HUD에 붙은 미션 소리 컴포넌트(QuitMissionSoundComponent)가 낸다. 미션 물건 위치에서 나는 3D 소리.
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

	/** 로비 채팅 한 줄을 로비 소식 칸에 붙인다. Sender = 보낸 사람. 이름 · 자리 색은 로비 카드와 같은 규칙
	 *  서버가 모두에게 돌려보낸 채팅을 채팅 컴포넌트(UQuitChatComponent)가 넘긴다. 로비가 떠 있을 때만 붙인다. */
	void AddLobbyChat(const APlayerState* Sender, const FString& Message);

	/** 배경음을 Seconds초 동안 Volume(0 ~ 1)으로 줄였다가 되돌린다. 곡은 멈추지 않는다.
	 *  (미션 소리 중 사내 방송 · 비상벨처럼 맵 전체에 나는 소리가 잘 들리게. 그 사이 또 불리면 마지막 소리 기준으로 되돌린다) */
	void DuckMusic(float Seconds, float Volume);

protected:
	virtual void BeginPlay() override;

	/** HUD가 없어질 때: 켜 둔 외곽선을 끄고, 외곽선용으로 만든 Post Process Volume을 지운다. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 게임이 시작되면 만들 HUD 위젯 클래스. BP_QuitHUD에서 WBP_HUD를 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI")
	TSubclassOf<UQuitHUDWidget> HUDWidgetClass;

	/** 이번 실행에서 첫 매치 진입 시 표시할 팝업. BP_QuitHUD에서 WBP_Tutorial을 지정한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Tutorial")
	TSubclassOf<UUserWidget> TutorialWidgetClass;

	/** 현재 로컬 화면에 떠 있는 튜토리얼 팝업. */
	UPROPERTY()
	TObjectPtr<UUserWidget> TutorialWidget;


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

	/** 미션 물건 위 화살표 위젯. BP_QuitHUD에서 WBP_HUD_MissionMarker를 넣는다. 비워 두면 화살표를 쓰지 않는다.
	 *  미션 액터마다 이 컴퓨터에서만 보이는 화살표 컴포넌트(QuitMissionMarkerComponent)를 붙인다. (명찰과 같은 방법. 미션 BP는 안 고침) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|MissionMarker")
	TSubclassOf<UQuitMissionMarkerWidget> MissionMarkerWidgetClass;

	/** 내 캐릭터가 이 거리(cm) 안이면 화살표가 진하게 보인다. (600 = 6m) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|MissionMarker", meta = (ClampMin = "0.0"))
	float MissionMarkerShowDistance = 600.f;

	/** 이 거리(cm)부터 화살표를 숨긴다. ShowDistance와 이 거리 사이에서는 점점 흐려진다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|MissionMarker", meta = (ClampMin = "0.0"))
	float MissionMarkerHideDistance = 900.f;

	/** 미션 물건 맨 위에서 화살표 끝까지 띄울 높이(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|MissionMarker")
	float MissionMarkerGap = 30.f;

	/** 미션 액터에 보이는 메시가 하나도 없을 때(범위만 있는 미션) 액터 위치에서 띄울 높이(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|MissionMarker")
	float MissionMarkerFallbackHeight = 120.f;

	/** 바닥 아이템 위 화살표 위젯. BP_QuitHUD에서 WBP_HUD_ItemMarker(미션 화살표 WBP를 복사해서 색만 바꾼 것)를 넣는다.
	 *  비워 두면 아이템 화살표는 안 띄운다. 미션 화살표와 같은 컴포넌트(QuitMissionMarkerComponent)를 쓴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|ItemMarker")
	TSubclassOf<UQuitMissionMarkerWidget> ItemMarkerWidgetClass;

	/** 내 캐릭터가 이 거리(cm) 안이면 아이템 화살표가 진하게 보인다. 아이템은 작고 많아서 미션보다 가까이서 뜬다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|ItemMarker", meta = (ClampMin = "0.0"))
	float ItemMarkerShowDistance = 450.f;

	/** 이 거리(cm)부터 아이템 화살표를 숨긴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|ItemMarker", meta = (ClampMin = "0.0"))
	float ItemMarkerHideDistance = 700.f;

	/** 아이템 맨 위에서 화살표 끝까지 띄울 높이(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|ItemMarker")
	float ItemMarkerGap = 20.f;

	/** 아이템 메시를 아직 불러오는 중일 때(메시가 안 보임) 액터 위치에서 띄울 높이(cm). 불러오면 메시 위로 옮겨 간다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|ItemMarker")
	float ItemMarkerFallbackHeight = 50.f;

	/** 아이템 DA의 Icon이 비어 있을 때 인벤토리 칸에 대신 보여 줄 그림. BP_QuitHUD에서 Icon_Unknown을 넣는다.
	 *  비워 두면 아이콘 없는 아이템을 주웠을 때 칸이 빈 것처럼 보인다. (들고 있는데 안 보이면 Q를 눌러야 하는지 모름) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Inventory")
	TObjectPtr<UTexture2D> MissingItemIcon;

	/** 결과 화면의 방 이름. {0} = 방장 닉네임 → "TIL장인의 방"
	 *  방장 = 맵을 연 사람 = 제일 먼저 들어온 사람(PlayerId가 제일 작은 사람) = 1번 자리라서, 따로 복제하지 않아도 모든 컴퓨터에서 같은 이름이 나온다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Result")
	FText RoomNameFormat = FText::FromString(TEXT("{0}의 방"));

	/** 결과 화면 아래 "N초 뒤 다 같이 로비로 돌아가요" 안내의 초. 0이면 안내를 숨긴다.
	 *  아직 결과 화면 뒤에 저절로 로비로 옮기는 기능이 없어서 0으로 둔다. 서버가 N초 뒤에 맵을 다시 열게 되면(성은님 파트) 그 N으로 맞춘다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Result", meta = (ClampMin = "0"))
	float ResultReturnSeconds = 0.f;

	/** 결과 화면 · 로비 · Esc 메뉴에서 나가기를 누르면 돌아갈 메인 메뉴 맵 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Result")
	TSoftObjectPtr<UWorld> MainMenuLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/LSH/UI/Menu/L_MainMenu.L_MainMenu")));

	/** 로비(경기 시작 전 대기 시간)에 반복해서 트는 배경음. 비우면 안 튼다.
	 *  반복은 소리 에셋의 Looping, 볼륨은 에셋의 Sound Class(SC_BGM = 설정 창 배경음 슬라이더)를 따른다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> LobbyMusic;

	/** 경기 중에 반복해서 트는 배경음. 비우면 안 튼다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> MatchMusic;

	/** 결과 화면이 뜰 때 한 번 트는 짧은 음악. 경기 배경음은 그때 줄어들며 꺼진다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> ResultMusic;

	/** 배경음이 바뀔 때 앞 곡이 줄어들고 새 곡이 커지는 시간(초). 0이면 바로 바뀐다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound", meta = (ClampMin = "0.0"))
	float MusicFadeSeconds = 1.5f;

	/** 내 인벤토리에 아이템이 들어왔을 때 (빈 칸이 채워지거나 다른 아이템으로 바뀜. 다 쓰거나 버려서 비면 안 남) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> ItemPickupSound;

	/** 내 분노 게이지가 올랐을 때. 게이지는 미션 보상으로만 올라서 = 미션 성공 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> AngerGainSound;

	/** 나한테 안 좋은 일이 생겼을 때: 스턴에 걸림(부장한테 잡힘 · 몸통 박치기에 맞음) · 들고 있던 사직서를 잃음 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> FailSound;

	/** 경기 중에 작게 깔아 두는 사무실 소음(앰비언스). 비우면 안 튼다.
	 *  배경음처럼 경기가 시작되면 커지며 시작하고 끝나면 줄어들며 꺼진다. 반복은 에셋의 Looping, 볼륨은 효과음 슬라이더를 따른다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> MatchAmbience;

	/** 미션 소리. BP_QuitHUD의 컴포넌트 목록에서 MissionSound를 골라 미션별(M001 ~ M023) 소리를 넣는다.
	 *  HUD가 너무 커져서 미션 소리는 따로 뺐다. (미션 값을 보고 미션 물건 위치에서 소리를 내는 일만 함) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quit|UI|Sound")
	TObjectPtr<UQuitMissionSoundComponent> MissionSound;

	/** 포스트잇 "오늘의 할 일"에 넣지 않을 미션 번호. 기본은 비어 있다.
	 *  (엘리베이터 · 곳곳 미션도 그 미션이 놓인 층 포스트잇에 나온다. 한 층에 같은 번호가 여러 개면 한 줄로 합친다) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Todo")
	TArray<int32> TodoHiddenMissionNumbers;

	/** 분노 게이지 순위 칸을 켜고 끄는 키 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Input")
	FKey RankingKey = EKeys::Tab;

	/** 끄면(기본) 누를 때마다 켜짐 ↔ 꺼짐. 켜면 누르고 있는 동안만 보인다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Input")
	bool bRankingHoldToShow = false;

	/** Esc 메뉴를 여는 키 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Input")
	FKey MenuKey = EKeys::Escape;

	/** Esc 메뉴를 여는 두 번째 키. PIE에서는 Esc가 플레이를 멈춰서(에디터 단축키) 테스트할 때 이 키로 연다. None이면 안 쓴다.
	 *  메뉴가 뜬 뒤에는 Esc를 메뉴가 받아서 PIE가 멈추지 않는다. 이 키로도 닫힌다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Input")
	FKey MenuAltKey = EKeys::End;

	/** 상호작용 대상 외곽선 효과(포스트 프로세스 머티리얼). BP_QuitHUD에서 M_PP_InteractOutline을 넣는다. 비워 두면 외곽선을 쓰지 않는다.
	 *  HUD가 이 컴퓨터에만 있는 Post Process Volume(범위 무제한)을 하나 만들어서 붙인다.
	 *  → 맵의 Post Process Volume이나 캐릭터 BP를 고치지 않아도 되고, 다른 사람 화면에는 안 보인다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Outline")
	TObjectPtr<UMaterialInterface> InteractOutlineMaterial;

	/** 외곽선 대상을 몇 초마다 다시 찾을지. 에임을 따라가야 해서 게임 값 읽기(0.1초)보다 짧게 둔다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Outline", meta = (ClampMin = "0.01"))
	float OutlineRefreshInterval = 0.05f;

	/** 아이템 · 사직서 외곽선 거리(cm). 캐릭터의 E 줍기 거리(BP_QUITCharacter의 Pickup Range, 기본 200)와 같게 맞춘다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Outline", meta = (ClampMin = "0"))
	float OutlinePickupRange = 200.f;

	/** 미션 외곽선: 바라보는 방향과 미션 방향이 이만큼 맞아야 켜진다. (내적. 0.9 = 약 26도 안)
	 *  미션 쪽 E 판정(AMissionActor::onInteractPressed의 minLookDot)과 같은 값이어야 외곽선이 켜진 미션이 실제로 실행된다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Outline", meta = (ClampMin = "0", ClampMax = "1"))
	float OutlineMissionLookDot = 0.9f;

	/** 로비 최대 인원(카드 수). 인원 "3 / 4"의 4 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby", meta = (ClampMin = "1"))
	int32 LobbyMaxPlayers = 4;

	/** 누가 들어왔을 때 "들어왔어요" 소식을 띄우기까지 기다리는 시간(초).
	 *  들어온 직후에는 이름이 온라인 서브시스템 이름("PC-…")이었다가 닉네임으로 바뀌어서, 바뀐 뒤의 이름으로 띄우려고 기다린다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby", meta = (ClampMin = "0"))
	float LobbyJoinNoticeDelay = 1.f;

	/** 로비를 처음 열 때 소식. {0} = 방 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby")
	FText LobbyWelcomeFormat = FText::FromString(TEXT("{0}에 들어왔어요 · 모두 준비하면 바로 시작해요"));

	/** 누가 들어왔을 때 소식. {0} = 이름, {1} = 지금 인원, {2} = 최대 인원 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby")
	FText LobbyJoinedFormat = FText::FromString(TEXT("{0} 님이 들어왔어요 · {1} / {2}"));

	/** 누가 나갔을 때 소식. {0} = 이름, {1} = 지금 인원, {2} = 최대 인원 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby")
	FText LobbyLeftFormat = FText::FromString(TEXT("{0} 님이 나갔어요 · {1} / {2}"));

	/** 누가 준비했을 때 소식. {0} = 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby")
	FText LobbyReadyFormat = FText::FromString(TEXT("{0} 님이 준비했어요"));

	/** 누가 준비를 취소했을 때 소식. {0} = 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby")
	FText LobbyUnreadyFormat = FText::FromString(TEXT("{0} 님이 준비를 취소했어요"));

	/** 로비 채팅을 쓸지. 끄면 채팅 컴포넌트를 붙이지 않고, 로비의 채팅 칸(ChatInput)도 숨긴다.
	 *  기본은 꺼 둠: 여러 명 테스트(PIE · 패키징)를 마치면 BP_QuitHUD에서 켠다. 켜고 끄는 건 이 칸 하나면 된다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby")
	bool bEnableLobbyChat = false;

	/** 로비 채팅 글자 수 제한. 더 긴 글은 서버가 자른다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby", meta = (ClampMin = "1"))
	int32 ChatMaxLength = 50;

	/** 한 사람이 채팅을 다시 보낼 수 있을 때까지(초). 이보다 빨리 보낸 글은 서버가 버린다. (도배 막기) */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI|Lobby", meta = (ClampMin = "0"))
	float ChatMinInterval = 0.3f;

private:
	/** 게임 값을 읽어서 바뀐 것만 HUD에 넣는다. RefreshInterval마다 불린다. */
	void RefreshFromGame();

	/** 남은 시간 · 근무 시작 / 끝 로그 · 끝나면 결과 화면 */
	void RefreshMatch(const AQTGameState* GameState);

	/** 매치 진행 중 처음 한 번만 로컬 튜토리얼 팝업을 띄운다. */
	void TryShowTutorial(const AQTGameState* GameState);

	/** 결과 화면을 채워서 띄운다. 경기가 끝나고 끝난 이유(시간 종료 · 퇴사)가 왔을 때 한 번 불린다. */
	void ShowMatchResult(const AQTGameState* GameState, const FQTMatchResult& Result);

	/** 결과 화면의 방 이름 "TIL장인의 방". 방장을 못 찾으면 빈 글자 (→ 결과 화면은 WBP에 적어 둔 방 이름을 쓴다) */
	FText MakeRoomName(const AQTGameState* GameState) const;

	/** 결과 화면에서 "나가기"를 눌렀을 때: 경기가 진짜 끝났으면 메인 메뉴 맵으로 간다. */
	UFUNCTION()
	void HandleResultLeaveClicked();

	/** 경기 시작 전(대기 시간): 로비 화면을 띄우고 참가자 · 준비 상태를 넣는다. 바뀌었을 때만 다시 그린다.
	 *  지난번과 비교해서 들어옴 · 나감 · 준비 소식도 여기서 남긴다. */
	void RefreshLobby(const AQTGameState* GameState);

	/** 로비를 닫을 때(경기 시작) 기억해 둔 로비 값 · 소식을 비운다. */
	void ResetLobby();

	/** 이 플레이어가 준비했는지. 서버가 바꿔서 모두에게 복제하는 준비 값(AQTPlayerState::is_ready, 성은님 파트)을 읽는다. */
	bool IsPlayerReady(const APlayerState* PlayerState) const;

	/** 로비 값 두 개가 같은지. 같으면 다시 그리지 않는다. */
	static bool IsSameLobby(const FQuitLobbyInfo& A, const FQuitLobbyInfo& B);

	/** 로비에서 "준비" / "준비 취소"를 눌렀을 때. 서버에 준비 값을 바꿔 달라고 보낸다. (server_set_ready)
	 *  화면은 여기서 바꾸지 않는다. 바뀐 값이 복제되면 RefreshLobby가 모두의 화면에 반영한다. */
	UFUNCTION()
	void HandleLobbyReadyClicked();

	/** 로비에서 "나가기"를 눌렀을 때: 진짜 로비(경기 시작 전)면 메인 메뉴 맵으로 간다. */
	UFUNCTION()
	void HandleLobbyLeaveClicked();

	/** 로비 채팅 칸에서 Enter: 내 채팅 컴포넌트로 서버에 보낸다. 화면에는 서버가 모두에게 돌려보낼 때 붙는다. (AddLobbyChat) */
	UFUNCTION()
	void HandleLobbyChatSubmitted(const FString& Message);

	/** 순위 칸 키(Tab)를 눌렀을 때: 순위 칸을 켜고 끈다. (bRankingHoldToShow면 보이기만) */
	void HandleRankingPressed();

	/** 순위 칸 키(Tab)를 뗐을 때: bRankingHoldToShow면 숨긴다. */
	void HandleRankingReleased();

	/** 메뉴 키(Esc · End)를 눌렀을 때: 방 정보를 넣고 Esc 메뉴를 연다. */
	void HandleMenuPressed();

	/** Esc 메뉴에서 방 나가기를 확인했을 때: 메인 메뉴 맵으로 간다. */
	UFUNCTION()
	void HandleMenuLeaveClicked();

	/** Esc 메뉴의 "지금 방" 칸 (방 이름 · 지금 인원 / 최대 인원). QT 게임 모드가 아닌 맵이면 칸을 숨긴다. */
	void RefreshMenuRoom(const AQTGameState* GameState);

	/** 내 캐릭터가 있는 층 */
	void RefreshMyFloor();

	/** 분노 게이지 · 순위 · 사원증 · 게이지 로그 */
	void RefreshPlayers(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState);

	/** 사직서 알림 · 사직서 든 화면 · 사직서 로그 · 스킬 칸 잠김(사직서가 나오기 전) */
	void RefreshLetter(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState);

	/** 메신저 창이 열려 있으면 부장과의 거리를 보고 경고 띠를 켜고 끈다. GameState가 없어도 돈다. */
	void RefreshBossWarning();

	/** 지금 E를 누르면 반응할 물건에 외곽선을 켜고, 아니게 된 물건은 끈다. (미션 하나 + 화면 가운데 아이템 · 사직서 하나)
	 *  OutlineRefreshInterval마다 불린다. GameState가 없어도 돈다. (테스트 맵에서도 확인할 수 있게) */
	void RefreshInteractOutline();

	/** E를 누르면 실행될 미션. 미션 쪽 판정과 같은 규칙: 범위(구) 안 + 바라보는 방향(수평)에 가장 가까운 것. 없으면 nullptr */
	AMissionActor* FindAimedMission(const APawn* MyPawn, const FRotator& ControlRotation) const;

	/** 화면 가운데에서 E로 주울 아이템 · 사직서. 캐릭터 줍기 판정과 같은 규칙. 없으면 nullptr */
	AActor* FindAimedPickup(const APawn* MyPawn, const FVector& ViewLocation, const FRotator& ControlRotation) const;

	/** 액터(와 거기에 붙어 있는 액터)의 메시에 외곽선을 켜고 끈다. Custom Depth에 그리게 하면 외곽선 머티리얼이 그 둘레에 선을 그린다. */
	static void SetOutline(AActor* Actor, bool bOn);

	/** 모든 회사원 명찰에 이름 · 자리 색 · 사직서 · 스턴을 넣는다. 명찰이 없는 캐릭터에는 붙인다. */
	void RefreshNameplates(const AQTGameState* GameState);

	/** 캐릭터의 명찰 컴포넌트. 없으면 이 컴퓨터에서만 보이는 명찰을 붙여서 돌려준다. (NameplateWidgetClass가 비어 있으면 붙이지 않음) */
	UQuitNameplateComponent* FindOrAddNameplate(APawn* Pawn) const;

	/** 미션 물건 위 화살표: 미션마다 화살표를 붙이고, 지금 띄울지 알려 준다. (포스트잇 목록과 같은 규칙. 얼마나 진하게는 컴포넌트가 거리로 정함) */
	void RefreshMissionMarkers();

	/** 바닥 아이템 위 화살표: 맵에 놓인 아이템마다 화살표를 붙이고, 지금 띄울지 알려 준다. (사직서는 뺌. 내 층 것만) */
	void RefreshItemMarkers();

	/** Target 액터의 화살표 컴포넌트. 없으면 이 컴퓨터에서만 보이는 화살표를 붙여서 돌려준다. (WidgetClass가 비어 있으면 안 붙임)
	 *  미션 · 아이템이 같이 쓴다. 다른 건 위젯(색)과 보이는 거리뿐이다. */
	UQuitMissionMarkerComponent* FindOrAddMarker(AActor* Target, TSubclassOf<UQuitMissionMarkerWidget> WidgetClass, float ShowDistance, float HideDistance) const;

	/** 화살표 끝이 올 자리: Target과 거기 붙은 액터(소품)의 보이는 메시를 다 감싸는 상자의 위쪽 가운데 + Gap.
	 *  보이는 메시가 없으면(범위만 있는 미션, 메시를 아직 불러오는 아이템) 액터 위치에서 FallbackHeight만큼 위 */
	FVector GetMarkerLocation(AActor* Target, float Gap, float FallbackHeight) const;

	/** 경기 단계에 맞는 배경음을 고른다. 로비 = LobbyMusic, 경기 중 = MatchMusic, 끝남 = 끔 (결과 음악은 결과 화면이 뜰 때 따로) */
	void RefreshMusic(EQTMatchPhase Phase);

	/** 배경음을 Music으로 바꾼다. 앞 곡은 줄어들며 멈추고 새 곡은 커지며 시작한다. 같은 곡이면 그대로 두고, nullptr이면 끄기만 한다. */
	void PlayMusic(USoundBase* Music);

	/** 사무실 소음을 켜고 끈다. bWant면 없을 때만 커지며 시작, 아니면 줄어들며 끈다. (0.1초마다 불려도 같은 상태면 아무것도 안 함) */
	void RefreshAmbience(bool bWant);

	/** DuckMusic으로 줄인 배경음을 원래 크기로 되돌린다. 그 사이 곡이 바뀌었으면(새 곡은 원래 크기) 그대로 둔다. */
	void RestoreMusicVolume();

	/** 효과음을 내 화면에서 한 번 낸다. 처음 한 번 다 읽기 전(bSnapshotReady 전)에는 안 낸다. (들어오자마자 소리가 나지 않게) */
	void PlayFeedbackSound(USoundBase* Sound);

	/** 실패 소리. 스턴과 사직서 잃음은 같은 순간에 같이 생기기 쉬워서, 한 번 낸 뒤 FailSoundGap초 안에는 다시 안 낸다. */
	void PlayFailSound();

	/** 내 인벤토리 두 칸. 들고 있는 아이템이 바뀐 칸만 다시 채운다. (줍기 · Q 사용 · G 버리기) */
	void RefreshInventory(const AQTPlayerState* MyPlayerState);

	/** 포스트잇 "오늘의 할 일": 내가 있는 층의 미션을 번호 순으로 넣는다. 목록이 바뀌었을 때만 다시 그린다. */
	void RefreshTodoList(const AQTPlayerState* MyPlayerState);

	/** 미션 번호. 미션 데이터 행 이름 "M007" → 7. 숫자가 없으면 0 */
	static int32 GetMissionNumber(const AMissionActor* Mission);

	/** 포스트잇 목록 두 개가 같은지. (다시 열림 남은 초는 줄이 스스로 세니까 비교에서 뺀다) */
	static bool IsSameTodoList(const TArray<FQuitTodoEntry>& A, const TArray<FQuitTodoEntry>& B);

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

	/** PlayerId로 PlayerState를 찾는다. 이미 나간 사람이면 nullptr */
	static const APlayerState* FindPlayerStateById(const AQTGameState* GameState, int32 PlayerId);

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

	/** 끝 로그를 이미 남겼는지 (결과 화면도 이게 true가 되는 순간 한 번 띄운다) */
	bool bEndLogged = false;

	/** 경기 전체 시간(초). 경기 중에 남은 시간 · 지난 비율로 계산해 둔다. 결과 화면 "/ 12:00"에 쓴다. (0 = 아직 모름) */
	double MatchTotalSeconds = 0.0;

	/** 경기 중에 마지막으로 읽은 남은 시간(초). 끝나면 남은 시간이 0으로 바뀌어서, 퇴사로 끝난 경기 시간은 이걸로 계산한다. */
	double LastPlayingRemaining = 0.0;

	/** 지난번 내 층 (-1 = 아직 안 넣음) */
	int32 LastMyFloor = INDEX_NONE;

	/** 지난번 내 분노 게이지 (-1 = 아직 안 넣음) */
	int32 LastMyAnger = INDEX_NONE;

	/** 지난번에 내가 스턴 상태였는지 (막 걸린 순간에만 실패 소리를 내려고) */
	bool bLastMyStunned = false;

	/** 마지막으로 실패 소리를 낸 시각(게임 시간, 초) */
	double LastFailSoundTime = -100.0;

	/** 지금 틀고 있는 배경음 (2D 소리 컴포넌트). 곡이 바뀌면 줄어들며 멈춘 뒤 저절로 지워진다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComponent;

	/** 지금 틀고 있는 배경음 에셋. 0.1초마다 같은 곡을 다시 틀지 않으려고 기억해 둔다. */
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> CurrentMusic;

	/** 지금 틀고 있는 사무실 소음 (2D 소리 컴포넌트). 끌 때 줄어들며 멈춘 뒤 저절로 지워진다. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbienceComponent;

	/** 줄인 배경음을 되돌리는 타이머 */
	FTimerHandle MusicDuckTimer;

	/** DuckMusic으로 줄인 배경음 컴포넌트. 되돌릴 때 같은 곡인지 확인하려고 기억한다. */
	TWeakObjectPtr<UAudioComponent> DuckedMusicComponent;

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

	/** 지난번 포스트잇에 넣은 층 · 목록 */
	int32 LastTodoFloor = INDEX_NONE;
	TArray<FQuitTodoEntry> LastTodoEntries;

	/** 지난번에 쿨타임이던 미션. 쿨타임이 막 켜진 순간을 알려고 기억한다. */
	TSet<TWeakObjectPtr<AMissionActor>> MissionsOnCooldown;

	/** 미션별로 다시 열리는 시각(이 컴퓨터 시계 기준). 쿨타임이 켜지는 걸 본 순간 "지금 + 쿨타임 시간"으로 적는다.
	 *  서버가 끝나는 시각을 보내 주지 않아서 켜지는 순간을 보고 계산한다. (접속했을 때 이미 쿨타임이면 몰라서 카운트다운 없이 "완료"만) */
	TMap<TWeakObjectPtr<AMissionActor>, double> MissionReopenAt;

	/** 외곽선 대상 찾기 타이머 */
	FTimerHandle OutlineTimer;

	/** 외곽선 효과를 넣어 둔 Post Process Volume. HUD가 BeginPlay에서 이 컴퓨터에만 만든다. (복제 안 됨) */
	UPROPERTY()
	TObjectPtr<APostProcessVolume> OutlineVolume;

	/** 지금 외곽선을 켜 둔 미션 · 아이템(사직서). 대상이 바뀌면 이전 것을 끈다. */
	TWeakObjectPtr<AActor> OutlinedMission;
	TWeakObjectPtr<AActor> OutlinedPickup;

	/** 지난번 로비 값. 바뀌었을 때만 다시 그린다. */
	FQuitLobbyInfo LastLobbyInfo;

	/** 로비 소식용: 플레이어(PlayerId)별로 지난번에 본 이름 · 준비 상태 · 들어온 시각 */
	TMap<int32, FQuitLobbyMember> LobbyMembers;

	/** 로비를 한 번이라도 열었는지. 열 때 이미 방에 있던 사람(나 포함)은 "들어왔어요"를 띄우지 않는다. */
	bool bLobbyOpened = false;

	/** 로비 채팅 칸을 켜 두었는지 (= 내 채팅 컴포넌트가 와 있는지). 바뀔 때만 위젯에 알린다. */
	bool bLobbyChatReady = false;
};
