#include "UI/QuitHUD.h"
#include "UI/QuitHUDWidget.h"

#include "FrameWork/QTGameInstance.h"
#include "Blueprint/UserWidget.h"

#include "UI/QuitResultWidget.h"          // 결과 화면에 넘길 FQuitResultInfo · FQuitResultEntry를 쓰려고
#include "UI/QuitNicknameSubsystem.h"      // 메인 메뉴에서 정한 닉네임을 꺼내려고
#include "Engine/GameInstance.h"
#include "UI/QuitNameplateComponent.h"
#include "UI/QuitNameplateWidget.h"
#include "UI/QuitMissionMarkerComponent.h"
#include "UI/QuitMissionMarkerWidget.h"
#include "FrameWork/QTGameState.h"
#include "FrameWork/QTPlayerState.h"
#include "Character/QUITCharacter.h"          // 명찰 스턴 표시에 IsStunned를 쓰려고 (캐릭터 파트)
#include "Item/ItemDefinition.h"              // 인벤토리 칸에 아이템 아이콘 · 이름을 넣으려고 (아이템 파트)
#include "Item/ItemPickup.h"                  // 외곽선: 바닥의 아이템인지 알려고 (아이템 파트)
#include "Mission/MissionActor.h"             // 외곽선: 미션 범위 · 쿨타임 · 진행 중인지 보려고 (미션 파트)
#include "Engine/PostProcessVolume.h"         // 외곽선 효과를 넣을 Post Process Volume을 만들려고
#include "Components/MeshComponent.h"
#include "Components/SphereComponent.h"
#include "EngineUtils.h"                      // TActorIterator (맵의 미션 액터를 다 돌려고)
#include "Materials/MaterialInterface.h"
#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"        // 배경음을 줄이고 키우려고 (FadeIn · FadeOut)
#include "UI/QuitMissionSoundComponent.h"     // 미션 소리 컴포넌트를 HUD에 붙이려고
#include "UI/QuitChatComponent.h"             // 로비 채팅: PlayerState마다 채팅 컴포넌트를 붙이고, 내 것으로 보내려고
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Components/InputComponent.h"        // 순위 칸 키(Tab)를 HUD가 직접 받으려고

// 이 파일 안에서만 쓰는 도우미
namespace
{
	// 실패 소리를 한 번 낸 뒤 다시 낼 수 있을 때까지의 시간(초). 스턴과 사직서 잃음이 같이 생겨도 한 번만 나게
	constexpr double FailSoundGap = 1.0;

	// 층 번호를 글자로 바꾼다. (0 → "지하 1층", 2 → "2층")
	FString FloorText(int32 FloorIndex)
	{
		return FloorIndex == 0 ? FString(TEXT("지하 1층")) : FString::Printf(TEXT("%d층"), FloorIndex);
	}

	// 같은 번호 미션이 한 층에 여러 개일 때(업무전화 · 엘리베이터 미션) 포스트잇에 남길 줄의 순서.
	// 지금 할 수 있는 것을 먼저: 지금 가능 > 열림(작은 글씨 없음) > 열림(누가 하는 중 · 아이템 필요) > 완료
	int32 TodoEntryRank(const FQuitTodoEntry& Entry)
	{
		switch (Entry.State)
		{
		case EQuitTodoState::Ready:
			return 0;
		case EQuitTodoState::Open:
			return Entry.SubText.IsEmpty() ? 1 : 2;
		default:
			return 3;
		}
	}

	// A가 B보다 포스트잇에 남길 만한 줄인지
	bool IsBetterTodoEntry(const FQuitTodoEntry& A, const FQuitTodoEntry& B)
	{
		const int32 RankA = TodoEntryRank(A);
		const int32 RankB = TodoEntryRank(B);
		if (RankA != RankB)
		{
			return RankA < RankB;
		}

		// 둘 다 완료면 더 빨리 다시 열리는 쪽. 남은 시간을 모르면(0) 뒤로 보낸다.
		if (A.State == EQuitTodoState::Done && B.State == EQuitTodoState::Done)
		{
			const float SecondsA = A.ReopenSeconds > 0.f ? A.ReopenSeconds : TNumericLimits<float>::Max();
			const float SecondsB = B.ReopenSeconds > 0.f ? B.ReopenSeconds : TNumericLimits<float>::Max();
			return SecondsA < SecondsB;
		}
		return false;
	}
}

AQuitHUD::AQuitHUD()
{
	// MainMap 층별 바닥 가운데 (층 루트 위치 + 바닥 메시 가운데, 배열 0번 = B1 ~ 3번 = 3층)
	// 층이 Y축으로 나란히 놓여 있어서 Y만 다르다. 맵에서 층을 옮기면 BP_QuitHUD에서 고친다.
	FloorCenters = {
		FVector(-8.0, -9078.0, 0.0),
		FVector(-8.0, -2888.0, 0.0),
		FVector(-8.0, 3164.0, 0.0),
		FVector(-8.0, 9504.0, 0.0)
	};

	// 1 ~ 4번 자리 색 (시안 로비 사원증)
	SeatColors = {
		FLinearColor(FColor(61, 123, 240)),     // 1번 파랑 #3D7BF0
		FLinearColor(FColor(232, 116, 42)),     // 2번 주황 #E8742A
		FLinearColor(FColor(154, 99, 240)),     // 3번 보라 #9A63F0
		FLinearColor(FColor(31, 168, 152))      // 4번 청록 #1FA898
	};

	// 포스트잇에 안 넣는 미션 번호(TodoHiddenMissionNumbers)는 기본으로 없다.
	// 엘리베이터 · 곳곳 미션도 그 미션이 놓인 층 포스트잇에 나온다. (한 층에 같은 번호가 여러 개면 한 줄로 합침)

	// 미션 소리 컴포넌트. 여기서 만들어 두면 BP_QuitHUD 컴포넌트 목록에 저절로 나온다. (미션별 소리는 BP에서 넣음)
	MissionSound = CreateDefaultSubobject<UQuitMissionSoundComponent>(TEXT("MissionSound"));
}

void AQuitHUD::BeginPlay()
{
	Super::BeginPlay();

	// 이 HUD를 가진 플레이어 컨트롤러
	APlayerController* PC = GetOwningPlayerController();

	// HUD는 원래 로컬 플레이어에게만 생기지만,
	// 리슨 서버에서 다른 플레이어 몫의 위젯이 생기지 않도록 한 번 더 막는다.
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	// BP_QuitHUD에 WBP_HUD를 안 넣었으면 로그로 알리고 끝낸다.
	if (!HUDWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: HUDWidgetClass is empty. Set it in BP_QuitHUD."));
		return;
	}

	// 위젯을 만들어 화면에 붙인다. 위젯의 주인은 내 플레이어 컨트롤러.
	HUDWidget = CreateWidget<UQuitHUDWidget>(PC, HUDWidgetClass);
	if (!HUDWidget)
	{
		return;
	}
	HUDWidget->AddToViewport();

	// 결과 화면의 "나가기"를 누르면 메인 메뉴로 돌아가게 연결한다.
	HUDWidget->OnResultLeaveClicked.AddDynamic(this, &AQuitHUD::HandleResultLeaveClicked);

	// 로비의 준비 · 나가기 버튼, 채팅 칸(Enter)을 연결한다.
	HUDWidget->OnLobbyReadyClicked.AddDynamic(this, &AQuitHUD::HandleLobbyReadyClicked);
	HUDWidget->OnLobbyLeaveClicked.AddDynamic(this, &AQuitHUD::HandleLobbyLeaveClicked);
	HUDWidget->OnLobbyChatSubmitted.AddDynamic(this, &AQuitHUD::HandleLobbyChatSubmitted);

	// 로비 채팅을 끈 동안(bEnableLobbyChat)은 채팅 칸을 숨긴다. 모든 컴퓨터가 같은 BP_QuitHUD 값을 읽어서 모두 같게 숨는다.
	HUDWidget->SetLobbyChatShown(bEnableLobbyChat);

	// Esc 메뉴의 방 나가기를 연결한다. 메뉴가 떠 있을 때 두 번째 키(End)로도 닫히게 키를 알려 준다.
	HUDWidget->OnMenuLeaveClicked.AddDynamic(this, &AQuitHUD::HandleMenuLeaveClicked);
	HUDWidget->SetMenuAltKey(MenuAltKey);

	// Tab(RankingKey)으로 분노 게이지 순위 칸을 켜고 끈다. 키는 HUD가 직접 받는다. → 캐릭터 BP나 입력 에셋을 고치지 않아도 된다.
	// EnableInput = 이 HUD도 내 플레이어 컨트롤러의 입력을 받게 한다. (HUD는 액터라서 입력 컴포넌트를 붙일 수 있음)
	// bConsumeInput = false: 다른 곳(캐릭터 등)에서 같은 키를 써도 막지 않는다.
	// 결과 화면 · 로비 · 메신저처럼 UI Only 창이 떠 있을 때는 키가 그 창으로 가서 여기까지 안 온다.
	EnableInput(PC);
	if (InputComponent)
	{
		InputComponent->BindKey(RankingKey, IE_Pressed, this, &AQuitHUD::HandleRankingPressed).bConsumeInput = false;
		InputComponent->BindKey(RankingKey, IE_Released, this, &AQuitHUD::HandleRankingReleased).bConsumeInput = false;

		// Esc(MenuKey)로 Esc 메뉴를 연다. 순위 칸과 같은 방법. (캐릭터의 IA_Menu도 Esc지만 그 알림은 아무도 안 받아서 겹치지 않는다)
		// PIE에서는 Esc가 에디터의 플레이 중지 단축키라 게임까지 안 온다. → 두 번째 키(End)로 연다.
		// 메뉴가 뜬 뒤에는 키보드가 메뉴로 가서(UI 전용 모드) 여기까지 안 온다. 닫는 Esc는 메뉴가 받는다.
		InputComponent->BindKey(MenuKey, IE_Pressed, this, &AQuitHUD::HandleMenuPressed).bConsumeInput = false;
		if (MenuAltKey.IsValid() && MenuAltKey != MenuKey)
		{
			InputComponent->BindKey(MenuAltKey, IE_Pressed, this, &AQuitHUD::HandleMenuPressed).bConsumeInput = false;
		}
	}

	// 게임은 게임 조작 모드로 시작한다.
	SetGameInputMode();

	// 메인 메뉴에서 정한 닉네임으로 내 이름을 바꿔 달라고 서버에 요청한다. (사원증 · 순위 · 명찰 · 결과 화면에 쓰임)
	// 접속 주소 뒤 ?Name=으로도 보내지만, 엔진이 온라인 서브시스템 이름("PC-…")으로 덮어써서 접속한 뒤에 한 번 더 바꾼다.
	// SetName은 엔진 기본 기능(ServerChangeName)이라 서버의 게임 모드가 이름을 바꾸고, 모두에게 복제된다.
	// 메뉴를 거치지 않고 맵을 바로 열면(PIE 테스트) 비어 있어서 그대로 둔다.
	// 메인 메뉴가 성은님 GameInstance 닉네임(set_nickname)도 같은 값으로 맞춰 두어서, 성은님 쪽 닉네임 전송과 겹쳐도 같은 이름이 들어간다.
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (const UQuitNicknameSubsystem* NicknameSubsystem = GameInstance->GetSubsystem<UQuitNicknameSubsystem>())
		{
			const FString Nickname = NicknameSubsystem->GetNickname();
			if (!Nickname.IsEmpty())
			{
				PC->SetName(Nickname);
			}
		}
	}

	// 게임 값을 RefreshInterval마다 읽어서 HUD에 넣는다. 처음 한 번은 바로 읽는다.
	GetWorldTimerManager().SetTimer(RefreshTimer, this, &AQuitHUD::RefreshFromGame, RefreshInterval, true);
	RefreshFromGame();

	// 상호작용 외곽선: 머티리얼을 넣었을 때만.
	if (InteractOutlineMaterial)
	{
		// 외곽선 효과를 넣을 Post Process Volume을 이 컴퓨터에만 하나 만든다.
		// 범위 무제한(Unbound)이라 어디에 있든 내 화면 전체에 적용된다. 다른 설정은 안 건드리고 외곽선 머티리얼만 넣어서, 맵의 원래 화면 설정과 섞이지 않는다.
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.ObjectFlags |= RF_Transient;   // 에디터에서 맵을 저장해도 같이 저장되지 않게
		OutlineVolume = GetWorld()->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FTransform::Identity, SpawnParams);
		if (OutlineVolume)
		{
			OutlineVolume->SetReplicates(false);   // 내 화면 전용. 리슨 서버(방장)에서 만들어도 다른 사람에게 복제되지 않게
			OutlineVolume->bUnbound = true;
			OutlineVolume->BlendWeight = 1.f;
			OutlineVolume->Settings.AddBlendable(InteractOutlineMaterial.Get(), 1.f);
		}

		// 에임을 따라가야 해서 게임 값 읽기보다 짧은 간격으로 대상을 다시 찾는다.
		GetWorldTimerManager().SetTimer(OutlineTimer, this, &AQuitHUD::RefreshInteractOutline, OutlineRefreshInterval, true);
	}
}

void AQuitHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 외곽선을 켜 둔 채로 HUD만 없어지면 물건에 Custom Depth가 켜진 채로 남아서 끈다.
	SetOutline(OutlinedMission.Get(), false);
	SetOutline(OutlinedPickup.Get(), false);
	OutlinedMission.Reset();
	OutlinedPickup.Reset();

	if (OutlineVolume)
	{
		OutlineVolume->Destroy();
		OutlineVolume = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AQuitHUD::SetGameInputMode()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 게임에만 보내고, 커서는 숨긴다.
	PC->SetInputMode(FInputModeGameOnly());
	PC->SetShowMouseCursor(false);
}

void AQuitHUD::SetUIInputMode()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 게임과 UI 둘 다 받고, 커서는 보인다.
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 마우스를 게임 창 안에 가두지 않음
	InputMode.SetHideCursorDuringCapture(false);                        // 클릭하는 동안에도 커서를 숨기지 않음
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
}

void AQuitHUD::SetUIOnlyInputMode(UWidget* FocusWidget)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 UI에만 보낸다. 게임은 키보드 · 마우스를 못 받아서 캐릭터 이동 · 시점이 멈춘다. 커서는 보인다.
	// 키보드는 FocusWidget이 받는다. (메신저 창의 Esc · 1 · 2 · 3)
	FInputModeUIOnly InputMode;
	if (FocusWidget)
	{
		InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 마우스를 게임 창 안에 가두지 않음
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
}

void AQuitHUD::RefreshFromGame()
{
	if (!HUDWidget)
	{
		return;
	}

	// 부장 경고는 GameState가 없어도 본다. (QT 게임 모드가 아닌 테스트 맵에서도 QuitBoss 태그 액터로 확인할 수 있게)
	RefreshBossWarning();

	UWorld* World = GetWorld();
	const AQTGameState* GameState = World ? World->GetGameState<AQTGameState>() : nullptr;

	// GameState가 아직 복제되지 않았거나(클라이언트 접속 직후), QT 게임 모드가 아닌 맵(테스트 키 맵)이면 넘어간다.
	if (!GameState)
	{
		return;
	}

	// 로비 채팅: 서버(방장 · 혼자 테스트)에서 모든 PlayerState에 채팅 컴포넌트를 붙인다. 붙이면 손님 컴퓨터에도 복제된다.
	// PlayerState 코드(성은님 파트)를 안 고치려고 HUD가 붙인다. 이미 붙은 사람은 건너뛴다.
	// 로비(RefreshMatch → RefreshLobby)보다 먼저 해서, 방장은 로비가 뜨자마자 채팅 칸이 켜진다.
	// 채팅을 끈 동안(bEnableLobbyChat)은 붙이지 않는다. → 채팅 쪽 네트워크는 아예 안 돈다.
	if (bEnableLobbyChat && GetNetMode() != NM_Client)
	{
		UQuitChatComponent::EnsureForPlayers(GameState, ChatMaxLength, ChatMinInterval);
	}

	// 순서가 중요하다.
	// 1. 시간 먼저: 게임 로그 시각이 마지막으로 넣은 시간으로 찍힌다.
	// 2. 분노 게이지를 사직서보다 먼저: 둘이 같은 순간에 바뀌어도 배너가 맞는 문장으로 뜬다.
	RefreshMatch(GameState);
	RefreshMyFloor();

	// Esc 메뉴가 떠 있으면 "지금 방" 인원을 다시 넣는다. (보는 중에 누가 나갈 수 있어서. 남은 시간은 RefreshMatch가 넣었다)
	if (HUDWidget->IsMenuOpen())
	{
		RefreshMenuRoom(GameState);
	}

	// 머리 위 명찰은 "나"가 누군지 몰라도 된다. (내 명찰은 명찰 컴포넌트가 알아서 숨김) 그래서 내 PlayerState를 기다리기 전에 한다.
	RefreshNameplates(GameState);

	// 미션 물건 위 화살표도 "나"의 PlayerState 없이 된다. (내 층 · 내 캐릭터 위치만 본다) 바닥 아이템 화살표도 같다.
	RefreshMissionMarkers();
	RefreshItemMarkers();

	// 내 PlayerState는 클라이언트에서 조금 늦게 올 수 있다. 와야 "나"인지 알 수 있어서 그때까지 기다린다.
	const APlayerController* PC = GetOwningPlayerController();
	const AQTPlayerState* MyPlayerState = PC ? PC->GetPlayerState<AQTPlayerState>() : nullptr;
	if (!MyPlayerState)
	{
		return;
	}

	RefreshPlayers(GameState, MyPlayerState);
	RefreshLetter(GameState, MyPlayerState);
	RefreshInventory(MyPlayerState);
	RefreshTodoList(MyPlayerState);

	// 처음 한 번 다 읽은 뒤부터 로그를 남긴다.
	bSnapshotReady = true;
}

void AQuitHUD::RefreshMatch(const AQTGameState* GameState)
{
	const EQTMatchPhase Phase = GameState->get_match_phase();

	// 시계: 시작 전에는 정해 둔 시간(12:00), 시작한 뒤에는 서버 시계 기준 남은 시간
	const double RemainingSeconds = (Phase == EQTMatchPhase::WaitingToStart) ? WaitingTimeSeconds : GameState->get_remaining_time();
	HUDWidget->SetRemainingTime(static_cast<float>(RemainingSeconds));

	// 경기 중에는 결과 화면에 쓸 시간을 미리 잡아 둔다. (끝나면 남은 시간이 0으로 바뀌어서 그때는 못 구함)
	if (Phase == EQTMatchPhase::Playing)
	{
		LastPlayingRemaining = RemainingSeconds;

		// 전체 시간 = 남은 시간 / (1 - 지난 비율). GameState의 시작 · 종료 시각은 protected라서 공개된 두 값으로 계산한다.
		// 비율이 0이나 1에 너무 가까우면 나눗셈 오차가 커서 그때는 건너뛴다. (경기 중 아무 때나 한 번만 구해지면 됨)
		const double ElapsedRatio = GameState->get_elapsed_ratio();
		if (ElapsedRatio > 0.01 && ElapsedRatio < 0.99)
		{
			MatchTotalSeconds = RemainingSeconds / (1.0 - ElapsedRatio);
		}
	}

	// 매치가 막 시작됐으면
	if (Phase == EQTMatchPhase::Playing && LastPhase == EQTMatchPhase::WaitingToStart)
	{
		AddGameLog(EQuitLogType::System, FText::GetEmpty(), FText::FromString(TEXT("근무 시작! 분노 게이지 100 + 사직서를 들고 정문으로")));
	}

	// 로비: 경기 시작 전(대기 시간)에는 로비 화면을 띄우고 내용을 바꾼다.
	// 시작하면(또는 이미 끝났으면) 닫고 게임 조작으로 돌아간다. 결과 화면보다 먼저 처리해서, 결과 화면의 UI 조작 모드를 덮어쓰지 않게 한다.
	if (Phase == EQTMatchPhase::WaitingToStart)
	{
		RefreshLobby(GameState);
	}
	else if (HUDWidget->IsLobbyShown())
	{
		HUDWidget->HideLobby();
		ResetLobby();
	}

	// 로비가 닫힌 뒤에 띄운다. 경기 중 입장해 처음부터 Playing을 읽어도 표시된다.
	if (Phase == EQTMatchPhase::Playing)
	{
		TryShowTutorial(GameState);
	}

	// 결과 화면이 열릴 때 튜토리얼이 남아 있으면 먼저 화면에서 내린다.
	if (Phase == EQTMatchPhase::Ended && IsValid(TutorialWidget))
	{
		TutorialWidget->RemoveFromParent();
		TutorialWidget = nullptr;
	}


	// 끝났으면 한 번만. 결과는 상태보다 늦게 복제될 수 있어서, 끝난 이유가 올 때까지 기다린다.
	if (Phase == EQTMatchPhase::Ended && !bEndLogged)
	{
		const FQTMatchResult Result = GameState->get_match_result();
		if (Result.end_reason == EQTMatchEndReason::TimeUp)
		{
			AddGameLog(EQuitLogType::System, FText::GetEmpty(), FText::FromString(TEXT("퇴근 시간 · 아무도 퇴사하지 못했어요")));
			bEndLogged = true;
		}
		else if (Result.end_reason == EQTMatchEndReason::Quit)
		{
			// 이긴 사람을 PlayerId로 찾는다.
			if (const APlayerState* Winner = FindPlayerStateById(GameState, Result.winner_player_id))
			{
				AddGameLog(EQuitLogType::Letter, GetDisplayName(GameState, Winner), FText::FromString(TEXT("퇴사 성공!")));
			}
			bEndLogged = true;
		}

		// 끝난 이유가 왔으면 순위표도 같이 와 있다. (서버가 결과를 한 번에 넣어서 같이 복제됨) → 결과 화면을 띄운다.
		// bEndLogged가 true가 되는 이번 한 번만 들어온다.
		if (bEndLogged)
		{
			ShowMatchResult(GameState, Result);
		}
	}

	// 배경음: 로비 → 경기 중 → 끝남에 맞춰 바꾼다. (같은 곡이면 아무것도 안 함)
	RefreshMusic(Phase);

	LastPhase = Phase;
}

void AQuitHUD::TryShowTutorial(const AQTGameState* GameState)
{
	if (!GameState || GameState->get_match_phase() != EQTMatchPhase::Playing || !HUDWidget || HUDWidget->IsLobbyShown() || !TutorialWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("!! TryShowTutorial 진입: Phase=%d / HUDWidget=%s / TutorialClass=%s"),
			GameState ? static_cast<int32>(GameState->get_match_phase()) : -1,
			*GetNameSafe(HUDWidget.Get()),
			*GetNameSafe(TutorialWidgetClass.Get()));

		return;
	}

	APlayerController* PC = GetOwningPlayerController();
	UQTGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance<UQTGameInstance>() : nullptr;

	if (!IsValid(PC) || !PC->IsLocalController() || !IsValid(GameInstance) || GameInstance->has_shown_tutorial_this_run())
	{
		return;
	}



	UUserWidget* NewTutorial = CreateWidget<UUserWidget>(PC, TutorialWidgetClass);
	if (!IsValid(NewTutorial))
	{
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: WBP_Tutorial 생성 실패."));
		return;

	}

	TutorialWidget = NewTutorial;
	TutorialWidget->AddToViewport(100);

	// 실제로 화면에 붙인 뒤 기록한다. 이번 실행의 다음 매치·재접속에서는 다시 뜨지 않는다.
	GameInstance->mark_tutorial_shown_this_run();

	// 플레이어 조작만 UI로 돌린다. 매치 시간·서버 타이머는 일시정지하지 않는다.
	SetUIOnlyInputMode(TutorialWidget);

	UE_LOG(LogTemp, Log, TEXT("!! 이번 실행의 첫 매치: 튜토리얼 팝업 표시"));
}


