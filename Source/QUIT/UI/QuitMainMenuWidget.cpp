// QuitMainMenuWidget.cpp
#include "UI/QuitMainMenuWidget.h"
#include "UI/QuitNicknameSubsystem.h"        // 맵이 바뀌어도 닉네임이 남게
#include "FrameWork/QTGameInstance.h"         // 성은님 GameInstance 닉네임도 같은 값으로 맞추려고 (성은님 파트)

#include "Engine/World.h"

#include "Engine/GameInstance.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"

// 이 파일 안에서만 쓰는 값
namespace
{
	// 저장 위치: GameUserSettings.ini의 [QuitMainMenu]
	const TCHAR* MainMenuConfigSection = TEXT("QuitMainMenu");

	// 주소에 넣으면 뜻이 바뀌는 글자. (? = 는 주소 옵션을 나누는 글자, / : # 등도 주소에서 특별한 뜻이 있음)
	// 띄어쓰기는 HasForbiddenChar가 따로 막는다.
	const TCHAR* MainMenuNicknameForbidden = TEXT("?=&/\\:#%\"'<>|");

	// IP는 포트를 붙일 수 있어서(192.168.0.12:7777) ':'는 허용한다.
	const TCHAR* MainMenuIpForbidden = TEXT("?=&/\\#%\"'<>|");
}

void UQuitMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 16:10처럼 폭이 좁은 화면에서 양옆이 잘리지 않게 1920 × 1080 화면을 맞춰 줄인다.
	bFitDesignBox = true;

	// 버튼이 눌리면 Handle…Clicked가 불리게 연결한다.
	if (HostButton)
	{
		HostButton->OnClicked.AddDynamic(this, &UQuitMainMenuWidget::HandleHostClicked);
	}
	if (JoinButton)
	{
		JoinButton->OnClicked.AddDynamic(this, &UQuitMainMenuWidget::HandleJoinClicked);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddDynamic(this, &UQuitMainMenuWidget::HandleQuitClicked);
	}

	// 닉네임을 칠 때마다 글자 수를 보고, IP 칸에서 Enter를 치면 참가한다.
	if (NicknameBox)
	{
		NicknameBox->OnTextChanged.AddDynamic(this, &UQuitMainMenuWidget::HandleNicknameChanged);
	}
	if (IpBox)
	{
		IpBox->OnTextCommitted.AddDynamic(this, &UQuitMainMenuWidget::HandleIpCommitted);
	}
}

void UQuitMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	LoadLastInput();
	ShowMessage(FText::GetEmpty());

	// 실패 후 메뉴가 다시 생성되면 버튼을 다시 사용할 수 있다.
	if (HostButton)
	{
		HostButton->SetIsEnabled(true);
	}
	if (JoinButton)
	{
		JoinButton->SetIsEnabled(true);
	}

	// 화면이 켜질 때 부드럽게 밝아진다.
	PlayMotion(this, 0.4f, 0.f, 1.f, FVector2D::ZeroVector, 0.f);

	// 메뉴는 마우스로 고르고 키보드로 이름을 친다. → 커서를 보이고, 입력을 이 화면에만 보낸다. (뒤의 빈 맵은 조작할 게 없음)
	// 키보드는 닉네임 칸이 받는다. → 켜자마자 바로 이름을 칠 수 있다.
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(NicknameBox ? NicknameBox->TakeWidget() : TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(true);
	}

	// 메뉴 배경음: 2D 소리로 튼다. 이미 나오고 있으면(화면이 다시 붙은 경우) 그대로 둔다.
	// 따로 끄지 않아도 방 만들기 · 참가로 맵이 바뀌면 소리는 맵과 같이 정리된다. (bPersistAcrossLevelTransition = false)
	if (MenuMusic && !IsValid(MenuMusicComponent))
	{
		MenuMusicComponent = UGameplayStatics::SpawnSound2D(this, MenuMusic, 1.f, 1.f, 0.f, nullptr, false, true);
	}
}

