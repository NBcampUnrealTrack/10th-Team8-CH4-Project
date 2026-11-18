//MiccionActor.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Engine/DataTable.h"
#include "MissionActor.generated.h"

class APlayerState;
class USphereComponent;
class AQUITCharacter;
class UDataTable;
class UQuitHUDWidget;

/**미션 상호작용 유형*/
UENUM(BlueprintType)
enum class EMissionType : uint8
{
	Press,
	Hold,
	Mash,
	Special,//아이템 필요한 미션
	Messenger
};

UCLASS()
class QUIT_API AMissionActor : public AActor
{
	GENERATED_BODY()

public:
	//변수----------------------

	/**미션 이름*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	FText missionName;

	/**미션 완료 시 지급되는 점수*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	int32 rewardScore = 10;

	/** 미션이 시작되었는지 확인 */
	UPROPERTY(ReplicatedUsing = onRepMissionStarted, BlueprintReadOnly, Category = "Mission")
	bool isMissionStarted = false;

	/**쿨타임 중인지 확인하는 변수. 거짓은 쿨타임이 끝났음을 의미*/
	UPROPERTY(ReplicatedUsing = onRepCooldown,
		BlueprintReadOnly, Category = "Mission")
	bool isOnCooldown = false;

	/**쿨타임 대기 시간(초)*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	float cooldownTime = 40.0f;

	/**쿨타임 타이머 핸들*/
	FTimerHandle cooldownTimerHandle;

	/**미션 상호작용 유형*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	EMissionType missionType = EMissionType::Press;

	/**현재 미션 수행 중인 플레이어*/
	TWeakObjectPtr<APlayerState> currentMissionPlayer;

	/** hold 미션 타이머*/
	FTimerHandle holdTimerHandle;

	/**hold 미션 완료까지 필요한 시간(초)*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	float holdDuration = 3.0f;

	/** Hold 미션이 서버에서 시작된 시각 */
	UPROPERTY(Replicated)
	float holdStartServerTime = 0.0f;

	/** 로컬 Hold 진행도 UI 갱신 타이머 */
	FTimerHandle holdUIUpdateTimerHandle;

	/**Mash 미션 완료에 필요한 연타 횟수(초)*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	int32 mashRequiredCount = 10;

	/**Mash 미션 누적 입력 횟수*/
	UPROPERTY(ReplicatedUsing = onRepMashPressCount,
		BlueprintReadOnly, Category = "Mission")
	int32 mashPressCount = 0;

	/** mash 미션 감소 시작까지 기다리는 시간*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	float mashDecayDelay = 1.0f;

	/** mash 미션 진행도 감소 간격*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission")
	float mashDecayInterval = 0.5f;

	/**mash 미션 진행도 감소 타이머*/
	FTimerHandle mashDecayTimerHandle;

	/** 사용할 미션 데이터 테이블과 행 지정 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Data")
	FDataTableRowHandle missionDataRow;

	/** 메신저 미션의 대사 및 답장 데이터테이블 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Messenger")
	TObjectPtr<UDataTable> messengerDataTable = nullptr;

	/**미션 수행에 아이템 필요한지 여부*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission|Item")
	bool bRequiresItem = false;

	/** 미션 수행에 필요한 아이템 ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Mission|Item")
	FName requiredItemId = NAME_None;

	/**플레이어가 미션에 상호작용할 수 있는 범위*/
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mission|Interaction")
	TObjectPtr<USphereComponent> interactionSphere;

	/** 메신저에서 현재 진행할 대화 단계 (0부터 시작) */
	int32 messengerStepIndex = 0;

	/** 현재 로컬 화면에 아이템 잠금 안내가 표시 중인지 기록 */
	bool bLockedPromptVisible = false;

	/** 서버 기준 쿨타임 종료 시각 */
	UPROPERTY(Replicated)
	float cooldownEndServerTime = 0.0f;

	/** 클라이언트 쿨타임 UI 갱신 타이머 */
	FTimerHandle cooldownUIUpdateTimerHandle;

	/** 쿨타임 남은 시간 UI 갱신 */
	void updateCooldownPromptUI();


	//함수 ------------------------

	/** 미션 액터 생성자*/
	AMissionActor();

	/**미션이 완료되면 실행하는 함수, 실행시 쿨타임 시작됨*/
	void completeMission();