void AQuitHUD::ShowMatchResult(const AQTGameState* GameState, const FQTMatchResult& Result)
{
	if (!HUDWidget || !GameState)
	{
		return;
	}

	const bool bSomeoneQuit = (Result.end_reason == EQTMatchEndReason::Quit);

	// 전체 시간: 경기 중에 계산해 둔 값을 초 단위로 반올림한다. (119.98 → 120. 결과 화면은 초 아래를 버려서 "01:59"가 되지 않게)
	// 못 구했으면(경기 중 값을 한 번도 못 읽음) 시작 전 시계 시간(12:00)
	const double TotalSeconds = (MatchTotalSeconds > 0.0) ? FMath::RoundToDouble(MatchTotalSeconds) : static_cast<double>(WaitingTimeSeconds);

	FQuitResultInfo Info;
	Info.bSomeoneQuit = bSomeoneQuit;
	Info.TotalSeconds = static_cast<float>(TotalSeconds);
	// 끝난 시각: 시간이 다 돼서 끝났으면 전체 시간. 퇴사로 끝났으면 마지막으로 읽은 남은 시간으로 계산한다. (0.1초 안쪽 차이)
	Info.MatchSeconds = static_cast<float>(bSomeoneQuit ? FMath::Clamp(TotalSeconds - LastPlayingRemaining, 0.0, TotalSeconds) : TotalSeconds);
	Info.RoomName = MakeRoomName(GameState);
	Info.ReturnSeconds = ResultReturnSeconds;

	// "나"인지 알려고 내 PlayerState를 꺼낸다. (아직 안 왔으면 "나" 표시만 빠진다)
	const APlayerController* PC = GetOwningPlayerController();
	const APlayerState* MyPlayerState = PC ? PC->GetPlayerState<APlayerState>() : nullptr;

	// 순위표: 서버가 정해 준 순서(1등부터) 그대로 넣는다. 퇴사로 끝났으면 퇴사한 사람이 맨 앞(1등)이다.
	for (int32 Index = 0; Index < Result.rankings.Num(); ++Index)
	{
		const FQTPlayerResult& PlayerResult = Result.rankings[Index];
		const APlayerState* PlayerState = FindPlayerStateById(GameState, PlayerResult.player_id);

		FQuitResultEntry Entry;

		// 결과가 나온 뒤 방을 나간 사람: PlayerState가 없다. → 결과 칸 "출장 중", 줄을 흐리게 (성은님 요청)
		Entry.bLeft = (PlayerState == nullptr);

		// 이름: 서버가 결과를 만들 때 적어 둔 이름(FQTPlayerResult::player_name)을 쓴다. (성은님 요청)
		// 결과를 띄우는 순간 그 사람이 나가 있어도 이름이 남아 있다. 혹시 비어 있으면 아직 방에 있는 사람은 HUD와 같은 이름, 나간 사람은 "회사원"
		Entry.PlayerName = FText::FromString(PlayerResult.player_name);
		if (Entry.PlayerName.IsEmpty())
		{
			Entry.PlayerName = PlayerState ? GetDisplayName(GameState, PlayerState) : FText::FromString(TEXT("회사원"));
		}
		Entry.Rank = (PlayerResult.rank > 0) ? PlayerResult.rank : Index + 1;

		// 자리 번호 · 색: 아직 방에 있으면 사원증 · 순위 칸 · 명찰과 같은 규칙.
		// 나간 사람은 자리를 몰라서 0(사원증 카드에 "출장 중") + 회색 #B9B2A4
		Entry.SeatNumber = PlayerState ? GetSeatNumber(GameState, PlayerState) : 0;
		Entry.SeatColor = PlayerState ? GetSeatColor(Entry.SeatNumber) : FLinearColor(FColor(185, 178, 164));

		Entry.bIsMe = (MyPlayerState && PlayerResult.player_id == MyPlayerState->GetPlayerId());

		// 퇴사: 서버가 표시한 값. 혹시 비어 있어도 퇴사로 끝난 경기의 승자면 퇴사로 본다.
		Entry.bQuit = PlayerResult.quit_success || (bSomeoneQuit && PlayerResult.player_id == Result.winner_player_id);
		Entry.Anger = PlayerResult.anger_gauge;

		// 서버에서 확정한 결과 통계를 UI 결과 행에 복사한다.
		Entry.MissionCount = PlayerResult.missions_completed;
		Entry.BodySlamCount = PlayerResult.body_slam_hits;
		Entry.NagCount = PlayerResult.boss_stuns_received;

		Info.Entries.Add(Entry);
	}

	// HUD 위젯이 열려 있던 창을 닫고 결과 화면을 띄운 뒤 커서를 보이게 한다. (WBP_HUD에 ResultWidget이 없으면 아무것도 안 함)
	HUDWidget->ShowResult(Info);

	// 결과 음악은 한 번만. (경기 배경음은 끝남 단계에서 RefreshMusic이 줄이며 끈다)
	// 결과 화면이 뜨는 순간은 한 번뿐이라, 다른 효과음처럼 처음 읽기를 기다리지 않고 바로 낸다.
	if (ResultMusic)
	{
		UGameplayStatics::PlaySound2D(this, ResultMusic);
	}
}


void AQuitHUD::RefreshMusic(EQTMatchPhase Phase)
{
	switch (Phase)
	{
	case EQTMatchPhase::WaitingToStart:
		PlayMusic(LobbyMusic);
		break;
	case EQTMatchPhase::Playing:
		PlayMusic(MatchMusic);
		break;
	default:
		// 끝남: 경기 배경음을 줄이며 끈다. 결과 음악(ResultMusic)은 결과 화면이 뜰 때 따로 나온다.
		PlayMusic(nullptr);
		break;
	}

	// 사무실 소음은 경기 중에만 깔아 둔다. (로비 · 결과 화면에서는 줄이며 끔)
	RefreshAmbience(Phase == EQTMatchPhase::Playing);
}

void AQuitHUD::PlayMusic(USoundBase* Music)
{
	// 같은 곡이 이미 나오고 있으면 그대로 둔다. 0.1초마다 불려서, 안 막으면 매번 처음부터 다시 튼다.
	if (Music == CurrentMusic)
	{
		return;
	}
	CurrentMusic = Music;

	// 앞 곡: MusicFadeSeconds 동안 줄어들다가 멈춘다. 멈추면 컴포넌트는 저절로 지워진다. (아래 CreateSound2D의 bAutoDestroy = true)
	// IsValid: 에셋에 Looping을 안 켜서 곡이 한 번 끝나 저절로 지워진 경우도 있어서 확인한다.
	if (IsValid(MusicComponent))
	{
		MusicComponent->FadeOut(MusicFadeSeconds, 0.f);
	}
	MusicComponent = nullptr;

	if (!Music)
	{
		return;
	}

	// 새 곡: 2D 소리(어디에 있든 같은 크기)로 만들어서 커지면서 시작한다.
	// HUD는 내 화면에만 있어서 내 컴퓨터에서만 들린다. 리슨 서버의 방장이 틀어도 다른 사람에게는 안 간다.
	// PlaySound2D 대신 CreateSound2D를 쓰는 이유: 컴포넌트를 받아 둬야 다음 곡으로 바꿀 때 줄이며 끌 수 있어서
	MusicComponent = UGameplayStatics::CreateSound2D(this, Music, 1.f, 1.f, 0.f, nullptr, false, true);
	if (MusicComponent)
	{
		MusicComponent->FadeIn(MusicFadeSeconds);
	}
}

void AQuitHUD::RefreshAmbience(bool bWant)
{
	// IsValid: 에셋에 Looping을 안 켜서 한 번 끝나 저절로 지워졌으면 다시 튼다.
	const bool bPlaying = IsValid(AmbienceComponent);

	if (bWant && MatchAmbience && !bPlaying)
	{
		// 배경음과 같은 방법: 2D 소리를 만들어서 커지면서 시작. 컴포넌트를 받아 둬야 나중에 줄이며 끌 수 있다.
		AmbienceComponent = UGameplayStatics::CreateSound2D(this, MatchAmbience, 1.f, 1.f, 0.f, nullptr, false, true);
		if (AmbienceComponent)
		{
			AmbienceComponent->FadeIn(MusicFadeSeconds);
		}
	}
	else if (!bWant && bPlaying)
	{
		AmbienceComponent->FadeOut(MusicFadeSeconds, 0.f);
		AmbienceComponent = nullptr;
	}
}

void AQuitHUD::DuckMusic(float Seconds, float Volume)
{
	// 지금 나오는 배경음이 없으면 줄일 것도 없다.
	if (!IsValid(MusicComponent) || Seconds <= 0.f)
	{
		return;
	}

	// AdjustVolume: 곡을 멈추지 않고 크기만 0.3초 동안 바꾼다. (FadeOut은 끝나면 곡이 멈춰서 안 씀)
	MusicComponent->AdjustVolume(0.3f, FMath::Clamp(Volume, 0.f, 1.f));
	DuckedMusicComponent = MusicComponent.Get();

	// Seconds 뒤에 되돌린다. 같은 타이머를 다시 걸면 앞 것은 취소돼서, 겹쳐 불려도 마지막 소리가 끝날 때 한 번만 되돌린다.
	GetWorldTimerManager().SetTimer(MusicDuckTimer, this, &AQuitHUD::RestoreMusicVolume, Seconds, false);
}

void AQuitHUD::RestoreMusicVolume()
{
	// 그 사이 경기 단계가 바뀌어 다른 곡이 됐으면(새 곡은 원래 크기로 시작) 건드리지 않는다.
	if (IsValid(MusicComponent) && MusicComponent == DuckedMusicComponent.Get())
	{
		MusicComponent->AdjustVolume(0.8f, 1.f);
	}
	DuckedMusicComponent.Reset();
}

void AQuitHUD::PlayFeedbackSound(USoundBase* Sound)
{
	// 처음 한 번 다 읽기 전에는 안 낸다. 접속하자마자 "들고 있던 아이템 · 원래 게이지"가 새로 생긴 것처럼 보여서 소리가 나지 않게
	if (Sound && bSnapshotReady)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void AQuitHUD::PlayFailSound()
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (Now - LastFailSoundTime < FailSoundGap)
	{
		return;
	}
	LastFailSoundTime = Now;
	PlayFeedbackSound(FailSound);
}

//void AQuitHUD::HandleResultLeaveClicked()
//{
//	// 경기가 진짜 끝났을 때만 메뉴로 간다. (테스트 맵에서 Enter로 띄운 미리보기 결과는 경기 중이라 아무것도 안 함)
//	const UWorld* World = GetWorld();
//	const AQTGameState* GameState = World ? World->GetGameState<AQTGameState>() : nullptr;
//	if (!GameState || GameState->get_match_phase() != EQTMatchPhase::Ended || MainMenuLevel.IsNull())
//	{
//		return;
//	}

//	// 메인 메뉴 맵을 연다. 클라이언트는 방에서 나가고,
//	// 방장이 누르면 방(리슨 서버)이 닫혀서 다른 사람은 접속이 끊긴 뒤 기본 맵(Project Settings의 Game Default Map)으로 간다.
//	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
//}

void AQuitHUD::HandleResultLeaveClicked()
{
	UWorld* World = GetWorld();
	const AQTGameState* GameState = World ? World->GetGameState<AQTGameState>() : nullptr;

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][HUD RESULT LEAVE] 호출 / World: %s / Phase: %d / MenuLevelValid: %d"),
		*GetNameSafe(World),
		GameState ? static_cast<int32>(GameState->get_match_phase()) : INDEX_NONE,
		MainMenuLevel.IsNull() ? 0 : 1);

	if (!GameState || GameState->get_match_phase() != EQTMatchPhase::Ended || MainMenuLevel.IsNull())
	{
		return;
	}

	UQTGameInstance* GameInstance = World->GetGameInstance<UQTGameInstance>();
	if (IsValid(GameInstance))
	{
		GameInstance->clear_room_entry_request();
	}

	// 기존 Result 나가기 동작은 유지한다.
	// 클라이언트는 방에서 나가고, 방장이 누르면 리슨 서버 월드를 떠난다.
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

