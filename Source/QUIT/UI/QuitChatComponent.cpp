// QuitChatComponent.cpp
#include "UI/QuitChatComponent.h"
#include "UI/QuitHUD.h"                       // 받은 채팅을 내 HUD에 넘기려고 (AddLobbyChat)
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

UQuitChatComponent::UQuitChatComponent()
{
	// 매 프레임 할 일이 없다.
	PrimaryComponentTick.bCanEverTick = false;

	// 복제: 서버에서 PlayerState에 붙이면 손님 컴퓨터의 같은 PlayerState에도 생긴다.
	// 복제되는 컴포넌트여야 Server · NetMulticast 함수가 네트워크를 탄다.
	SetIsReplicatedByDefault(true);
}

void UQuitChatComponent::SendChat(const FString& Message)
{
	// 내 것만 보낸다. (내 컴퓨터의 플레이어 컨트롤러가 주인인 PlayerState)
	// 방장 컴퓨터에는 손님 몫 PlayerState도 있어서, 실수로 남의 것으로 보내지 않게 막는다.
	const APlayerState* PlayerState = GetOwner<APlayerState>();
	const APlayerController* PlayerController = PlayerState ? PlayerState->GetPlayerController() : nullptr;
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	const FString Trimmed = Message.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return;
	}

	// 서버가 한 번 더 다듬는다. (손님 컴퓨터에서 온 값은 그대로 믿지 않는다)
	ServerSendChat(Trimmed);
}

UQuitChatComponent* UQuitChatComponent::FindLocal(const APlayerController* PlayerController)
{
	const APlayerState* PlayerState = PlayerController ? PlayerController->GetPlayerState<APlayerState>() : nullptr;
	return PlayerState ? PlayerState->FindComponentByClass<UQuitChatComponent>() : nullptr;
}

void UQuitChatComponent::EnsureForPlayers(const AGameStateBase* GameState, int32 InMaxLength, float InMinInterval)
{
	// 붙이는 건 서버만 한다. 손님이 붙이면 자기 컴퓨터에만 생기고 서버와 이어지지 않는다.
	if (!GameState || !GameState->HasAuthority())
	{
		return;
	}

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (!PlayerState || PlayerState->IsABot() || PlayerState->FindComponentByClass<UQuitChatComponent>())
		{
			continue;
		}

		// 게임 중에 붙이는 컴포넌트: 만들고(NewObject) 등록하면(RegisterComponent) PlayerState와 같이 모두에게 복제된다.
		UQuitChatComponent* Chat = NewObject<UQuitChatComponent>(PlayerState);
		Chat->MaxLength = FMath::Max(1, InMaxLength);
		Chat->MinInterval = FMath::Max(0.f, InMinInterval);
		Chat->RegisterComponent();

		// PlayerState는 원래 1초에 한 번쯤만 복제된다. 바로 복제하게 해서 손님 채팅 칸이 빨리 켜지게 한다.
		PlayerState->ForceNetUpdate();
	}
}

void UQuitChatComponent::ServerSendChat_Implementation(const FString& Message)
{
	const UWorld* World = GetWorld();
	if (!World || !GetOwner<APlayerState>())
	{
		return;
	}

	// 도배 막기: 마지막으로 보낸 지 MinInterval초가 안 됐으면 버린다.
	const double Now = World->GetRealTimeSeconds();
	if (Now - LastSendTime < MinInterval)
	{
		return;
	}

	// 다듬기: 줄바꿈 · 탭 같은 제어 문자는 띄어쓰기로 바꾸고, MaxLength자까지만, 앞뒤 공백은 자른다.
	FString Clean;
	Clean.Reserve(FMath::Min(Message.Len(), MaxLength));
	for (const TCHAR Character : Message)
	{
		if (Clean.Len() >= MaxLength)
		{
			break;
		}
		Clean.AppendChar((Character < TEXT(' ') || Character == TEXT('\x7F')) ? TEXT(' ') : Character);
	}
	Clean.TrimStartAndEndInline();
	if (Clean.IsEmpty())
	{
		return;
	}

	LastSendTime = Now;
	MulticastReceiveChat(Clean);
}

void UQuitChatComponent::MulticastReceiveChat_Implementation(const FString& Message)
{
	UWorld* World = GetWorld();
	const APlayerState* Sender = GetOwner<APlayerState>();
	if (!World || !Sender)
	{
		return;
	}

	// 이 컴퓨터에서 직접 플레이하는 사람의 HUD에 붙인다.
	// 방장 컴퓨터에는 손님 몫 플레이어 컨트롤러도 있어서(HUD는 없음) 내 것(IsLocalController)만 고른다.
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PlayerController = It->Get();
		if (!PlayerController || !PlayerController->IsLocalController())
		{
			continue;
		}

		if (AQuitHUD* HUD = PlayerController->GetHUD<AQuitHUD>())
		{
			HUD->AddLobbyChat(Sender, Message);
		}
	}
}