	/**미션을 시작하는 함수*/
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void startMission(APlayerState* playerState);

	/**쿨타임을 끝내는 함수*/
	void endCooldown();

	/** 복제할 변수들을 등록하는 함수*/
	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& outLifetimeProps
	) const override;

	/**hold 미션 시작했다가 플레이어가 진행 취소(실패)*/
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void cancelMission(APlayerState* playerState);

	/**Mash 미션 입력 홧수를 증가시키는 합수*/
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void addMashPress(APlayerState* playerState);

	/** Mash 미션 진행도를 감소시키는 함수 */
	void decreaseMashProgress();

	/** Hold 미션의 경과 시간을 계산하여 UI 진행도 갱신 */
	void updateHoldProgressUI();


	/** 미션 시작 상태가 클랑이언트 복제될 때 호출*/
	UFUNCTION()
	void onRepMissionStarted();

	/**클라이언트에서 mash 진행도 변경을 확인*/
	UFUNCTION()
	void onRepMashPressCount();

	/**클라이언트에서 쿨타임 생긴되면 호출*/
	UFUNCTION()
	void onRepCooldown();

	/** 게임 시작 시 미션 데이터 적용 */
	virtual void BeginPlay() override;

	/** 플레이어가 미션 상호작용 범위에 들어왔을 때 호출 */
	UFUNCTION()
	void onInteractionBeginOverlap(
		UPrimitiveComponent* overlappedComponent,
		AActor* otherActor,
		UPrimitiveComponent* otherComp,
		int32 otherBodyIndex,
		bool bFromSweep,
		const FHitResult& sweepResult
	);

	/** 플레이어가 미션 범위에서 나갔을 때 호출 */
	UFUNCTION()
	void onInteractionEndOverlap(
		UPrimitiveComponent* overlappedComponent,
		AActor* otherActor,
		UPrimitiveComponent* otherComp,
		int32 otherBodyIndex
	);

	/** 플레이어가 E키를 눌렀을 때 */
	UFUNCTION()
	void onInteractPressed(AQUITCharacter* character);

	/** 플레이어가 E키를 뗐을 때 */
	UFUNCTION()
	void onInteractReleased(AQUITCharacter* character);

	/** 미션 수행자가 스턴에 걸렸을 때 호출 */
	UFUNCTION()
	void onMissionPlayerStunned(AQUITCharacter* character);

	/** 메신저 답장 선택 이벤트 */
	UFUNCTION()
	void onMessengerReplySelected(int32 replyIndex);

	/** 메신저 Esc 취소 이벤트 */
	UFUNCTION()
	void onMessengerCancelled();

	/** 클라이언트가 선택한 답장을 서버로 전달 */
	UFUNCTION(Server, Reliable)
	void serverSelectMessengerReply(int32 replyIndex);

	/** 클라이언트가 메신저 취소 요청 */
	UFUNCTION(Server, Reliable)
	void serverCancelMessenger();

	/** 수행자 화면에 다음 대화 표시 */
	UFUNCTION(Client, Reliable)
	void clientShowNextMessengerStep(
		const FText& message,
		const TArray<FText>& replies,
		int32 completedSteps,
		int32 totalSteps,
		int32 reward
	);

	/** 수행자 화면의 메신저 종료 */
	UFUNCTION(Client, Reliable)
	void clientCloseMessenger();

	/** 이 컴퓨터의 HUD 위젯 가져오기 */
	UQuitHUDWidget* getLocalHUDWidget() const;

	/** 아이템 미보유 플레이어의 화면에만 잠금 안내 표시 */
	UFUNCTION(NetMulticast, Reliable)
	void multicastShowLockedMissionPrompt(
		APlayerState* targetPlayerState,
		const FText& displayMissionName,
		const FText& lockedHint
	);

	/** Hold 미션 취소 시 수행자의 HUD 진행도를 초기화 */
	UFUNCTION(Client, Reliable)
	void clientResetHoldProgress();

protected:
	/** 미션 수행자의 화면에 메신저 UI를 열기 */
	UFUNCTION(Client, Reliable)
	void clientOpenMessenger(
		const FText& partnerName,
		const FText& message,
		const TArray<FText>& replies,
		int32 totalSteps,
		int32 reward
	);
};