FText AQuitHUD::MakeRoomName(const AQTGameState* GameState) const
{
	if (!GameState)
	{
		return FText::GetEmpty();
	}

	// 방장 = 맵을 연 사람. 맵을 열면서 제일 먼저 들어오니까 PlayerId가 제일 작다. (= 1번 자리)
	// PlayerId는 서버가 정해서 복제하는 값이라, 방장이 누군지 따로 복제하지 않아도 모든 컴퓨터에서 같은 사람이 나온다.
	const APlayerState* Host = nullptr;
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (!PlayerState || PlayerState->IsABot())
		{
			continue;
		}
		if (!Host || PlayerState->GetPlayerId() < Host->GetPlayerId())
		{
			Host = PlayerState;
		}
	}

	// 방장을 못 찾으면 빈 글자. 결과 화면은 방 이름이 비어 있으면 WBP에 적어 둔 글자를 그대로 보여 준다.
	if (!Host)
	{
		return FText::GetEmpty();
	}

	// 손님(클라이언트) 컴퓨터에서 방장이 "나"로 나오면 아직 방장 정보가 안 온 것이다. (손님은 방장일 수 없다)
	// 접속 직후 잠깐 명단에 나만 있어서 "내 이름의 방 1 / 4"로 보이던 것을 막는다. → 못 찾은 것과 같게 빈 글자
	const APlayerController* PC = GetOwningPlayerController();
	if (GetNetMode() == NM_Client && PC && Host == PC->GetPlayerState<APlayerState>())
	{
		return FText::GetEmpty();
	}
	return FText::Format(RoomNameFormat, GetDisplayName(GameState, Host));
}

void AQuitHUD::RefreshLobby(const AQTGameState* GameState)
{
	UWorld* World = GetWorld();
	const APlayerController* PC = GetOwningPlayerController();
	if (!World || !PC || !HUDWidget || !GameState)
	{
		return;
	}

	const APlayerState* MyPlayerState = PC->GetPlayerState<APlayerState>();

	// 참가자: 이름 · 자리 번호 · 자리 색은 사원증 · 순위 · 명찰과 같은 규칙
	FQuitLobbyInfo Info;
	Info.RoomName = MakeRoomName(GameState);
	Info.MaxPlayers = LobbyMaxPlayers;

	// 클라이언트에서 방장 PlayerState가 아직 복제되지 않았더라도
	// 로비 화면 자체는 먼저 띄운다. 실제 방장 이름이 오면 다음 갱신에서 바뀐다.
	const FText WaitingForHostName =
		FText::FromString(TEXT("방장 정보 확인 중…"));

	if (Info.RoomName.IsEmpty() && GetNetMode() == NM_Client)
	{
		Info.RoomName = WaitingForHostName;

		// 처음 로비를 열 때만 기록한다. RefreshInterval마다 반복 출력하지 않는다.
		if (!bLobbyOpened)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("!! [로비진단][CLIENT WAIT HOST] 방장 정보 미도착 / 로비는 먼저 표시 / PlayerArray: %d"),
				GameState->PlayerArray.Num());
		}
	}

	TArray<int32> PlayerIds;   // Info.Players와 같은 순서. 로비 소식에서 사람을 구별하는 데 쓴다.
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (!PlayerState || PlayerState->IsABot())
		{
			continue;
		}

		FQuitLobbyPlayer Player;
		Player.PlayerName = GetDisplayName(GameState, PlayerState);
		Player.SeatNumber = GetSeatNumber(GameState, PlayerState);
		Player.SeatColor = GetSeatColor(Player.SeatNumber);
		Player.bIsMe = (PlayerState == MyPlayerState);
		Player.bIsHost = (Player.SeatNumber == 1);
		Player.bReady = IsPlayerReady(PlayerState);

		Info.Players.Add(Player);
		PlayerIds.Add(PlayerState->GetPlayerId());
	}

	// ↓ 로비 소식: 지난번에 본 사람들과 비교해서 들어옴 · 준비 · 나감을 한 줄씩 남긴다.
	const int32 PlayerCount = Info.Players.Num();
	const double Now = World->GetTimeSeconds();

	// 처음 열 때: 환영 한 줄
	if (!bLobbyOpened)
	{
		const FText RoomText =
			Info.RoomName.IsEmpty()
			? FText::FromString(TEXT("방"))
			: Info.RoomName;

		HUDWidget->AddLobbyNotice(
			FText::Format(LobbyWelcomeFormat, RoomText));
	}

	for (int32 Index = 0; Index < PlayerCount; ++Index)
	{
		const FQuitLobbyPlayer& Player = Info.Players[Index];
		FQuitLobbyMember* Member = LobbyMembers.Find(PlayerIds[Index]);

		// 처음 보는 사람: 기억만 해 둔다. 로비를 열 때부터 있던 사람
		// (나 포함)은 "들어왔어요"를 띄우지 않는다.
		if (!Member)
		{
			FQuitLobbyMember& NewMember = LobbyMembers.Add(PlayerIds[Index]);
			NewMember.Name = Player.PlayerName;
			NewMember.bReady = Player.bReady;
			NewMember.JoinTime = Now;
			NewMember.bJoinAnnounced = !bLobbyOpened;
			continue;
		}

		// 이름이 "PC-…"에서 닉네임으로 바뀌면 따라간다.
		Member->Name = Player.PlayerName;

		// 들어온 지 LobbyJoinNoticeDelay초가 지나면 "들어왔어요"
		if (!Member->bJoinAnnounced
			&& Now - Member->JoinTime >= LobbyJoinNoticeDelay)
		{
			Member->bJoinAnnounced = true;

			HUDWidget->AddLobbyNotice(
				FText::Format(
					LobbyJoinedFormat,
					Player.PlayerName,
					PlayerCount,
					LobbyMaxPlayers));
		}

		// 준비 상태가 바뀌었으면
		if (Member->bReady != Player.bReady)
		{
			Member->bReady = Player.bReady;

			HUDWidget->AddLobbyNotice(
				FText::Format(
					Player.bReady ? LobbyReadyFormat : LobbyUnreadyFormat,
					Player.PlayerName));
		}
	}

	// 지난번엔 있었는데 이번엔 없는 사람 = 나간 사람
	for (auto It = LobbyMembers.CreateIterator(); It; ++It)
	{
		if (PlayerIds.Contains(It.Key()))
		{
			continue;
		}

		// "들어왔어요"를 띄운 사람만 나갔다고 알린다.
		if (It.Value().bJoinAnnounced)
		{
			HUDWidget->AddLobbyNotice(
				FText::Format(
					LobbyLeftFormat,
					It.Value().Name,
					PlayerCount,
					LobbyMaxPlayers));
		}

		It.RemoveCurrent();
	}

	bLobbyOpened = true;

	// 카드는 자리 순서대로
	Info.Players.Sort(
		[](const FQuitLobbyPlayer& A, const FQuitLobbyPlayer& B)
		{
			return A.SeatNumber < B.SeatNumber;
		});

	const bool bWasLobbyShown = HUDWidget->IsLobbyShown();
	const bool bLobbyChanged = !IsSameLobby(Info, LastLobbyInfo);

	// 처음이거나 바뀌었을 때만 다시 그린다.
	if (!bWasLobbyShown || bLobbyChanged)
	{
		if (!bWasLobbyShown)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("!! [로비진단][SHOW REQUEST] 로비 표시 요청 / NetMode: %d / 방 이름: %s / 표시 인원: %d"),
				static_cast<int32>(GetNetMode()),
				*Info.RoomName.ToString(),
				Info.Players.Num());
		}
		else if (LastLobbyInfo.RoomName.EqualTo(WaitingForHostName)
			&& !Info.RoomName.EqualTo(WaitingForHostName))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("!! [로비진단][HOST NAME ARRIVED] 방 이름 갱신: %s"),
				*Info.RoomName.ToString());
		}

		LastLobbyInfo = Info;
		HUDWidget->ShowLobby(Info);
	}

	// 채팅 칸: 내 채팅 컴포넌트가 와 있어야 보낼 수 있다.
	const bool bChatReady =
		bEnableLobbyChat
		&& UQuitChatComponent::FindLocal(PC) != nullptr;

	if (bChatReady != bLobbyChatReady)
	{
		bLobbyChatReady = bChatReady;
		HUDWidget->SetLobbyChatEnabled(bChatReady);
	}
}


void AQuitHUD::ResetLobby()
{
	LastLobbyInfo = FQuitLobbyInfo();
	LobbyMembers.Reset();
	bLobbyOpened = false;
	bLobbyChatReady = false;

	if (HUDWidget)
	{
		HUDWidget->ClearLobbyNotices();
		HUDWidget->SetLobbyChatEnabled(false);
	}
}

bool AQuitHUD::IsPlayerReady(const APlayerState* PlayerState) const
{
	// 준비 값은 서버가 바꾸고 모두에게 복제된다. (성은님 파트) 그래서 어느 컴퓨터에서 읽어도 같은 값이다.
	const AQTPlayerState* QTPlayerState = Cast<AQTPlayerState>(PlayerState);
	return QTPlayerState && QTPlayerState->is_ready();
}

bool AQuitHUD::IsSameLobby(const FQuitLobbyInfo& A, const FQuitLobbyInfo& B)
{
	if (!A.RoomName.EqualTo(B.RoomName) || A.MaxPlayers != B.MaxPlayers || A.Players.Num() != B.Players.Num())
	{
		return false;
	}

	for (int32 Index = 0; Index < A.Players.Num(); ++Index)
	{
		const FQuitLobbyPlayer& PlayerA = A.Players[Index];
		const FQuitLobbyPlayer& PlayerB = B.Players[Index];
		if (!PlayerA.PlayerName.EqualTo(PlayerB.PlayerName)
			|| PlayerA.SeatNumber != PlayerB.SeatNumber
			|| !PlayerA.SeatColor.Equals(PlayerB.SeatColor)
			|| PlayerA.bIsMe != PlayerB.bIsMe
			|| PlayerA.bIsHost != PlayerB.bIsHost
			|| PlayerA.bReady != PlayerB.bReady)
		{
			return false;
		}
	}
	return true;
}

void AQuitHUD::HandleLobbyReadyClicked()
{
	// 서버에 준비 / 준비 취소를 보낸다. (성은님 파트 server_set_ready. 대기 시간이 아니면 서버가 거절한다)
	// 서버가 값을 바꾸면 모두에게 복제되고, RefreshLobby가 0.1초 안에 모두의 화면(카드 · 로비 소식)에 반영한다.
	// 그래서 여기서 화면을 직접 바꾸지 않는다. (직접 바꾸면 서버가 거절했을 때 내 화면만 틀어진다)
	const APlayerController* PC = GetOwningPlayerController();
	AQTPlayerState* MyPlayerState = PC ? PC->GetPlayerState<AQTPlayerState>() : nullptr;
	if (!MyPlayerState)
	{
		return;
	}

	MyPlayerState->server_set_ready(!MyPlayerState->is_ready());
}

void AQuitHUD::HandleLobbyLeaveClicked()
{
	const UWorld* World = GetWorld();
	const AQTGameState* GameState = World ? World->GetGameState<AQTGameState>() : nullptr;

	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][HUD LOBBY LEAVE] 호출 / World: %s / Phase: %d / MenuLevelValid: %d"),
		*GetNameSafe(World),
		GameState ? static_cast<int32>(GameState->get_match_phase()) : INDEX_NONE,
		MainMenuLevel.IsNull() ? 0 : 1);

	// 진짜 로비(경기 시작 전)일 때만 메뉴로 간다.
	if (!GameState || GameState->get_match_phase() != EQTMatchPhase::WaitingToStart || MainMenuLevel.IsNull())
	{
		return;
	}

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

