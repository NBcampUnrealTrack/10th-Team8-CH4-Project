// QUITCharacter.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "QUITCharacter.generated.h"

class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class AQUITCharacter;

/**
 * 서버로 보내는 키 신호용 델리게이트 (E, Q, G)
 * @param Character  키를 누르거나 뗀 캐릭터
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
 * QUIT! 회사원(플레이어) 캐릭터
 * - 1인칭 카메라, 걷기 없이 항상 뛰는 속도로 이동
 * - 키 신호: E · Q · G는 서버에서, Tab · Esc는 내 컴퓨터에서 알려 줌 (기능은 각 파트에서 연결)
 * - E 줍기: 화면 가운데 아이템을 찾아서 서버로 줍기 요청 (사직서는 QTLetter 태그로 구분)
 * - 리슨 서버 멀티플레이 기준 (이동 · 회전은 CharacterMovementComponent가 자동 복제)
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
	 * - 1인칭 카메라 생성, 캡슐 크기, 회전 방식, 메시 위치, 기본 이동 속도 설정
	 */
	AQUITCharacter();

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
	 * - 서버에서 거리 확인까지 끝난 상태. 인벤토리에 넣을지(빈칸 여부 등)는 연결한 쪽에서 판단
	 */
	UPROPERTY(BlueprintAssignable, Category = "QUIT|Pickup")
	FQUITPickSignature OnItemPickRequested;

	/**
	 * 사직서 줍기 요청 (서버, 성은)
	 * - E를 눌렀을 때 화면 가운데에 QTLetter 태그 액터가 있으면 server_try_pick_letter를 거쳐 호출
	 * - 서버에서 거리 · 태그 확인까지 끝난 상태. 실제로 주울 수 있는지(이미 누가 들고 있는지 등)는 연결한 쪽에서 판단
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
	 * - 서버에서 거리 · 태그 확인 후 OnLetterPickRequested 호출
	 * @param in_letter_actor  주우려는 사직서 액터
	 */
	UFUNCTION(Server, Reliable)
	void server_try_pick_letter(AActor* in_letter_actor);

	/** 사직서 액터에 붙어 있는 태그 이름 */
	static const FName LetterTag;

protected:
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
	 */
	void Move(const FInputActionValue& Value);

	/**
	 * 마우스 시점 회전 처리 (IA_Look)
	 * @param Value  X = 좌우 회전, Y = 위아래 회전
	 */
	void Look(const FInputActionValue& Value);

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

	/** 카메라 높이 (캡슐 중심 기준). 캐릭터 키에 맞게 조절 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Camera")
	float EyeHeight = 64.f;

	/** 카메라를 얼굴 앞으로 빼는 거리. 화면에 머리 안쪽이 보이면 키우기 */
	UPROPERTY(EditAnywhere, Category = "QUIT|Camera")
	float EyeForwardOffset = 10.f;

	/** 이동 속도. 걷기 없이 항상 이 속도 (Shift 달리기 없음) */
	UPROPERTY(EditAnywhere, Category = "QUIT|Move")
	float RunSpeed = 600.f;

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
};