void UQuitMainMenuWidget::HostGame()
{
	UWorld* World = GetWorld();
	UE_LOG(LogTemp, Log, TEXT("!! 메뉴 방 만들기 진입. Map: %s / NetMode: %d"),
		*GetNameSafe(World), World ? static_cast<int32>(World->GetNetMode()) : INDEX_NONE);

	const FString Nickname = GetValidNickname();
	if (Nickname.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 메뉴 방 만들기 중단: 닉네임이 유효하지 않습니다."));
		return;
	}

	if (GameLevel.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 메뉴 방 만들기 중단: WBP_MainMenu의 GameLevel이 비어 있습니다."));
		ShowMessage(FText::FromString(TEXT("열 게임 맵이 비어 있어요 (WBP_MainMenu의 Game Level)")));
		return;
	}

	UQTGameInstance* GameInstance = World ? World->GetGameInstance<UQTGameInstance>() : nullptr;
	if (!IsValid(GameInstance))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 메뉴 방 만들기 중단: QTGameInstance를 찾지 못했습니다."));
		ShowMessage(FText::FromString(TEXT("인스턴스를 찾지 못했습니다.")));
		return;
	}

	// 닉네임과 마지막 입력은 맵 이동 요청 전에 저장한다.
	const FString Ip = IpBox ? IpBox->GetText().ToString().TrimStartAndEnd() : FString();
	SaveLastInput(Nickname, Ip);
	RememberNickname(Nickname);
	ShowMessage(HostingMessage);

	// 진행 중 다른 이동 버튼을 누르지 못하게 한다. 최종 중복 방어는 GameInstance가 맡는다.
	if (HostButton)
	{
		HostButton->SetIsEnabled(false);
	}
	if (JoinButton)
	{
		JoinButton->SetIsEnabled(false);
	}

	UE_LOG(LogTemp, Log, TEXT("!! 메뉴 방 만들기 요청: QTGameInstance::host_room() / 이름: %s"), *Nickname);

	// 맵 이동은 host_room() 한 곳에서만 한다. 여기서 OpenLevel을 또 호출하지 않는다.
	if (!GameInstance->host_room())
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 메뉴 방 만들기 요청 거부: host_room()이 false를 반환했습니다."));

		if (HostButton)
		{
			HostButton->SetIsEnabled(true);
		}
		if (JoinButton)
		{
			JoinButton->SetIsEnabled(true);
		}

		ShowMessage(FText::FromString(TEXT("이미 방에 들어가는 중이거나 방을 만들 수 없습니다.")));
		return;
	}

	// host_room()의 true는 이동 요청을 시작했다는 뜻이지, 서버 생성 완료 확정은 아니다.
	// 이후 성공 여부는 방장 로그의 IpNetDriver listening on port 7777로 확인한다.
}

void UQuitMainMenuWidget::JoinGame()
{
	const FString Nickname = GetValidNickname();
	if (Nickname.IsEmpty())
	{
		return;
	}

	const FString Ip = IpBox ? IpBox->GetText().ToString().TrimStartAndEnd() : FString();
	if (Ip.IsEmpty())
	{
		ShowMessage(EmptyIpMessage);
		return;
	}
	if (HasForbiddenChar(Ip, MainMenuIpForbidden))
	{
		ShowMessage(BadIpMessage);
		return;
	}

	UQTGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance<UQTGameInstance>() : nullptr;
	if (!IsValid(GameInstance))
	{
		ShowMessage(FText::FromString(TEXT("인스턴스를 찾지 못했습니다.")));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("!! 메뉴 방 참가 진입. Map: %s / NetMode: %d / 주소: %s"),
		*GetNameSafe(GetWorld()), GetWorld() ? static_cast<int32>(GetWorld()->GetNetMode()) : INDEX_NONE, *Ip);

	GameInstance->set_nickname(Nickname);

	// 이 함수 안에서 IP 검사와 ClientTravel을 한 번만 수행한다.
	if (!GameInstance->join_room_by_ip(Ip))
	{
		UE_LOG(LogTemp, Warning, TEXT("!! 메뉴 방 참가 요청 거부: join_room_by_ip()가 false를 반환했습니다."));
		ShowMessage(FText::FromString(TEXT("IP 형식이 올바르지 않거나 이미 방에 들어가는 중입니다.")));
		return;
	}

	SaveLastInput(Nickname, Ip);
	RememberNickname(Nickname);
	ShowMessage(FText::Format(JoiningMessage, FText::FromString(Ip)));

	// 접속 대기 중 방 만들기와 참가를 모두 막는다.
	if (HostButton)
	{
		HostButton->SetIsEnabled(false);
	}
	if (JoinButton)
	{
		JoinButton->SetIsEnabled(false);
	}

	UE_LOG(LogTemp, Log, TEXT("!! 메뉴 방 참가 이동 요청 완료: %s / 실제 접속 성공은 아직 확인 전"), *Ip);
}

void UQuitMainMenuWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UQuitMainMenuWidget::HandleHostClicked()
{
	HostGame();
}

void UQuitMainMenuWidget::HandleJoinClicked()
{
	JoinGame();
}

void UQuitMainMenuWidget::HandleQuitClicked()
{
	QuitGame();
}

