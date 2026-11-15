// QUITCharacter.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "QUITCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;
class AQUITCharacter;
class UQuitHUDWidget;
class UMaterialInstanceDynamic;

/**
 * 서버로 보내는 키 신호용 델리게이트 (E, Q, G), 스턴 신호
 * @param Character  해당 캐릭터
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FQUITServerKeySignature, AQUITCharacter*, Character);

/**
 * 내 컴퓨터에서만 내는 키 신호용 델리게이트 (Tab, Esc). UI 열고 닫기용
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FQUITLocalKeySignature);

/**
 * 줍기 요청 신호용 델리게이트 (서버)
 * @param Character    줍으려는 캐릭터
 * @param TargetActor  주우려는 아이템 · 사직서 액터
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FQUITPickSignature, AQUITCharacter*, Character, AActor*, TargetActor);

/**
 * 몸통 박치기 명중 신호용 델리게이트 (서버)
 * @param Attacker  몸통 박치기를 한 캐릭터
 * @param Victim    맞은 캐릭터
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FQUITBodySlamSignature, AQUITCharacter*, Attacker, AQUITCharacter*, Victim);

/**
 * QUIT! 회사원(플레이어) 캐릭터
 * - 1인칭 카메라, 걷기 없이 항상 뛰는 속도로 이동
 * - 키 신호: E · Q · G는 서버에서, Tab · Esc는 내 컴퓨터에서 알려 줌 (기능은 각 파트에서 연결)
 * - E 줍기: 화면 가운데 아이템을 찾아서 서버로 줍기 요청
 *   (사직서는 QTLetter 태그로 구분해서 AQTGameMode::try_pick_letter로 처리)
 * - 사직서: QTGameState의 보유자를 따라가서 손에 사직서 표시 (다른 사람 화면에만)
 * - 스킬: 사직서가 풀리면 사용 가능. 몸통 박치기(사직서 없는 사람), 구르기(사직서 든 사람)
 * - 상태: 스턴, 이동 속도 버프 (서버에서 걸면 모든 컴퓨터에 복제)
 * - UI: 스킬 쿨타임 · 스턴을 내 화면 HUD(승현)에 표시
 * - 리슨 서버 멀티플레이 기준
 * - 담당: 종혁
 * ※ QUIT_API 는 프로젝트(모듈) 이름 + _API 로 맞출 것
 */