void AQuitHUD::HandleLobbyChatSubmitted(const FString& Message)
{
	// 화면에 바로 붙이지 않고 서버로만 보낸다. 서버가 모두에게(나 포함) 돌려보내면 그때 AddLobbyChat이 붙인다.
	// → 모두의 화면에 같은 순서로 보이고, 서버가 버린 글(도배)은 내 화면에도 안 나온다.
	// 채팅 컴포넌트가 아직 안 왔으면 보낼 길이 없다. (그동안은 채팅 칸이 꺼져 있다)
	if (!bEnableLobbyChat)
	{
		return;
	}
	if (UQuitChatComponent* Chat = UQuitChatComponent::FindLocal(GetOwningPlayerController()))
	{
		Chat->SendChat(Message.Left(ChatMaxLength));
	}
}

void AQuitHUD::AddLobbyChat(const APlayerState* Sender, const FString& Message)
{
	// 로비가 떠 있을 때만. (경기가 시작된 뒤에 늦게 온 채팅은 버린다)
	if (!HUDWidget || !HUDWidget->IsLobbyShown() || !Sender || Message.IsEmpty())
	{
		return;
	}

	// 이름 · 자리 색은 로비 카드 · 순위 · 명찰과 같은 규칙. 내가 보낸 글이면 bIsMe (소리 없이 맨 아래로)
	const UWorld* World = GetWorld();
	const AQTGameState* GameState = World ? World->GetGameState<AQTGameState>() : nullptr;
	const APlayerController* PC = GetOwningPlayerController();
	const bool bIsMe = PC && PC->GetPlayerState<APlayerState>() == Sender;

	HUDWidget->AddLobbyChat(GetDisplayName(GameState, Sender), FText::FromString(Message),
		GetSeatColor(GetSeatNumber(GameState, Sender)), bIsMe);
}

void AQuitHUD::HandleRankingPressed()
{
	// 결과 화면 · 로비 · 메신저 창이 떠 있으면 무시한다. (보통은 키가 그 창으로 가서 여기까지 오지도 않는다)
	if (!HUDWidget || HUDWidget->IsResultShown() || HUDWidget->IsLobbyShown() || HUDWidget->IsMessengerOpen())
	{
		return;
	}

	if (bRankingHoldToShow)
	{
		HUDWidget->ShowRanking();
	}
	else
	{
		HUDWidget->ToggleRanking();
	}
}

void AQuitHUD::HandleRankingReleased()
{
	// 누르는 동안만 보이는 방식일 때만 뗄 때 숨긴다.
	if (HUDWidget && bRankingHoldToShow)
	{
		HUDWidget->HideRanking();
	}
}

void AQuitHUD::HandleMenuPressed()
{
	// 결과 화면 · 로비 · 메신저 창이 떠 있으면 무시한다. (보통은 키가 그 창으로 가서 여기까지 오지도 않는다. 메신저의 Esc는 미션 취소)
	if (!HUDWidget || HUDWidget->IsResultShown() || HUDWidget->IsLobbyShown() || HUDWidget->IsMessengerOpen())
	{
		return;
	}

	// 메뉴가 뜬 뒤에는 키가 메뉴로 가서 보통 여기에 안 온다. 혹시 오면 닫는다.
	if (HUDWidget->IsMenuOpen())
	{
		HUDWidget->CloseMenu();
		return;
	}

	// 방 정보를 먼저 넣고 연다. (열자마자 빈 칸이 보이지 않게)
	const UWorld* World = GetWorld();
	RefreshMenuRoom(World ? World->GetGameState<AQTGameState>() : nullptr);
	HUDWidget->OpenMenu();
}

void AQuitHUD::HandleMenuLeaveClicked()
{
	UE_LOG(LogTemp, Warning,
		TEXT("!! [방진단][HUD ESC LEAVE] 호출 / World: %s / MenuLevelValid: %d"),
		*GetNameSafe(GetWorld()),
		MainMenuLevel.IsNull() ? 0 : 1);

	if (MainMenuLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: MainMenuLevel is empty. Set it in BP_QuitHUD."));
		return;
	}

	// 메인 메뉴 맵을 연다. 결과 화면 · 로비와 달리 언제든 나갈 수 있다.
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

void AQuitHUD::RefreshMenuRoom(const AQTGameState* GameState)
{
	if (!HUDWidget)
	{
		return;
	}

	// QT 게임 모드가 아닌 맵(테스트 맵)에는 방이 없다. → 빈 이름을 넣어서 칸을 숨긴다.
	if (!GameState)
	{
		HUDWidget->SetMenuRoom(FText::GetEmpty(), 0, LobbyMaxPlayers);
		return;
	}

	// 인원 = 지금 방에 있는 사람 수 (로비 인원과 같은 규칙: 봇은 안 셈)
	int32 PlayerCount = 0;
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (PlayerState && !PlayerState->IsABot())
		{
			++PlayerCount;
		}
	}

	// 방 이름은 결과 화면 · 로비와 같은 "방장 닉네임 + 의 방". 방장을 아직 못 찾으면 빈 글자 → 칸을 숨긴다.
	HUDWidget->SetMenuRoom(MakeRoomName(GameState), PlayerCount, LobbyMaxPlayers);
}

void AQuitHUD::RefreshMyFloor()
{
	// 층 위치를 안 넣었으면(FloorCenters가 비어 있음) 층은 테스트 키에 맡긴다.
	const APawn* MyPawn = GetOwningPawn();
	if (FloorCenters.Num() == 0 || !MyPawn)
	{
		return;
	}

	// 층이 바뀌었을 때만 넣는다. (엘리베이터 창 "현재 층" · 내가 든 사직서 층도 같이 바뀐다)
	const int32 Floor = GetFloorAt(MyPawn->GetActorLocation());
	if (Floor != LastMyFloor)
	{
		LastMyFloor = Floor;
		HUDWidget->SetCurrentFloor(Floor);
	}
}

void AQuitHUD::RefreshPlayers(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState)
{
	const AQTPlayerState* Holder = GameState->get_letter_holder();
	TArray<FQuitRankingEntry> Ranking;
	bool bMyStunned = false;

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		const AQTPlayerState* QTPlayerState = Cast<AQTPlayerState>(PlayerState);
		if (!QTPlayerState)
		{
			continue;
		}

		const TWeakObjectPtr<APlayerState> Key(PlayerState);
		const int32 Anger = QTPlayerState->get_anger_gauge();
		const FText Name = GetDisplayName(GameState, PlayerState);

		if (int32* LastAnger = LastAngers.Find(Key))
		{
			// 게이지가 올랐으면 "미션 완료 +10"
			if (bLogAngerGain && Anger > *LastAnger)
			{
				AddGameLog(EQuitLogType::Mission, Name, FText::FromString(FString::Printf(TEXT("미션 완료 +%d"), Anger - *LastAnger)));
			}
			*LastAnger = Anger;
		}
		else
		{
			// 처음 보는 플레이어는 지금 값만 기억한다. (들어오기 전 일은 로그로 남기지 않음)
			LastAngers.Add(Key, Anger);
		}

		// 처음으로 100이 됐으면 "분노 게이지 100 · 퇴사 가능"
		if (QTPlayerState->is_quit_ready() && !QuitReadyPlayers.Contains(Key))
		{
			QuitReadyPlayers.Add(Key);
			AddGameLog(EQuitLogType::System, Name, FText::FromString(TEXT("분노 게이지 100 · 퇴사 가능")));
		}

		// 순위 한 줄. 정렬은 순위 칸이 게이지 순으로 한다.
		FQuitRankingEntry Entry;
		Entry.PlayerName = Name;
		Entry.Anger = Anger;
		Entry.SeatColor = GetSeatColor(GetSeatNumber(GameState, PlayerState));
		Entry.bIsMe = (QTPlayerState == MyPlayerState);
		Entry.bHasLetter = (QTPlayerState == Holder);

		// 스턴: 명찰과 같은 값(캐릭터 파트의 IsStunned). 순위 칸에 "스턴" 꼬리표
		const AQUITCharacter* Character = Cast<AQUITCharacter>(PlayerState->GetPawn());
		Entry.bIsStunned = Character && Character->IsStunned();
		if (Entry.bIsMe)
		{
			bMyStunned = Entry.bIsStunned;
		}
		Ranking.Add(Entry);
	}

	// 내가 막 스턴에 걸렸으면 실패 소리 (부장한테 잡힘 · 몸통 박치기에 맞음). 걸려 있는 동안 계속 나지 않게 막 바뀐 순간만
	if (bMyStunned && !bLastMyStunned)
	{
		PlayFailSound();
	}
	bLastMyStunned = bMyStunned;

	// 순위: 바뀌었을 때만 다시 그린다.
	if (!IsSameRanking(Ranking, LastRanking))
	{
		LastRanking = Ranking;
		HUDWidget->SetRanking(Ranking);
	}

	// 내 분노 게이지 (사직서를 든 채로 100이 되면 HUD가 "퇴사 가능!" 배너를 띄운다)
	const int32 MyAnger = MyPlayerState->get_anger_gauge();
	if (MyAnger != LastMyAnger)
	{
		// 올랐으면 성공 소리. 게이지는 미션 보상으로만 올라서 = 미션 성공. (처음 읽은 값은 오른 게 아니라서 뺀다)
		if (LastMyAnger != INDEX_NONE && MyAnger > LastMyAnger)
		{
			PlayFeedbackSound(AngerGainSound);
		}
		LastMyAnger = MyAnger;
		HUDWidget->SetAnger(MyAnger);
	}

	// 내 사원증: 이름이나 자리 번호가 바뀌었을 때만
	const int32 Seat = GetSeatNumber(GameState, MyPlayerState);
	const FText Name = GetDisplayName(GameState, MyPlayerState);
	if (Seat != LastIdCardSeat || !Name.EqualTo(LastIdCardName))
	{
		LastIdCardSeat = Seat;
		LastIdCardName = Name;
		HUDWidget->SetMyIdCard(Name, Seat, GetSeatColor(Seat));
	}
}