void UQuitMainMenuWidget::HandleNicknameChanged(const FText& Text)
{
	// 글자 수를 넘으면 바로 알려 준다. 줄이면 안내가 사라진다.
	if (Text.ToString().TrimStartAndEnd().Len() > MaxNicknameLength)
	{
		ShowMessage(FText::Format(TooLongMessage, MaxNicknameLength));
	}
	else
	{
		ShowMessage(FText::GetEmpty());
	}
}

void UQuitMainMenuWidget::HandleIpCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	// 칸을 클릭해서 빠져나간 것 말고, Enter를 쳤을 때만 참가한다.
	if (CommitMethod == ETextCommit::OnEnter)
	{
		JoinGame();
	}
}

FString UQuitMainMenuWidget::GetValidNickname()
{
	// 앞뒤 띄어쓰기는 지우고 본다.
	const FString Nickname = NicknameBox ? NicknameBox->GetText().ToString().TrimStartAndEnd() : FString();

	if (Nickname.IsEmpty())
	{
		ShowMessage(EmptyNicknameMessage);
		return FString();
	}
	if (Nickname.Len() > MaxNicknameLength)
	{
		ShowMessage(FText::Format(TooLongMessage, MaxNicknameLength));
		return FString();
	}
	if (HasForbiddenChar(Nickname, MainMenuNicknameForbidden))
	{
		ShowMessage(BadNicknameMessage);
		return FString();
	}
	return Nickname;
}

void UQuitMainMenuWidget::RememberNickname(const FString& Nickname) const
{
	// 메뉴 위젯은 맵이 바뀌면 사라지지만 GameInstance는 남는다. 그래서 GameInstance에 붙은 서브시스템에 넣어 둔다.
	// 맵이 열리면 HUD 매니저(AQuitHUD)가 꺼내서 서버에 이름을 바꿔 달라고 한다.
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UQuitNicknameSubsystem* NicknameSubsystem = GameInstance->GetSubsystem<UQuitNicknameSubsystem>())
		{
			NicknameSubsystem->SetNickname(Nickname);
		}
	}

	// 성은님 GameInstance에도 같은 닉네임을 넣는다. 방장은 GameMode가, 참가자는 PlayerState가 이 값을 서버에 보낸다.
	// 안 넣으면 GameInstance가 시작할 때 만든 랜덤 닉네임이 가서, 순서에 따라 메뉴에서 쓴 이름이 덮인다.
	// (메뉴 맵에는 QT 게임 상태가 없어서 저장만 된다. 성은님 쪽 주석에도 메뉴에서 이걸 부르면 된다고 되어 있다)
	if (UQTGameInstance* QTGameInstance = GetGameInstance<UQTGameInstance>())
	{
		QTGameInstance->set_nickname(Nickname);
	}
}

bool UQuitMainMenuWidget::HasForbiddenChar(const FString& Text, const TCHAR* Forbidden)
{
	for (const TCHAR Char : Text)
	{
		// 띄어쓰기(가운데 띄어쓰기 포함)는 주소를 끊어서 안 된다.
		if (FChar::IsWhitespace(Char))
		{
			return true;
		}
		for (const TCHAR* Bad = Forbidden; *Bad; ++Bad)
		{
			if (Char == *Bad)
			{
				return true;
			}
		}
	}
	return false;
}

void UQuitMainMenuWidget::ShowMessage(const FText& Message)
{
	if (!MessageText)
	{
		return;
	}

	MessageText->SetText(Message);
	// 비었을 때 Collapsed로 하면 카드 높이가 바뀌어서 버튼이 움직인다. Hidden은 자리는 남기고 안 보이게만 한다.
	MessageText->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
}

void UQuitMainMenuWidget::SaveLastInput(const FString& Nickname, const FString& Ip) const
{
	if (!GConfig)
	{
		return;
	}

	GConfig->SetString(MainMenuConfigSection, TEXT("Nickname"), *Nickname, GGameUserSettingsIni);
	GConfig->SetString(MainMenuConfigSection, TEXT("ServerIp"), *Ip, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);   // 바로 파일에 쓴다. (맵을 옮기거나 게임이 꺼져도 남게)
}

void UQuitMainMenuWidget::LoadLastInput()
{
	if (!GConfig)
	{
		return;
	}

	FString Nickname;
	if (NicknameBox && GConfig->GetString(MainMenuConfigSection, TEXT("Nickname"), Nickname, GGameUserSettingsIni))
	{
		NicknameBox->SetText(FText::FromString(Nickname));
	}

	FString Ip;
	if (IpBox && GConfig->GetString(MainMenuConfigSection, TEXT("ServerIp"), Ip, GGameUserSettingsIni))
	{
		IpBox->SetText(FText::FromString(Ip));
	}
}