UCLASS()
class QUIT_API AQUITCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	/**
	 * 생성자. 캐릭터가 만들어질 때 한 번 실행
	 * - 1인칭 카메라, 손에 든 사직서 메시 생성, 캡슐 크기, 회전 방식, 메시 위치, 기본 이동 속도 설정
	 */
	AQUITCharacter();

	/** 네트워크로 복제할 변수 등록 (스턴, 속도 배율, 스킬 상태) */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ===================== 스킬: 몸통 박치기 · 구르기 =====================

	/**
	 * [테스트 · 예외용] 스킬 사용 가능 여부 직접 설정 (서버에서만 동작)
	 * - 평소에는 QTGameState::is_letter_released() 가 true면 자동으로 사용 가능
	 * @param bUnlocked  true = 사용 가능
	 */
	UFUNCTION(BlueprintCallable, Category = "QUIT|Skill")
	void SetSkillsUnlocked(bool bUnlocked);

	/**
	 * [테스트용] 사직서 보유 여부 직접 설정 (서버에서만 동작)
	 * - 평소에는 QTGameState의 사직서 보유자를 자동으로 따라감
	 * - Debug Manual Letter를 체크했을 때만 이 함수로 바꾼 값이 유지됨
	 * @param bInHasLetter  true = 사직서를 들고 있음
	 */
	UFUNCTION(BlueprintCallable, Category = "QUIT|Skill")
	void SetHasLetter(bool bInHasLetter);

	/** 사직서를 들고 있는지 (모든 컴퓨터에서 같은 값) */
	UFUNCTION(BlueprintPure, Category = "QUIT|Skill")
	bool HasLetter() const { return bHasLetter; }

	/** 구르는 중인지 (모든 컴퓨터에서 같은 값. 구르기 애니메이션용) */
	UFUNCTION(BlueprintPure, Category = "QUIT|Skill")
	bool IsRolling() const { return bIsRolling; }

	/**
	 * 몸통 박치기에 누군가 맞은 순간 (서버에서 호출됨)
	 * - 효과음 · 로그 등에 사용 가능
	 * - 사직서 떨어뜨리기는 AQTGameMode::report_player_skill_hit 로 따로 알림
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Skill")
	FQUITBodySlamSignature OnBodySlamHit;

	// ===================== 상태: 스턴 · 이동 속도 (서버에서 호출) =====================

	/**
	 * 스턴 걸기 (서버에서만 동작)
	 * - 스턴 중에는 이동 · 스킬 사용 불가
	 * - 이미 스턴 중이면 남은 시간과 새 시간 중 더 긴 쪽 유지
	 * - 사용: 몸통 박치기, 부장 잔소리 등
	 * - 스턴이 걸리면 맞은 사람 화면의 사원증에 스턴 이름 · 시간 표시 (승현 UI)
	 * @param Duration  스턴 시간(초). 0 이하면 무시
	 * @param StunName  사원증에 보일 스턴 이름 (예: "몸통 박치기", "잔소리 스턴")
	 */
	UFUNCTION(BlueprintCallable, Category = "QUIT|Status")
	void ApplyStun(float Duration, const FText& StunName);

	/** 지금 스턴 중인지 (모든 컴퓨터에서 같은 값) */
	UFUNCTION(BlueprintPure, Category = "QUIT|Status")
	bool IsStunned() const { return bIsStunned; }

	/**
	 * 이동 속도 버프 · 디버프 (서버에서만 동작)
	 * - 이동 속도 = RunSpeed × Multiplier
	 * - 버프 중에 다시 호출하면 새 배율로 바꾸고 시간도 새로 시작 (겹쳐서 쌓이지 않음)
	 * - 사용: 커피 아이템 (호준)
	 * @param Multiplier  속도 배율 (예: 1.5 = 50% 빠르게, 0.5 = 절반). 0 이하면 무시
	 * @param Duration    지속 시간(초). 0 이하면 무시
	 */
	UFUNCTION(BlueprintCallable, Category = "QUIT|Status")
	void ApplySpeedBuff(float Multiplier, float Duration);

	/**
	 * 스턴이 걸린 순간 (서버에서 호출됨)
	 * - 꾹 누르기 미션 끊기 등에 사용 (민정)
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Status")
	FQUITServerKeySignature OnStunned;


	// ===================== 외형: 셔츠 색 (각 컴퓨터에서 호출) =====================

	/**
	 * 셔츠 색 바꾸기
	 * - HUD가 명찰에 자리 색을 넣을 때 같이 불러 줌 → 명찰 · 사원증 · 셔츠 색이 항상 같음
	 * - 화면에 보이는 것만 바꾸므로 복제하지 않음. 각 컴퓨터의 HUD가 같은 규칙으로 같은 색을 넣음
	 * - 같은 색이 다시 들어오면 아무것도 안 함 (0.1초마다 불려도 부담 없음)
	 * - 셔츠 슬롯 머티리얼이 M_QUITCharacter(또는 그 MI)여야 색이 바뀜
	 * @param NewColor  셔츠 색 (자리 색)
	 */
	UFUNCTION(BlueprintCallable, Category = "QUIT|Look")
	void SetShirtColor(FLinearColor NewColor);

	/** 지금 셔츠 색 (아직 안 정해졌으면 흰색) */
	UFUNCTION(BlueprintPure, Category = "QUIT|Look")
	FLinearColor GetShirtColor() const { return CurrentShirtColor; }

	// ===================== 서버 키 신호 (서버에서만 호출됨) =====================

	/**
	 * E키를 누른 순간 (서버)
	 * - 누를 때마다 한 번씩 호출 (연타면 누른 횟수만큼)
	 * - 미션 상호작용에 사용 (민정)
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITServerKeySignature OnInteractPressed;

	/**
	 * E키를 뗀 순간 (서버)
	 * - 꾹 누르기 중단 판정 등에 사용
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITServerKeySignature OnInteractReleased;

	/** Q키를 누른 순간 (서버). 아이템 사용 (앞 칸부터) (호준) */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITServerKeySignature OnUseItemPressed;

	/** G키를 누른 순간 (서버). 아이템 버리기 (호준) */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITServerKeySignature OnDropItemPressed;

	// ===================== 줍기 요청 신호 (서버에서만 호출됨) =====================

	/**
	 * 일반 아이템 줍기 요청 (서버, 호준)
	 * - E를 눌렀을 때 화면 가운데에 아이템(QTLetter 태그 없음)이 있으면 호출
	 * - 서버에서 거리 확인까지 끝난 상태. 실제 줍기와 줍기 가능 여부는 연결한 쪽에서 처리
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Pickup")
	FQUITPickSignature OnItemPickRequested;

	/**
	 * 사직서 줍기 요청 (서버)
	 * - E로 QTLetter 태그 액터를 주우려 할 때 호출 (실제 줍기는 AQTGameMode::try_pick_letter가 이미 처리)
	 * - 효과음 · 로그 등에 사용 가능
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Pickup")
	FQUITPickSignature OnLetterPickRequested;

	// ===================== 로컬 키 신호 (내 컴퓨터에서만 호출됨) =====================

	/** Tab키를 누른 순간 (내 컴퓨터). 점수판 열기 (승현) */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITLocalKeySignature OnScoreboardPressed;

	/** Tab키를 뗀 순간 (내 컴퓨터). 점수판 닫기 (승현) */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITLocalKeySignature OnScoreboardReleased;

	/** Esc키를 누른 순간 (내 컴퓨터). 메뉴 열기 · 닫기 (승현) */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Input")
	FQUITLocalKeySignature OnMenuPressed;

	/**
	 * [클라 → 서버] 사직서 줍기 시도 (성은 요청 함수)
	 * - E로 QTLetter 태그 액터를 찾았을 때 호출됨
	 * - 서버에서 거리 · 태그 확인 후 AQTGameMode::try_pick_letter 호출
	 * @param in_letter_actor  주우려는 사직서 액터
	 */
	UFUNCTION(Server, Reliable)
	void server_try_pick_letter(AActor* in_letter_actor);

	/** 사직서 액터에 붙어 있는 태그 이름 */
	static const FName LetterTag;