void AQuitHUD::RefreshLetter(const AQTGameState* GameState, const AQTPlayerState* MyPlayerState)
{
	const bool bReleased = GameState->is_letter_released();
	const EQTLetterState State = GameState->get_letter_state();
	AQTPlayerState* Holder = GameState->get_letter_holder();

	// 상태(Held)와 들고 있는 사람은 따로 복제돼서 잠깐 어긋날 수 있다. 사람이 올 때까지 기다린다.
	if (State == EQTLetterState::Held && !Holder)
	{
		return;
	}

	APlayerState* OldHolder = LastLetterHolder.Get();
	const int32 HolderFloor = Holder ? GetPlayerFloor(Holder) : INDEX_NONE;

	const bool bChanged = (bReleased != bLastLetterReleased) || (State != LastLetterState) || (Holder != OldHolder);

	// 다른 사람이 들고 층을 옮겼으면 알림의 층만 바꾼다. (내가 들고 옮긴 건 HUD의 SetCurrentFloor가 처리)
	const bool bHolderMoved = Holder && Holder != MyPlayerState && HolderFloor != LastHolderFloor;

	// 들고 있는 사람의 층은 매번 기억해 둔다. 떨어뜨리면 이 층에 떨어진 것으로 보여 준다.
	if (Holder)
	{
		LastHolderFloor = HolderFloor;
	}

	if (!bChanged && !bHolderMoved)
	{
		return;
	}

	// 로그: 바뀐 순간에만 (처음 나타남 · 주움 · 빼앗음 · 놓침)
	if (bChanged)
	{
		if (bReleased && !bLastLetterReleased)
		{
			AddGameLog(EQuitLogType::System, FText::GetEmpty(),
				FText::FromString(FString::Printf(TEXT("사직서가 %s 사무실에 나타났어요"), *FloorText(LetterSpawnFloor))));
		}

		if (Holder && Holder != OldHolder)
		{
			const FText HolderName = GetDisplayName(GameState, Holder);
			if (OldHolder)
			{
				// 들고 있던 사람에게서 바로 넘어감 = 빼앗음 (예: "깃충돌러의 사직서를 빼앗음!")
				AddGameLog(EQuitLogType::Letter, HolderName,
					FText::Format(FText::FromString(TEXT("{0}의 사직서를 빼앗음!")), GetDisplayName(GameState, OldHolder)));
			}
			else
			{
				AddGameLog(EQuitLogType::Letter, HolderName, FText::FromString(TEXT("사직서 획득!")));
			}
		}
		else if (!Holder && OldHolder)
		{
			AddGameLog(EQuitLogType::BodySlam, GetDisplayName(GameState, OldHolder), FText::FromString(TEXT("사직서를 놓침")));
		}

		// 내가 들고 있던 사직서를 잃었으면(빼앗김 · 놓침) 실패 소리.
		// 경기 중일 때만: 내가 사직서를 들고 정문으로 나가 이긴 순간에도 들고 있는 사람이 바뀌어서, 그때 실패 소리가 나지 않게
		if (OldHolder && OldHolder == MyPlayerState && Holder != MyPlayerState
			&& GameState->get_match_phase() == EQTMatchPhase::Playing)
		{
			PlayFailSound();
		}
	}

	// 스킬 칸: 사직서가 나와야 스킬을 쓸 수 있다. 캐릭터 코드(AreSkillsUnlocked)가 보는 값과 같은 is_letter_released()로 정한다.
	// 위 bChanged에 bReleased가 들어 있어서, 사직서가 나온 순간 여기까지 와서 칸이 풀린다. (그 전에는 HUD 위젯이 잠긴 채로 시작)
	HUDWidget->SetSkillsUnlocked(bReleased);

	// 화면
	if (!bReleased || State == EQTLetterState::Locked)
	{
		// 아직 안 나옴
		HUDWidget->SetHoldingLetter(false);
		HUDWidget->HideLetterAlert();
	}
	else if (Holder && Holder == MyPlayerState)
	{
		// 내가 들었음: 사직서 든 화면 ("내가 들고 있어요" 알림 · "사직서 획득!" 배너도 HUD가 같이 바꾼다)
		HUDWidget->SetHoldingLetter(true);
	}
	else
	{
		HUDWidget->SetHoldingLetter(false);

		if (Holder)
		{
			// 다른 사람이 들고 있음
			HUDWidget->ShowLetterHolder(GetDisplayName(GameState, Holder), HolderFloor);
		}
		else if (State == EQTLetterState::Dropped)
		{
			// 바닥에 떨어짐: 들고 있던 사람이 마지막으로 있던 층
			HUDWidget->ShowLetterOnFloor(LastHolderFloor);
		}
		else
		{
			// 처음 자리에 있음 (2층 사무실)
			HUDWidget->ShowLetterAppeared(LetterSpawnFloor);
		}
	}

	// 이번 값을 기억해 둔다.
	bLastLetterReleased = bReleased;
	LastLetterState = State;
	LastLetterHolder = Holder;
}

void AQuitHUD::RefreshBossWarning()
{
	// 메신저 창이 닫혀 있으면 볼 필요 없다. (창을 열면 띠는 꺼진 채로 시작하고, 열려 있는 동안만 여기서 켜고 끈다)
	if (!bAutoBossWarning || !HUDWidget->IsMessengerOpen())
	{
		return;
	}

	// 부장을 아직 못 찾았으면 태그로 찾는다. 못 찾으면 다음에 또 찾는다. (부장이 나중에 생겨도 되게)
	if (!BossActor.IsValid())
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsWithTag(this, BossTag, FoundActors);
		if (FoundActors.Num() > 0)
		{
			BossActor = FoundActors[0];
		}
	}

	// 내 캐릭터나 부장이 없으면 경고도 없다.
	const APawn* MyPawn = GetOwningPawn();
	const AActor* Boss = BossActor.Get();
	if (!MyPawn || !Boss)
	{
		HUDWidget->HideMessengerBossWarning();
		return;
	}

	// 부장까지 거리. cm → m
	const double Meters = FVector::Dist(MyPawn->GetActorLocation(), Boss->GetActorLocation()) / 100.0;

	// 가까우면 띠를 켜고 거리를 넣는다. 0.1초마다 넣어도 메신저 창이 숫자가 바뀔 때만 글자를 바꾼다.
	// (바뀐 것만 넣는 다른 값들과 달리 매번 넣는 이유: 창을 닫았다가 바로 다시 열어도 띠가 바로 맞춰지게)
	if (Meters <= BossWarningDistance)
	{
		HUDWidget->ShowMessengerBossWarning(static_cast<float>(Meters));
	}
	else
	{
		HUDWidget->HideMessengerBossWarning();
	}
}

void AQuitHUD::RefreshNameplates(const AQTGameState* GameState)
{
	// BP_QuitHUD에 명찰 위젯을 안 넣었으면 명찰은 쓰지 않는다.
	if (!NameplateWidgetClass)
	{
		return;
	}

	const AQTPlayerState* Holder = GameState->get_letter_holder();

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		// 캐릭터가 아직 안 생겼거나 복제되기 전이면 다음 갱신 때 한다.
		APawn* Pawn = PlayerState ? PlayerState->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}

		// 셔츠 색 = 명찰 · 사원증과 같은 자리 색 (캐릭터 파트 SetShirtColor)
		if (AQUITCharacter* QuitCharacter = Cast<AQUITCharacter>(Pawn))
		{
			QuitCharacter->SetShirtColor(GetSeatColor(GetSeatNumber(GameState, PlayerState)));
		}

		// 명찰 위젯은 명찰 컴포넌트가 시작할 때 만든다. 아직 없으면 다음 갱신 때 채운다.
		const UQuitNameplateComponent* NameplateComponent = FindOrAddNameplate(Pawn);
		UQuitNameplateWidget* Nameplate = NameplateComponent ? NameplateComponent->GetNameplate() : nullptr;
		if (!Nameplate)
		{
			continue;
		}

		// 0.1초마다 넣지만, 명찰 위젯이 같은 값이면 다시 칠하지 않는다.
		// 이름 · 자리 색은 사원증 · 순위와 같은 규칙(먼저 들어온 순서 = 자리 번호)이라 모든 컴퓨터에서 똑같이 보인다.
		Nameplate->SetPlayerInfo(GetDisplayName(GameState, PlayerState), GetSeatColor(GetSeatNumber(GameState, PlayerState)));

		// 사직서는 GameState의 들고 있는 사람 기준 (순위 · 사직서 알림과 같은 값)
		Nameplate->SetHasLetter(Holder && PlayerState == Holder);

		// 스턴은 캐릭터가 복제해 주는 값 (잔소리 · 몸통 박치기 · 혈당)
		const AQUITCharacter* Character = Cast<AQUITCharacter>(Pawn);
		Nameplate->SetStunned(Character && Character->IsStunned());
	}
}

UQuitNameplateComponent* AQuitHUD::FindOrAddNameplate(APawn* Pawn) const
{
	// 캐릭터 BP에 명찰 컴포넌트를 붙여 뒀거나, 지난번에 붙였으면 그걸 쓴다.
	if (UQuitNameplateComponent* Existing = Pawn->FindComponentByClass<UQuitNameplateComponent>())
	{
		return Existing;
	}

	// 붙일 위젯(BP_QuitHUD의 Nameplate Widget Class)이 없거나 붙일 자리가 없으면 안 붙인다.
	USceneComponent* Root = Pawn->GetRootComponent();
	if (!Root || !NameplateWidgetClass)
	{
		return nullptr;
	}

	// 없으면 붙인다. 이 컴퓨터 화면에만 쓰는 컴포넌트라 네트워크로 복제하지 않는다. (컴퓨터마다 자기 HUD가 따로 붙임)
	// 화면 공간 · 크기 · 기준점(아래 가운데)은 명찰 컴포넌트 생성자가 정해 둔다. 여기서는 위젯 · 높이만 넣는다.
	UQuitNameplateComponent* Nameplate = NewObject<UQuitNameplateComponent>(Pawn);
	Nameplate->SetWidgetClass(NameplateWidgetClass);
	Nameplate->SetupAttachment(Root);
	Nameplate->SetRelativeLocation(FVector(0.f, 0.f, NameplateHeight));

	// 게임 중에 만든 컴포넌트는 등록해야 동작한다. 등록하면 바로 시작(BeginPlay)하면서 명찰 위젯을 만든다.
	Nameplate->RegisterComponent();
	return Nameplate;
}

void AQuitHUD::RefreshMissionMarkers()
{
	// BP_QuitHUD에 화살표 위젯을 안 넣었으면 화살표는 쓰지 않는다.
	UWorld* World = GetWorld();
	if (!World || !HUDWidget || !MissionMarkerWidgetClass)
	{
		return;
	}

	// 로비 · 결과 화면이 떠 있는 동안은 전부 숨긴다. (화면 공간 위젯이라 창 뒤로 비쳐 보일 수 있다)
	const bool bHideAll = HUDWidget->IsLobbyShown() || HUDWidget->IsResultShown();

	for (TActorIterator<AMissionActor> It(World); It; ++It)
	{
		AMissionActor* Mission = *It;
		if (!IsValid(Mission))
		{
			continue;
		}

		UQuitMissionMarkerComponent* Marker = FindOrAddMarker(Mission, MissionMarkerWidgetClass, MissionMarkerShowDistance, MissionMarkerHideDistance);
		if (!Marker)
		{
			continue;
		}

		// 자리는 매번 다시 잰다. 미션에 붙은 소품이 숨거나 나타나도 맞는 높이에 오게
		Marker->SetWorldLocation(GetMarkerLocation(Mission, MissionMarkerGap, MissionMarkerFallbackHeight));

		// 포스트잇에 나오는 미션만: 이름이 있고, 숨긴 번호가 아니고, 내가 있는 층 (층을 모르는 맵이면 층은 안 본다)
		const bool bListed = !Mission->missionName.IsEmpty()
			&& !TodoHiddenMissionNumbers.Contains(GetMissionNumber(Mission))
			&& (LastMyFloor == INDEX_NONE || GetFloorAt(Mission->GetActorLocation()) == LastMyFloor);

		// 지금 하러 갈 수 있는 미션만: 끝내서 쿨타임 중이거나, 누가(나 포함) 하는 중이면 숨긴다.
		const bool bAvailable = !Mission->isOnCooldown && !Mission->isMissionStarted;

		// 바라봐서 외곽선이 켜진 미션은 외곽선 · E 안내가 대신 알려 주니까 화살표를 숨긴다. (화살표가 물건 앞을 가리지 않게)
		const bool bAimed = OutlinedMission.Get() == Mission;

		Marker->SetMarkerWanted(!bHideAll && bListed && bAvailable && !bAimed);
	}
}

