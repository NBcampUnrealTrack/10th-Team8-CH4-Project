// QUITCharacter.cpp

#include "QUITCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "DrawDebugHelpers.h"
#include "Item/ItemPickup.h"

/** 사직서 태그 (성은 님이 정한 이름) */
const FName AQUITCharacter::LetterTag(TEXT("QTLetter"));

/** 생성자: 카메라 · 캡슐 · 회전 방식 · 메시 · 이동 속도 기본 설정 */
AQUITCharacter::AQUITCharacter()
{
	PrimaryActorTick.bCanEverTick = false; // Tick 안 씀

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// 1인칭 카메라: 캡슐에 붙이고 마우스 방향대로 회전
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->bUsePawnControlRotation = true;

	// 몸은 마우스 좌우 방향만 따라 돎 (다른 사람 화면에서도 내가 보는 쪽을 봄)
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	// 스켈레탈 메시: 발이 캡슐 바닥에 오고, 앞(X축)을 보도록
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	// 내 화면에서만 내 몸 숨김 (다른 플레이어 화면에서는 보임), 그림자는 유지
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->bCastHiddenShadow = true;

	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

/** 블루프린트에서 바꾼 값(속도 · 카메라 위치)을 실제로 적용 */
void AQUITCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
	FirstPersonCamera->SetRelativeLocation(FVector(EyeForwardOffset, 0.f, EyeHeight));
}

// ===================== 입력 등록 =====================

/** 조종하는 컴퓨터에서만 입력 매핑 등록 (리슨 서버 호스트 · 클라 모두 동작) */
void AQUITCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

/** 입력 액션을 함수에 연결. Started = 누른 순간 한 번, Completed = 뗀 순간 한 번 */
void AQUITCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC) return;

	if (MoveAction) EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AQUITCharacter::Move);
	if (LookAction) EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AQUITCharacter::Look);

	if (InteractAction)
	{
		EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleInteractPressed);
		EIC->BindAction(InteractAction, ETriggerEvent::Completed, this, &AQUITCharacter::HandleInteractReleased);
	}

	if (UseItemAction)  EIC->BindAction(UseItemAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleUseItemPressed);
	if (DropItemAction) EIC->BindAction(DropItemAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleDropItemPressed);

	if (ScoreboardAction)
	{
		EIC->BindAction(ScoreboardAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleScoreboardPressed);
		EIC->BindAction(ScoreboardAction, ETriggerEvent::Completed, this, &AQUITCharacter::HandleScoreboardReleased);
	}

	if (MenuAction) EIC->BindAction(MenuAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleMenuPressed);
}

// ===================== 이동 · 시점 =====================

/** 보는 방향(좌우만) 기준으로 앞뒤 · 좌우 이동. 복제는 CharacterMovementComponent가 자동 처리 */
void AQUITCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller) return;

	const FVector2D Axis = Value.Get<FVector2D>();

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, Axis.Y);
	AddMovementInput(Right, Axis.X);
}

/** 마우스 좌우 → Yaw, 위아래 → Pitch 회전 */
void AQUITCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

// ===================== E: 상호작용 신호 + 줍기 =====================

/** E 누름: 미션용 신호는 항상 보내고, 화면 가운데에 아이템이 있으면 줍기 요청도 보냄 */
void AQUITCharacter::HandleInteractPressed()
{
	Server_InteractPressed();

	AActor* Target = FindPickupTarget();
	if (!Target) return;

	// 사직서 태그가 있으면 사직서로만 처리 (아이템 줍기는 안 함)
	if (Target->ActorHasTag(LetterTag))
	{
		server_try_pick_letter(Target);
	}
	else
	{
		Server_TryPickItem(Target);
	}
}

/** E 뗌 → 서버로 */
void AQUITCharacter::HandleInteractReleased()
{
	Server_InteractReleased();
}

/** 화면 가운데로 선을 쏴서 가장 가까운 아이템 · 사직서 찾기 */
AActor* AQUITCharacter::FindPickupTarget() const
{
	const FVector Start = FirstPersonCamera->GetComponentLocation();
	const FVector End = Start + GetControlRotation().Vector() * PickupRange;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this); // 내 몸은 무시

	// Multi: 통과(Overlap) 충돌인 아이템도 결과에 포함됨. 벽(Block)에 닿으면 거기서 멈춤
	// 결과는 가까운 순서로 정렬되어 있음
	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByChannel(Hits, Start, End, ECC_Visibility, Params);

	AActor* Found = nullptr;
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && (HitActor->ActorHasTag(LetterTag) || HitActor->IsA<AItemPickup>()))
		{
			Found = HitActor;
			break;
		}
	}

	if (bDebugPickupTrace)
	{
		DrawDebugLine(GetWorld(), Start, End, Found ? FColor::Green : FColor::Red, false, 1.f, 0, 1.f);
	}

	return Found;
}

/** 서버 거리 검사 */
bool AQUITCharacter::IsInPickupRange(const AActor* Target) const
{
	return IsValid(Target) && GetDistanceTo(Target) <= PickupRange + ServerPickupSlack;
}

/** 서버: 사직서 줍기 시도 → 확인 후 성은 님 쪽으로 신호 */
void AQUITCharacter::server_try_pick_letter_Implementation(AActor* in_letter_actor)
{
	if (!IsInPickupRange(in_letter_actor)) return;
	if (!in_letter_actor->ActorHasTag(LetterTag)) return;

	OnLetterPickRequested.Broadcast(this, in_letter_actor);
}

/** 서버: 아이템 줍기 시도 → 확인 후 호준 님 쪽으로 신호 */
void AQUITCharacter::Server_TryPickItem_Implementation(AActor* ItemActor)
{
	if (!IsInPickupRange(ItemActor)) return;
	if (ItemActor->ActorHasTag(LetterTag)) return; // 사직서는 아이템 줍기로 처리 안 함

	OnItemPickRequested.Broadcast(this, ItemActor);
}

// ===================== 서버 키 신호 (E · Q · G) =====================
// 리슨 서버 호스트는 자기가 서버라서 Server_ 함수가 바로 실행됨

void AQUITCharacter::HandleUseItemPressed() { Server_UseItemPressed(); }
void AQUITCharacter::HandleDropItemPressed() { Server_DropItemPressed(); }

/** 서버: E 누름 알림 */
void AQUITCharacter::Server_InteractPressed_Implementation()
{
	OnInteractPressed.Broadcast(this);
}

/** 서버: E 뗌 알림 */
void AQUITCharacter::Server_InteractReleased_Implementation()
{
	OnInteractReleased.Broadcast(this);
}

/** 서버: Q 누름 알림 */
void AQUITCharacter::Server_UseItemPressed_Implementation()
{
	OnUseItemPressed.Broadcast(this);
}

/** 서버: G 누름 알림 */
void AQUITCharacter::Server_DropItemPressed_Implementation()
{
	OnDropItemPressed.Broadcast(this);
}

// ===================== 로컬 키 신호 (Tab · Esc) =====================
// UI는 내 화면에만 뜨므로 서버를 거치지 않음

void AQUITCharacter::HandleScoreboardPressed() { OnScoreboardPressed.Broadcast(); }
void AQUITCharacter::HandleScoreboardReleased() { OnScoreboardReleased.Broadcast(); }
void AQUITCharacter::HandleMenuPressed() { OnMenuPressed.Broadcast(); }