protected:
	/**
	 * 게임 시작 시 호출
	 * - 서버: 사직서 보유자 확인 타이머 시작
	 */
	virtual void BeginPlay() override;

	/**
	 * 배치 · 스폰 · 에디터에서 값을 바꿀 때 호출
	 * - 블루프린트에서 바꾼 RunSpeed, EyeHeight, EyeForwardOffset을 실제로 적용
	 * - 모든 컴퓨터에서 실행되므로 서버와 클라의 이동 속도가 같게 유지됨 (러버밴딩 방지)
	 */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** 조종이 시작될 때 키 입력을 함수에 연결 */
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/**
	 * 이 캐릭터를 조종하는 컴퓨터에서 조종이 시작될 때 호출
	 * - 입력 매핑(IMC)을 등록
	 * - BeginPlay 대신 여기서 하는 이유: 클라이언트는 BeginPlay 때 컨트롤러가 없을 수 있음
	 */
	virtual void PawnClientRestart() override;

	/**
	 * WASD 이동 처리 (IA_Move, 누르는 동안 매 프레임)
	 * @param Value  X = 좌우(D +, A -), Y = 앞뒤(W +, S -)
	 * - 보는 방향의 좌우 회전만 기준으로 이동 (위를 봐도 바닥을 따라 이동)
	 * - 스턴 중에는 무시
	 */
	void Move(const FInputActionValue& Value);

	/**
	 * 마우스 시점 회전 처리 (IA_Look)
	 * @param Value  X = 좌우 회전, Y = 위아래 회전
	 */
	void Look(const FInputActionValue& Value);

	// ----- 사직서 -----

	/**
	 * 사직서 보유자 확인 (서버, 타이머로 반복)
	 * - QTGameState::get_letter_holder() 가 내 PlayerState면 사직서 있음
	 * - 바뀌었을 때만 bHasLetter 갱신 → 모든 컴퓨터에 복제
	 */
	void UpdateLetterHolder();

	/**
	 * 사직서 보유 상태가 바뀌었을 때 (서버 · 호스트는 직접 호출)
	 * - 손에 든 사직서 메시 보이기 · 숨기기
	 */
	UFUNCTION()
	void OnRep_HasLetter();

	// ----- 스킬 처리 -----

	/** 마우스 왼쪽 누름 (내 컴퓨터). 조건 · 쿨타임 확인 후 대시하고 서버로 요청, HUD 쿨타임 시작 */
	void HandleBodySlamPressed();

	/** Space 누름 (내 컴퓨터). 조건 · 쿨타임 확인 후 대시하고 서버로 요청, HUD 쿨타임 시작 */
	void HandleRollPressed();

	/** 몸통 박치기를 쓸 수 있는 상태인지 (풀림 + 사직서 없음 + 스턴 · 구르기 아님) */
	bool CanBodySlam() const;

	/** 구르기를 쓸 수 있는 상태인지 (풀림 + 사직서 있음 + 스턴 · 구르기 아님) */
	bool CanRoll() const;

	/**
	 * 스킬이 풀렸는지
	 * - QTGameState::is_letter_released() (사직서가 풀렸으면 true)
	 * - 또는 SetSkillsUnlocked / Debug Unlock Skills로 켠 경우
	 */
	bool AreSkillsUnlocked() const;

	/**
	 * 대시 (서버 · 내 컴퓨터 둘 다 호출해서 반응을 빠르게)
	 * - Duration 동안 Direction 쪽으로 Speed 속도를 고정해서 일정하게 나감 (마찰 · 이동 키 무시)
	 * - 끝나면 속도를 기본 이동 속도로 줄여서 미끄러지지 않음
	 * - 거리 ≈ Speed × Duration
	 * @param Direction  대시 방향 (높이는 무시)
	 * @param Speed      대시 속도
	 * @param Duration   대시 시간(초)
	 */
	void Dash(const FVector& Direction, float Speed, float Duration);

	/**
	 * 스킬이 왜 안 나갔는지 화면에 표시 (bDebugSkillLog 켰을 때만, 내 컴퓨터)
	 * @param Message  표시할 내용
	 */
	void PrintSkillDebug(const FString& Message) const;

	/**
	 * [클라 → 서버] 몸통 박치기
	 * - 서버에서 다시 조건 · 쿨타임 확인 후 대시, 잠시 뒤 명중 판정
	 */
	UFUNCTION(Server, Reliable)
	void Server_BodySlam();

	/**
	 * [클라 → 서버] 구르기
	 * @param Direction  구를 방향 (내 컴퓨터에서 누르고 있던 이동 방향)
	 */
	UFUNCTION(Server, Reliable)
	void Server_Roll(FVector_NetQuantizeNormal Direction);

	/**
	 * [서버 → 모두] 애니메이션 몽타주 재생
	 * @param Montage  재생할 몽타주 (비어 있으면 아무것도 안 함)
	 */
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayMontage(UAnimMontage* Montage);

	/**
	 * 몸통 박치기 명중 판정 (서버)
	 * - 앞쪽 범위 안의 다른 캐릭터에게 스턴
	 * - GameMode에 명중 알림 (사직서 떨어뜨리기), OnBodySlamHit 신호
	 * - 구르는 중인 사람은 안 맞음
	 */
	void DoBodySlamHitCheck();

	/** 구르기 끝 (서버, 타이머) */
	void EndRoll();

	// ----- 상태 처리 -----

	/** 스턴 끝 (서버, 타이머) */
	void EndStun();

	// ----- UI (승현 HUD) 연결 -----

	/**
	 * 내 화면의 게임 HUD 위젯 가져오기
	 * - 내가 조종하는 캐릭터일 때만 찾음. 아니면 nullptr
	 * - HUD가 아직 안 만들어졌어도 nullptr
	 */
	UQuitHUDWidget* GetMyHUDWidget() const;

	/**
	 * [서버 → 스턴 맞은 사람 컴퓨터] 사원증에 스턴 표시
	 * @param StunName  스턴 이름
	 * @param Seconds   스턴 시간(초)
	 */
	UFUNCTION(Client, Reliable)
	void Client_ShowStun(const FText& StunName, float Seconds);

	/** [서버 → 스턴 풀린 사람 컴퓨터] 사원증의 스턴 표시 끄기 */
	UFUNCTION(Client, Reliable)
	void Client_ClearStun();

	/** 속도 버프 끝 (서버, 타이머) */
	void EndSpeedBuff();

	/**
	 * 현재 상태에 맞게 실제 이동 속도(MaxWalkSpeed) 계산
	 * - 스턴: 0, 아니면 RunSpeed × SpeedMultiplier
	 * - 서버 · 클라 모두 같은 값이 되도록 복제 후 각자 호출
	 */
	void UpdateMaxWalkSpeed();

	/** 스턴 상태가 클라에 복제됐을 때 (서버 · 호스트는 직접 호출) */
	UFUNCTION()
	void OnRep_IsStunned();

	/** 속도 배율이 클라에 복제됐을 때 (서버 · 호스트는 직접 호출) */
	UFUNCTION()
	void OnRep_SpeedMultiplier();

	// ----- 키 입력 처리 (내 컴퓨터) -----

	/** E 누름 → 서버로 신호 + 화면 가운데 아이템이 있으면 줍기 요청 */
	void HandleInteractPressed();

	/** E 뗌 → 서버로 */
	void HandleInteractReleased();

	/** Q 누름 → 서버로 */
	void HandleUseItemPressed();

	/** G 누름 → 서버로 */
	void HandleDropItemPressed();

	/** Tab 누름 → 로컬 신호 */
	void HandleScoreboardPressed();

	/** Tab 뗌 → 로컬 신호 */
	void HandleScoreboardReleased();

	/** Esc 누름 → 로컬 신호 */
	void HandleMenuPressed();

	// ----- 줍기 -----

	/**
	 * 화면 가운데에서 주울 수 있는 액터 찾기 (내 컴퓨터)
	 * - 카메라에서 PickupRange 안, 벽 너머는 제외, 가장 가까운 것 하나
	 * - 대상: QTLetter 태그 액터 또는 아이템(AItemPickup)
	 * @return 찾은 액터 (없으면 nullptr)
	 */
	AActor* FindPickupTarget() const;

	/** 서버 거리 검사. 클라 조작으로 멀리서 줍는 것 방지 */
	bool IsInPickupRange(const AActor* Target) const;

	// ----- 서버 전달 (클라 → 서버) -----
	// 미션 · 아이템은 서버 소유라 클라가 직접 신호를 못 보내므로 캐릭터가 대신 전달

	/** [클라 → 서버] E 누름. 서버에서 OnInteractPressed 호출 */
	UFUNCTION(Server, Reliable)
	void Server_InteractPressed();

	/** [클라 → 서버] E 뗌. 서버에서 OnInteractReleased 호출 */
	UFUNCTION(Server, Reliable)
	void Server_InteractReleased();

	/** [클라 → 서버] Q 누름. 서버에서 OnUseItemPressed 호출 */
	UFUNCTION(Server, Reliable)
	void Server_UseItemPressed();

	/** [클라 → 서버] G 누름. 서버에서 OnDropItemPressed 호출 */
	UFUNCTION(Server, Reliable)
	void Server_DropItemPressed();

	/**
	 * [클라 → 서버] 일반 아이템 줍기 시도
	 * - 서버에서 거리 확인 후 OnItemPickRequested 호출
	 * @param ItemActor  주우려는 아이템 액터
	 */
	UFUNCTION(Server, Reliable)
	void Server_TryPickItem(AActor* ItemActor);