void AQuitHUD::RefreshItemMarkers()
{
	// BP_QuitHUD에 아이템 화살표 위젯을 안 넣었으면 아이템 화살표는 쓰지 않는다.
	UWorld* World = GetWorld();
	if (!World || !HUDWidget || !ItemMarkerWidgetClass)
	{
		return;
	}

	// 로비 · 결과 화면이 떠 있는 동안은 전부 숨긴다. (미션 화살표와 같은 이유)
	const bool bHideAll = HUDWidget->IsLobbyShown() || HUDWidget->IsResultShown();

	// 맵에 놓인 아이템을 매번 다시 돈다. 아이템은 주우면 액터가 없어지고 다시 나올 때 새 액터가 생겨서,
	// "추가되는 순간"을 따로 잡지 않아도 다음 0.1초에 새 아이템에도 화살표가 붙는다. 주운 아이템의 화살표는 액터와 같이 없어진다.
	for (TActorIterator<AItemPickup> It(World); It; ++It)
	{
		AItemPickup* Item = *It;
		if (!IsValid(Item))
		{
			continue;
		}

		// 아이템 데이터가 아직 안 왔으면(다시 나온 아이템은 데이터가 조금 늦게 복제됨) 다음에 본다.
		// 사직서(특수 아이템)는 빼고 화살표도 붙이지 않는다. 위치는 사직서 알림 · 로그가 따로 알려 주고, 서로 뺏는 물건이라 화살표까지 띄우면 너무 쉬워진다.
		const UItemDefinition* Definition = Item->GetItemDefinition();
		if (!Definition || Definition->GetCategory() == EItemCategory::Special)
		{
			continue;
		}

		UQuitMissionMarkerComponent* Marker = FindOrAddMarker(Item, ItemMarkerWidgetClass, ItemMarkerShowDistance, ItemMarkerHideDistance);
		if (!Marker)
		{
			continue;
		}

		// 자리는 매번 다시 잰다. 아이템 메시는 게임 중에 불러와서(처음엔 안 보임) 불러온 뒤에 메시 위로 옮겨 가야 한다.
		Marker->SetWorldLocation(GetMarkerLocation(Item, ItemMarkerGap, ItemMarkerFallbackHeight));

		// 띄울 아이템: 맵에 보이고(숨긴 액터는 아직 못 줍는 것), 내가 있는 층 (층을 모르는 맵이면 층은 안 본다)
		const bool bVisible = !Item->IsHidden();
		const bool bOnMyFloor = (LastMyFloor == INDEX_NONE || GetFloorAt(Item->GetActorLocation()) == LastMyFloor);

		// 바라봐서 외곽선이 켜진 아이템은 외곽선이 대신 알려 주니까 화살표를 숨긴다. (화살표가 물건을 가리지 않게)
		const bool bAimed = OutlinedPickup.Get() == Item;

		Marker->SetMarkerWanted(!bHideAll && bVisible && bOnMyFloor && !bAimed);
	}
}

UQuitMissionMarkerComponent* AQuitHUD::FindOrAddMarker(AActor* Target, TSubclassOf<UQuitMissionMarkerWidget> WidgetClass, float ShowDistance, float HideDistance) const
{
	// 지난번에 붙였으면 그걸 쓴다.
	if (UQuitMissionMarkerComponent* Existing = Target->FindComponentByClass<UQuitMissionMarkerComponent>())
	{
		return Existing;
	}

	USceneComponent* Root = Target->GetRootComponent();
	if (!Root || !WidgetClass)
	{
		return nullptr;
	}

	// 명찰과 같은 방법: 이 컴퓨터 화면에만 쓰는 컴포넌트라 복제하지 않고, 미션 · 아이템 BP(다른 파트)도 안 고친다.
	// 화면 공간 · 크기 · 기준점(아래 가운데)은 화살표 컴포넌트 생성자가 정해 둔다. 여기서는 위젯 · 거리만 넣고, 자리는 부르는 쪽이 매번 넣는다.
	UQuitMissionMarkerComponent* Marker = NewObject<UQuitMissionMarkerComponent>(Target);
	Marker->SetWidgetClass(WidgetClass);
	Marker->SetFadeDistances(ShowDistance, HideDistance);
	Marker->SetupAttachment(Root);

	// 게임 중에 만든 컴포넌트는 등록해야 동작한다. 등록하면 바로 시작(BeginPlay)하면서 화살표 위젯을 만든다.
	Marker->RegisterComponent();
	return Marker;
}

FVector AQuitHUD::GetMarkerLocation(AActor* Target, float Gap, float FallbackHeight) const
{
	// Target + 붙어 있는 액터(소품)의 메시. 외곽선이 그려지는 메시와 같은 범위다. (SetOutline 참고)
	// 미션 범위(구)는 메시가 아니라서 안 들어간다. 위젯 컴포넌트(명찰 · 화살표)는 메시 종류라서 빼고 잰다.
	TArray<AActor*> Actors;
	Target->GetAttachedActors(Actors, true, true);
	Actors.Add(Target);

	FBox Box(ForceInit);
	for (AActor* Each : Actors)
	{
		if (!IsValid(Each) || Each->IsHidden())
		{
			continue;
		}

		TArray<UMeshComponent*> Meshes;
		Each->GetComponents<UMeshComponent>(Meshes);
		for (const UMeshComponent* Mesh : Meshes)
		{
			if (Mesh && Mesh->IsRegistered() && Mesh->IsVisible() && !Mesh->IsA<UWidgetComponent>())
			{
				Box += Mesh->Bounds.GetBox();
			}
		}
	}

	// 보이는 메시가 없으면(범위만 있는 미션, 메시를 아직 불러오는 아이템) 액터 위치에서 정해 둔 높이만큼 위
	if (!Box.IsValid)
	{
		return Target->GetActorLocation() + FVector(0.f, 0.f, FallbackHeight);
	}

	// 상자 위쪽 가운데에서 조금 더 위. 화살표 끝이 여기에 온다.
	const FVector Center = Box.GetCenter();
	return FVector(Center.X, Center.Y, Box.Max.Z + Gap);
}

void AQuitHUD::RefreshInventory(const AQTPlayerState* MyPlayerState)
{
	// 아이템 칸은 서버가 바꾸고 클라이언트로 복제된다. (줍기 · Q 사용 · G 버리기)
	// 바뀌었다는 이벤트가 따로 없어서 다른 값들처럼 0.1초마다 읽고, 바뀐 칸만 다시 채운다.
	// 빈 칸이 채워졌거나 다른 아이템으로 바뀌었으면 = 주웠음. 다 쓰거나 버려서 빈 칸이 되면 소리를 안 낸다.
	// 두 칸이 한 번에 바뀌어도 소리는 한 번만
	bool bPickedUp = false;

	const UItemDefinition* GeneralItem = MyPlayerState->get_general_item();
	if (GeneralItem != LastGeneralItem.Get())
	{
		bPickedUp |= (GeneralItem != nullptr);
		LastGeneralItem = GeneralItem;
		FillInventorySlot(0, GeneralItem, false);
	}

	const UItemDefinition* MissionItem = MyPlayerState->get_mission_item();
	if (MissionItem != LastMissionItem.Get())
	{
		bPickedUp |= (MissionItem != nullptr);
		LastMissionItem = MissionItem;
		FillInventorySlot(1, MissionItem, true);
	}

	if (bPickedUp)
	{
		PlayFeedbackSound(ItemPickupSound);
	}
}

void AQuitHUD::FillInventorySlot(int32 SlotIndex, const UItemDefinition* Item, bool bIsMissionItem)
{
	// 아이템을 다 썼거나 버렸으면 칸을 비운다.
	if (!Item)
	{
		HUDWidget->ClearInventorySlot(SlotIndex);
		return;
	}

	// Icon은 Soft 참조라서 아직 메모리에 안 올라왔을 수 있다. 그러면 여기서 바로 불러온다.
	// 128px 그림 한 장이라 기다림이 거의 없고, 아이템이 바뀔 때만 불려서 매번 불러오지 않는다.
	UTexture2D* Icon = Item->Icon.LoadSynchronous();
	if (!Icon)
	{
		// DA에 아이콘을 안 넣었으면 대신 그림을 보여 준다. 칸에 None을 넣으면 빈 칸이 돼서 들고 있는지 모르게 된다.
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: %s has no Icon. Showing MissingItemIcon instead."), *Item->GetName());
		Icon = MissingItemIcon;
	}

	HUDWidget->SetInventorySlot(SlotIndex, Icon, Item->DisplayName, bIsMissionItem);
}

void AQuitHUD::RefreshTodoList(const AQTPlayerState* MyPlayerState)
{
	UWorld* World = GetWorld();
	const APlayerController* PC = GetOwningPlayerController();

	// 내가 몇 층인지 모르면(층 위치 FloorCenters가 비어 있는 맵) 넘어간다. 그때 포스트잇은 테스트 키에 맡긴다.
	if (!World || !PC || LastMyFloor == INDEX_NONE)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	TArray<FQuitTodoEntry> Entries;

	for (TActorIterator<AMissionActor> It(World); It; ++It)
	{
		AMissionActor* Mission = *It;
		if (!IsValid(Mission))
		{
			continue;
		}

		// 쿨타임이 막 켜졌으면 다시 열리는 시각을 적어 둔다. 다른 층 미션도 본다. (그 층에 갔을 때 남은 시간이 맞게)
		const TWeakObjectPtr<AMissionActor> Key(Mission);
		if (Mission->isOnCooldown)
		{
			if (!MissionsOnCooldown.Contains(Key))
			{
				MissionsOnCooldown.Add(Key);

				// 처음 한 번 다 읽기 전(접속 직후)에 이미 쿨타임이면 언제 시작했는지 몰라서 시각을 안 적는다.
				if (bSnapshotReady)
				{
					MissionReopenAt.Add(Key, Now + Mission->cooldownTime);
				}
			}
		}
		else
		{
			MissionsOnCooldown.Remove(Key);
			MissionReopenAt.Remove(Key);
		}

		// 내가 있는 층의 미션만. 설정이 안 된 미션(이름 없음)과 TodoHiddenMissionNumbers에 넣은 번호는 뺀다.
		const int32 Number = GetMissionNumber(Mission);
		if (GetFloorAt(Mission->GetActorLocation()) != LastMyFloor
			|| TodoHiddenMissionNumbers.Contains(Number)
			|| Mission->missionName.IsEmpty())
		{
			continue;
		}

		FQuitTodoEntry Entry;
		Entry.Number = Number;
		Entry.Title = Mission->missionName;
		Entry.Score = Mission->rewardScore;

		if (Mission->isOnCooldown)
		{
			// 완료: 줄을 긋고 "0:40 뒤 다시 열림". 시각을 모르면 0 → 카운트다운 없이 완료로만 보인다.
			Entry.State = EQuitTodoState::Done;
			if (const double* ReopenAt = MissionReopenAt.Find(Key))
			{
				Entry.ReopenSeconds = static_cast<float>(FMath::Max(0.0, *ReopenAt - Now));
			}
		}
		else if (Mission->bRequiresItem && MyPlayerState && MyPlayerState->has_mission_item(Mission->requiredItemId))
		{
			// 지금 가능: 필요한 아이템을 들고 있다. (미션 쪽 아이템 검사와 같은 함수)
			Entry.State = EQuitTodoState::Ready;
			Entry.SubText = FText::FromString(TEXT("필요한 아이템을 들고 있어요"));
		}
		else
		{
			Entry.State = EQuitTodoState::Open;
			if (Mission->isMissionStarted && Mission->GetOwner() != PC)
			{
				Entry.SubText = FText::FromString(TEXT("다른 사람이 하는 중"));
			}
			else if (Mission->bRequiresItem)
			{
				Entry.SubText = FText::FromString(TEXT("아이템이 있어야 해요"));
			}
		}

		// 같은 번호가 이미 있으면(한 층에 여러 개 놓인 업무전화 · 엘리베이터 미션) 더 나은 줄 하나만 남긴다.
		FQuitTodoEntry* Existing = (Entry.Number > 0)
			? Entries.FindByPredicate([&Entry](const FQuitTodoEntry& Other) { return Other.Number == Entry.Number; })
			: nullptr;
		if (!Existing)
		{
			Entries.Add(Entry);
		}
		else if (IsBetterTodoEntry(Entry, *Existing))
		{
			*Existing = Entry;
		}
	}

	// 번호 순 (7. 8. 9. ...)
	Entries.Sort([](const FQuitTodoEntry& A, const FQuitTodoEntry& B) { return A.Number < B.Number; });

	// 층이 바뀌었거나 목록이 바뀌었을 때만 다시 그린다. (0.1초마다 다시 그리면 줄이 계속 새로 만들어진다)
	if (LastMyFloor != LastTodoFloor || !IsSameTodoList(Entries, LastTodoEntries))
	{
		LastTodoFloor = LastMyFloor;
		LastTodoEntries = Entries;
		HUDWidget->SetTodoList(LastMyFloor, Entries);
	}
}

