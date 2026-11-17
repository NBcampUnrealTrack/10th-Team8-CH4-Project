// QuitChatComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuitChatComponent.generated.h"

class AGameStateBase;
class APlayerController;

/**
 * 로비 채팅 (담당: UI 파트)
 * - 플레이어마다 PlayerState에 하나씩 붙는다. 방장 HUD가 서버에서 붙이면 모든 컴퓨터에 복제된다. → PlayerState 코드는 안 고친다.
 * - 보내기: 내 PlayerState에 붙은 이 컴포넌트 → 서버 (Server 함수)
 *     PlayerState는 내 플레이어 컨트롤러가 주인이라서, 손님 컴퓨터에서도 서버로 보낼 수 있다. (준비 버튼 server_set_ready와 같은 길)
 * - 받기: 서버가 다듬은 글을 모두에게 (NetMulticast 함수) → 컴퓨터마다 HUD가 로비 소식 칸에 한 줄 붙인다.
 *     PlayerState는 모든 컴퓨터에 항상 있어서 모두가 받는다. 보낸 사람 = 이 컴포넌트가 붙은 PlayerState
 * - 서버에서 글을 다듬는다: 줄바꿈 같은 제어 문자 빼기, 앞뒤 공백 자르기, 너무 긴 글 자르기, 너무 자주 보내면 버리기
 */
UCLASS(ClassGroup = (Quit))
class QUIT_API UQuitChatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 복제를 켜고 틱은 끈다. (보낼 때 · 받을 때만 일한다) */
	UQuitChatComponent();

	/** 채팅을 서버로 보낸다. 내 컴퓨터에서, 내 PlayerState에 붙은 것만 보낼 수 있다. (HUD가 부른다) */
	void SendChat(const FString& Message);

	/** 내 PlayerState에 붙은 채팅 컴포넌트. 아직 복제돼 오지 않았으면 nullptr (손님은 접속하고 잠깐 동안) */
	static UQuitChatComponent* FindLocal(const APlayerController* PlayerController);

	/** 서버에서만: 채팅 컴포넌트가 없는 PlayerState에 붙인다. 이미 붙은 사람은 건너뛴다. (방장 HUD가 0.1초마다 부른다)
	 *  InMaxLength = 글자 수 제한, InMinInterval = 한 사람이 다시 보낼 수 있을 때까지(초) */
	static void EnsureForPlayers(const AGameStateBase* GameState, int32 InMaxLength, float InMinInterval);

private:
	/** 서버에서 실행: 글을 다듬어서 모두에게 보낸다. (손님 컴퓨터에서 부르면 서버로 건너간다) */
	UFUNCTION(Server, Reliable)
	void ServerSendChat(const FString& Message);

	/** 모든 컴퓨터에서 실행 (방장 포함): 그 컴퓨터의 HUD에 채팅 한 줄을 붙인다. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastReceiveChat(const FString& Message);

	/** 서버에서 쓰는 글자 수 제한 · 다시 보낼 수 있는 간격(초). 붙일 때 방장 HUD 값(BP_QuitHUD)으로 정한다. */
	int32 MaxLength = 50;
	float MinInterval = 0.3f;

	/** 서버: 이 사람이 마지막으로 보낸 시각. 도배를 막는다. */
	double LastSendTime = -1000.0;
};