private:
	/** 1인칭 카메라. 캡슐에 붙어 있고 마우스 회전을 그대로 따라감 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	/**
	 * 손에 든 사직서 모양
	 * - 사직서 주인일 때만 보임. 내 화면에서는 안 보이고 다른 사람 화면에만 보임
	 * - 모양 교체: BP_QUITCharacter → Components → LetterMesh → Static Mesh 칸 변경
	 * - 위치 · 크기는 뷰포트에서 조절, 붙는 손은 Class Defaults의 Letter Socket Name에서 변경
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Letter", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> LetterMesh;

	/** 카메라 높이 (캡슐 중심 기준). 캐릭터 키에 맞게 조절 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Camera")
	float EyeHeight = 64.f;

	/** 카메라를 얼굴 앞으로 빼는 거리. 화면에 머리 안쪽이 보이면 키우기 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Camera")
	float EyeForwardOffset = 10.f;

	/** 기본 이동 속도. 걷기 없이 항상 이 속도 (Shift 달리기 없음) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Move")
	float RunSpeed = 600.f;

	// ----- 사직서 설정 -----

	/**
	 * 사직서를 붙일 손 뼈(소켓) 이름
	 * - 캐릭터 스켈레톤의 오른손 뼈 이름으로 바꾸기 (마네킹: hand_r)
	 * - 스켈레톤 에셋의 Skeleton Tree에서 이름 확인
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Letter")
	FName LetterSocketName = TEXT("hand_r");

	/** 사직서 보유자 확인 주기(초) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Letter")
	float LetterCheckInterval = 0.1f;

	/**
	 * 테스트용: 체크하면 GameState 자동 확인을 끄고 SetHasLetter로 직접 켜고 끔
	 * - 실제 사직서 없이 손 표시 · 구르기를 테스트할 때 사용
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Letter")
	bool bDebugManualLetter = false;

	/** 사직서 보유자 확인 타이머 (서버) */
	FTimerHandle LetterCheckTimer;

	// ----- 몸통 박치기 설정 -----

	/** 몸통 박치기 쿨타임(초). HUD 쿨타임 표시에도 이 값을 넘김 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamCooldown = 1.5f;

	/** 몸통 박치기 대시 속도 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamDashSpeed = 1500.f;

	/** 몸통 박치기 대시 시간(초). 거리 ≈ 속도 × 시간 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamDashTime = 0.15f;

	/** 대시 시작 후 명중 판정까지 시간(초) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamHitDelay = 0.1f;

	/** 명중 판정 거리 (캐릭터 앞쪽) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamRange = 120.f;

	/** 명중 판정 굵기 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamRadius = 60.f;

	/** 맞은 사람 스턴 시간(초) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	float BodySlamStunDuration = 1.0f;

	/** 몸통 박치기에 맞은 사람 사원증에 보일 스턴 이름 (기본: 몸통 박치기) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	FText BodySlamStunName;

	/** 몸통 박치기 애니메이션 몽타주 (나중에 지정. 비어 있으면 재생 안 함) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|BodySlam")
	TObjectPtr<UAnimMontage> BodySlamMontage;

	// ----- 구르기 설정 -----

	/** 구르기 쿨타임(초). HUD 쿨타임 표시에도 이 값을 넘김 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|Roll")
	float RollCooldown = 2.0f;

	/** 구르기 대시 속도 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|Roll")
	float RollDashSpeed = 1500.f;

	/** 구르기 대시 시간(초). 몸통 박치기보다 조금 길게. 거리 ≈ 속도 × 시간 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|Roll")
	float RollDashTime = 0.25f;

	/** 구르기 무적 시간(초). 이 동안 몸통 박치기에 안 맞음 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|Roll")
	float RollDuration = 0.4f;

	/** 구르기 애니메이션 몽타주 (나중에 지정. 비어 있으면 재생 안 함) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill|Roll")
	TObjectPtr<UAnimMontage> RollMontage;

	/** 테스트용: 체크하면 사직서가 안 풀려도 스킬 사용 가능 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill")
	bool bDebugUnlockSkills = false;

	/** 테스트용: 체크하면 스킬이 안 나간 이유를 화면에 표시 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Skill")
	bool bDebugSkillLog = false;

	// ----- 스킬 상태 -----

	/** 스킬 사용 가능 여부를 직접 켰는지 (서버가 바꾸고 모두에게 복제. 평소엔 안 씀) */
	UPROPERTY(Replicated)
	bool bSkillsUnlocked = false;

	/** 사직서 보유 여부 (서버가 바꾸고 모두에게 복제) */
	UPROPERTY(ReplicatedUsing = OnRep_HasLetter)
	bool bHasLetter = false;

	/** 구르는 중인지 (서버가 바꾸고 모두에게 복제) */
	UPROPERTY(Replicated)
	bool bIsRolling = false;

	/** 쿨타임 기록: 내 컴퓨터용 (즉시 반응) / 서버용 (진짜 판정)을 따로 둠 */
	float LocalLastBodySlamTime = -100.f;
	float ServerLastBodySlamTime = -100.f;
	float LocalLastRollTime = -100.f;
	float ServerLastRollTime = -100.f;

	/** 몸통 박치기 명중 판정 타이머 (서버) */
	FTimerHandle BodySlamHitTimer;

	/** 구르기 종료 타이머 (서버) */
	FTimerHandle RollTimer;

	// ----- 상태 (복제) -----

	/** 스턴 중인지 (서버가 바꾸고 모두에게 복제) */
	UPROPERTY(ReplicatedUsing = OnRep_IsStunned)
	bool bIsStunned = false;

	/** 이동 속도 배율. 기본 1 (서버가 바꾸고 모두에게 복제) */
	UPROPERTY(ReplicatedUsing = OnRep_SpeedMultiplier)
	float SpeedMultiplier = 1.f;

	/** 스턴 종료 타이머 (서버) */
	FTimerHandle StunTimer;

	/** 속도 버프 종료 타이머 (서버) */
	FTimerHandle SpeedBuffTimer;

	// ----- 줍기 설정 -----

	/** 줍기 거리. 카메라에서 이 거리 안의 아이템만 E로 주울 수 있음 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Pickup")
	float PickupRange = 200.f;

	/**
	 * 서버 거리 검사 여유값
	 * - 서버는 "캐릭터 중심 ↔ 아이템 중심" 거리로 검사해서 카메라 기준보다 조금 멀게 나옴
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Pickup")
	float ServerPickupSlack = 150.f;

	/** 줍기 감지선을 화면에 그리기 (테스트용. 초록 = 찾음, 빨강 = 없음) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Pickup")
	bool bDebugPickupTrace = false;


	// ----- 외형: 셔츠 색 설정 -----

	/**
	 * 셔츠 머티리얼이 들어 있는 메시 슬롯 번호
	 * - BP_QUITCharacter → Mesh → Details → Materials의 Element 번호 (M_QUITCharacter를 넣은 칸)
	 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Look")
	int32 ShirtMaterialIndex = 0;

	/** 셔츠 색 파라미터 이름. M_QUITCharacter의 VectorParameter 이름과 똑같아야 함 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Look")
	FName ShirtColorParameterName = TEXT("ShirtColor");

	/** 셔츠 색을 바꿀 수 있는 머티리얼 복사본 (처음 SetShirtColor 때 만듦, 이 컴퓨터에만 있음) */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShirtMaterial;

	/** 지금 셔츠 색 */
	FLinearColor CurrentShirtColor = FLinearColor::White;

	/** 셔츠 색을 한 번이라도 넣었는지 (처음엔 같은 색이어도 칠하려고) */
	bool bHasShirtColor = false;

	// ----- 입력 에셋 (블루프린트에서 지정) -----

	/** 입력 매핑 컨텍스트 (BP에서 IMC 지정) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** 이동 (IA_Move, Axis2D, WASD) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** 시점 (IA_Look, Axis2D, 마우스) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	/** 상호작용 · 줍기 (IA_Interact, bool, E) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	/** 아이템 사용 (IA_UseItem, bool, Q) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> UseItemAction;

	/** 아이템 버리기 (IA_DropItem, bool, G) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DropItemAction;

	/** 점수판 (IA_Scoreboard, bool, Tab) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ScoreboardAction;

	/** 메뉴 (IA_Menu, bool, Esc) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MenuAction;

	/** 몸통 박치기 (IA_BodySlam, bool, 마우스 왼쪽) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BodySlamAction;

	/** 구르기 (IA_Roll, bool, Space) */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RollAction;
};