int32 AQuitHUD::GetMissionNumber(const AMissionActor* Mission)
{
	if (!Mission)
	{
		return 0;
	}

	// 미션 데이터 행 이름에서 숫자만 뽑는다. "M007" → "007" → 7
	FString Digits;
	for (const TCHAR Char : Mission->missionDataRow.RowName.ToString())
	{
		if (FChar::IsDigit(Char))
		{
			Digits.AppendChar(Char);
		}
	}
	return Digits.IsEmpty() ? 0 : FCString::Atoi(*Digits);
}

bool AQuitHUD::IsSameTodoList(const TArray<FQuitTodoEntry>& A, const TArray<FQuitTodoEntry>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}

	for (int32 Index = 0; Index < A.Num(); ++Index)
	{
		const FQuitTodoEntry& X = A[Index];
		const FQuitTodoEntry& Y = B[Index];
		if (X.Number != Y.Number || !X.Title.EqualTo(Y.Title) || X.Score != Y.Score || X.State != Y.State
			|| !X.SubText.EqualTo(Y.SubText))
		{
			return false;
		}
	}
	return true;
}

void AQuitHUD::AddGameLog(EQuitLogType Type, const FText& PlayerName, const FText& Message)
{
	if (bSnapshotReady && HUDWidget)
	{
		HUDWidget->AddLog(Type, PlayerName, Message);
	}
}

void AQuitHUD::RefreshInteractOutline()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !InteractOutlineMaterial)
	{
		return;
	}

	AActor* NewMission = nullptr;
	AActor* NewPickup = nullptr;

	// 결과 화면 · 메신저 창이 떠 있는 동안은 키보드가 UI로만 가서 E가 안 먹는다. → 외곽선도 끈다.
	const APawn* MyPawn = PC->GetPawn();
	const bool bUIOnly = HUDWidget && (HUDWidget->IsResultShown() || HUDWidget->IsMessengerOpen() || HUDWidget->IsLobbyShown());
	if (MyPawn && !bUIOnly)
	{
		const FRotator ControlRotation = PC->GetControlRotation();

		// 미션: E를 누르면 실행될 미션. 지금 시작할 수 없는 미션(쿨타임 · 다른 사람이 하는 중)이면 E가 소용없으니 외곽선을 안 켠다.
		// 내가 하는 중인 미션(꾹 누르기 · 연타)은 계속 켜 둔다. (미션 주인 = 시작한 사람의 플레이어 컨트롤러)
		AMissionActor* Mission = FindAimedMission(MyPawn, ControlRotation);
		if (Mission && !Mission->isOnCooldown && (!Mission->isMissionStarted || Mission->GetOwner() == PC))
		{
			NewMission = Mission;
		}

		// 아이템 · 사직서: 화면 가운데에서 E로 주울 것. 선은 카메라 위치에서 쏜다.
		FVector ViewLocation;
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		NewPickup = FindAimedPickup(MyPawn, ViewLocation, ControlRotation);
	}

	// 바뀐 것만 끄고 켠다. (같은 물건이면 그대로)
	if (OutlinedMission.Get() != NewMission)
	{
		SetOutline(OutlinedMission.Get(), false);
		SetOutline(NewMission, true);
		OutlinedMission = NewMission;
	}
	if (OutlinedPickup.Get() != NewPickup)
	{
		SetOutline(OutlinedPickup.Get(), false);
		SetOutline(NewPickup, true);
		OutlinedPickup = NewPickup;
	}
}

AMissionActor* AQuitHUD::FindAimedMission(const APawn* MyPawn, const FRotator& ControlRotation) const
{
	// 미션 쪽 E 판정(AMissionActor::onInteractPressed)과 같은 규칙. 미션 쪽 규칙이 바뀌면 여기도 같이 바꾼다.
	// 1. 미션 범위(구) 안에 있는 미션만
	// 2. 바라보는 방향(수평)과 미션 방향이 OutlineMissionLookDot 이상 맞는 것만
	// 3. 그중 방향이 가장 잘 맞는 것. 거의 같으면 더 가까운 것
	UWorld* World = GetWorld();
	const FVector LookDirection = ControlRotation.Vector().GetSafeNormal2D();
	if (!World || !MyPawn || LookDirection.IsNearlyZero())
	{
		return nullptr;
	}

	AMissionActor* Best = nullptr;
	float BestDot = -1.f;
	float BestDistanceSquared = 0.f;

	for (TActorIterator<AMissionActor> It(World); It; ++It)
	{
		AMissionActor* Candidate = *It;
		if (!IsValid(Candidate) || !IsValid(Candidate->interactionSphere))
		{
			continue;
		}

		// 범위 밖이면 E가 안 먹는다.
		if (!Candidate->interactionSphere->IsOverlappingActor(MyPawn))
		{
			continue;
		}

		const FVector ToMission = Candidate->GetActorLocation() - MyPawn->GetActorLocation();
		const FVector MissionDirection = ToMission.GetSafeNormal2D();
		if (MissionDirection.IsNearlyZero())
		{
			continue;
		}

		// 바라보는 방향에서 벗어나면 제외
		const float Dot = FVector::DotProduct(LookDirection, MissionDirection);
		if (Dot < OutlineMissionLookDot)
		{
			continue;
		}

		const float DistanceSquared = ToMission.SizeSquared2D();
		if (!Best || Dot > BestDot + 0.001f || (FMath::IsNearlyEqual(Dot, BestDot, 0.001f) && DistanceSquared < BestDistanceSquared))
		{
			Best = Candidate;
			BestDot = Dot;
			BestDistanceSquared = DistanceSquared;
		}
	}
	return Best;
}

AActor* AQuitHUD::FindAimedPickup(const APawn* MyPawn, const FVector& ViewLocation, const FRotator& ControlRotation) const
{
	// 캐릭터 줍기 판정(AQUITCharacter::FindPickupTarget)과 같은 규칙. 캐릭터 쪽 규칙이 바뀌면 여기도 같이 바꾼다.
	// 카메라에서 화면 가운데로 OutlinePickupRange만큼 선을 쏴서, 벽에 막히기 전에 처음 닿는 아이템 · 사직서 하나
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const FVector End = ViewLocation + ControlRotation.Vector() * OutlinePickupRange;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(MyPawn);   // 내 몸은 무시
	Params.bTraceComplex = true;      // 충돌 모양이 없는 아이템 메시도 맞게 메시 모양 그대로 검사

	// Multi: 통과(Overlap) 충돌인 아이템도 결과에 들어온다. 벽(Block)에 닿으면 거기서 멈춘다. 결과는 가까운 순서
	TArray<FHitResult> Hits;
	World->LineTraceMultiByChannel(Hits, ViewLocation, End, ECC_Visibility, Params);

	const AQTGameState* GameState = World->GetGameState<AQTGameState>();
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor)
		{
			continue;
		}

		if (HitActor->ActorHasTag(TEXT("QTLetter")))
		{
			// 사직서는 바닥에 있을 때(처음 자리 · 떨어짐)만 주울 수 있다. 풀리기 전이거나 누가 들고 있으면 외곽선 없음
			// QT 게임 모드가 아닌 테스트 맵은 GameState가 없어서 그냥 켠다.
			const bool bOnFloor = !GameState
				|| GameState->get_letter_state() == EQTLetterState::AtSpawn
				|| GameState->get_letter_state() == EQTLetterState::Dropped;
			return bOnFloor ? HitActor : nullptr;
		}

		if (HitActor->IsA<AItemPickup>())
		{
			return HitActor;
		}
	}
	return nullptr;
}

void AQuitHUD::SetOutline(AActor* Actor, bool bOn)
{
	if (!IsValid(Actor))
	{
		return;
	}

	// 이 액터 + 여기에 붙어 있는 액터(미션 액터 밑에 붙인 소품 등)의 메시 전부
	// 미션 액터는 보이는 메시 없이 범위(구)만 있을 수 있어서, 소품을 미션 액터에 붙여 두면 그 소품에 선이 그려진다.
	TArray<AActor*> Actors;
	Actor->GetAttachedActors(Actors, true, true);
	Actors.Add(Actor);

	for (AActor* Each : Actors)
	{
		if (!IsValid(Each))
		{
			continue;
		}

		TArray<UMeshComponent*> Meshes;
		Each->GetComponents<UMeshComponent>(Meshes);
		for (UMeshComponent* Mesh : Meshes)
		{
			// Custom Depth에도 그리게 한다. 외곽선 머티리얼은 Custom Depth에 그려진 모양의 둘레에 선을 긋는다.
			// 그리기 설정이라 복제되지 않고 내 컴퓨터에서만 바뀐다.
			Mesh->SetRenderCustomDepth(bOn);
		}
	}
}

int32 AQuitHUD::GetFloorAt(const FVector& Location) const
{
	// 층 가운데 점 중 가장 가까운 점 (X · Y만 보고 높이는 무시)
	int32 BestFloor = INDEX_NONE;
	double BestDistance = TNumericLimits<double>::Max();

	for (int32 Floor = 0; Floor < FloorCenters.Num(); ++Floor)
	{
		const double Distance = FVector::DistSquared2D(Location, FloorCenters[Floor]);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			BestFloor = Floor;
		}
	}
	return BestFloor;
}

int32 AQuitHUD::GetPlayerFloor(const APlayerState* PlayerState) const
{
	const APawn* Pawn = PlayerState ? PlayerState->GetPawn() : nullptr;
	return Pawn ? GetFloorAt(Pawn->GetActorLocation()) : INDEX_NONE;
}

FLinearColor AQuitHUD::GetSeatColor(int32 SeatNumber) const
{
	return SeatColors.IsValidIndex(SeatNumber - 1) ? SeatColors[SeatNumber - 1] : FLinearColor::White;
}

int32 AQuitHUD::GetSeatNumber(const AQTGameState* GameState, const APlayerState* PlayerState)
{
	if (!GameState || !PlayerState)
	{
		return 0;
	}

	// 나보다 먼저 들어온 사람(PlayerId가 더 작은 사람) 수 + 1
	// PlayerArray 순서는 컴퓨터마다 다를 수 있지만, PlayerId는 서버가 정해서 복제하니까 어디서나 같다.
	int32 Seat = 1;
	for (const APlayerState* Other : GameState->PlayerArray)
	{
		if (Other && Other != PlayerState && Other->GetPlayerId() < PlayerState->GetPlayerId())
		{
			++Seat;
		}
	}
	return Seat;
}

FText AQuitHUD::GetDisplayName(const AQTGameState* GameState, const APlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return FText::GetEmpty();
	}

	const FString Name = PlayerState->GetPlayerName();
	if (!Name.IsEmpty())
	{
		return FText::FromString(Name);
	}

	// 이름이 아직 복제되지 않았으면 자리 번호로
	return FText::FromString(FString::Printf(TEXT("회사원 %d"), GetSeatNumber(GameState, PlayerState)));
}

const APlayerState* AQuitHUD::FindPlayerStateById(const AQTGameState* GameState, int32 PlayerId)
{
	if (!GameState)
	{
		return nullptr;
	}

	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (PlayerState && PlayerState->GetPlayerId() == PlayerId)
		{
			return PlayerState;
		}
	}
	return nullptr;
}

bool AQuitHUD::IsSameRanking(const TArray<FQuitRankingEntry>& A, const TArray<FQuitRankingEntry>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}

	for (int32 Index = 0; Index < A.Num(); ++Index)
	{
		const FQuitRankingEntry& X = A[Index];
		const FQuitRankingEntry& Y = B[Index];
		if (!X.PlayerName.EqualTo(Y.PlayerName) || X.Anger != Y.Anger || !X.SeatColor.Equals(Y.SeatColor)
			|| X.bIsMe != Y.bIsMe || X.bHasLetter != Y.bHasLetter || X.bIsStunned != Y.bIsStunned)
		{
			return false;
		}
	}
	return true;
}
