// QUITCharacter.cpp

#include "QUITCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/RootMotionSource.h"
#include "Animation/AnimMontage.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Net/UnrealNetwork.h"
#include "DrawDebugHelpers.h"
#include "Item/ItemPickup.h"
#include "FrameWork/QTGameState.h"
#include "FrameWork/QTPlayerState.h"
#include "FrameWork/QTGameMode.h"
#include "UI/QuitHUD.h"
#include "UI/QuitHUDWidget.h"
#include "Materials/MaterialInstanceDynamic.h"

/** 사직서 태그 (성은 님이 정한 이름) */
const FName AQUITCharacter::LetterTag(TEXT("QTLetter"));

/** 생성자: 카메라 · 사직서 메시 · 캡슐 · 회전 방식 · 메시 · 이동 속도 기본 설정 */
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

	// 손에 든 사직서: 오른손(hand_r)에 붙임. 임시 모양은 엔진 큐브를 종이처럼 납작하게
	LetterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LetterMesh"));
	LetterMesh->SetupAttachment(GetMesh(), TEXT("hand_r"));
	LetterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // 다른 것과 안 부딪힘
	LetterMesh->SetCastShadow(false);
	LetterMesh->SetOwnerNoSee(true);   // 내 화면에서는 안 보임, 다른 사람 화면에만 보임
	LetterMesh->SetVisibility(false);  // 평소엔 숨김 (사직서 주인일 때만 보임)
	LetterMesh->SetRelativeScale3D(FVector(0.2f, 0.28f, 0.01f)); // 약 20 × 28cm 종이

	static ConstructorHelpers::FObjectFinder<UStaticMesh> TempLetterMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (TempLetterMesh.Succeeded())
	{
		LetterMesh->SetStaticMesh(TempLetterMesh.Object);
	}

	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;

	// 몸통 박치기 스턴 이름 기본값 (BP에서 바꿀 수 있음)
	BodySlamStunName = NSLOCTEXT("QUIT", "BodySlamStun", "몸통 박치기");
}

/** 게임 시작: 서버는 사직서 보유자 확인 시작 */
void AQUITCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		GetWorldTimerManager().SetTimer(LetterCheckTimer, this, &AQUITCharacter::UpdateLetterHolder, LetterCheckInterval, true);
	}
}

/** 블루프린트에서 바꾼 값(속도 · 카메라 위치)을 실제로 적용 */
void AQUITCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UpdateMaxWalkSpeed();
	FirstPersonCamera->SetRelativeLocation(FVector(EyeForwardOffset, 0.f, EyeHeight));

	// 블루프린트에서 정한 손 뼈에 사직서 붙이기 (위치 · 회전 · 크기는 그대로 유지)
	LetterMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, LetterSocketName);
}

/** 복제 변수 등록 */
void AQUITCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AQUITCharacter, bIsStunned);
	DOREPLIFETIME(AQUITCharacter, SpeedMultiplier);
	DOREPLIFETIME(AQUITCharacter, bSkillsUnlocked);
	DOREPLIFETIME(AQUITCharacter, bHasLetter);
	DOREPLIFETIME(AQUITCharacter, bIsRolling);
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

	if (BodySlamAction) EIC->BindAction(BodySlamAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleBodySlamPressed);
	if (RollAction)     EIC->BindAction(RollAction, ETriggerEvent::Started, this, &AQUITCharacter::HandleRollPressed);
}

// ===================== 이동 · 시점 =====================

/** 보는 방향(좌우만) 기준으로 앞뒤 · 좌우 이동. 복제는 CharacterMovementComponent가 자동 처리 */
void AQUITCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller) return;
	if (bIsStunned) return; // 스턴 중엔 이동 입력 무시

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

// ===================== 사직서 =====================

/** 서버: GameState의 사직서 보유자가 내 PlayerState인지 확인 */
void AQUITCharacter::UpdateLetterHolder()
{
	if (bDebugManualLetter) return; // 테스트 중엔 SetHasLetter 값 유지

	const AQTGameState* GameState = GetWorld()->GetGameState<AQTGameState>();
	if (!GameState) return;

	const APlayerState* MyPlayerState = GetPlayerState();
	const bool bNowHasLetter = MyPlayerState && GameState->get_letter_holder() == MyPlayerState;

	if (bNowHasLetter != bHasLetter) // 바뀌었을 때만
	{
		bHasLetter = bNowHasLetter;
		OnRep_HasLetter(); // 서버(호스트)는 OnRep이 자동으로 안 불리므로 직접 호출
	}
}

/** 사직서 보유 상태 반영 (모든 컴퓨터): 손에 든 사직서 보이기 · 숨기기 */
void AQUITCharacter::OnRep_HasLetter()
{
	LetterMesh->SetVisibility(bHasLetter);
}

// ===================== 스킬: 공통 =====================

/** [테스트 · 예외용] 스킬 사용 가능 직접 설정 (서버) */
void AQUITCharacter::SetSkillsUnlocked(bool bUnlocked)
{
	if (HasAuthority())
	{
		bSkillsUnlocked = bUnlocked;
	}
}

/** [테스트용] 사직서 보유 직접 설정 (서버) */
void AQUITCharacter::SetHasLetter(bool bInHasLetter)
{
	if (HasAuthority())
	{
		bHasLetter = bInHasLetter;
		OnRep_HasLetter();
	}
}

/** 스킬 풀림: 사직서가 풀렸거나, 직접 / 테스트로 켰을 때 */
bool AQUITCharacter::AreSkillsUnlocked() const
{
	if (bSkillsUnlocked || bDebugUnlockSkills) return true;

	const AQTGameState* GameState = GetWorld()->GetGameState<AQTGameState>();
	return GameState && GameState->is_letter_released();
}

/** 몸통 박치기 가능: 풀림 + 사직서 없음 + 스턴 · 구르기 아님 */
bool AQUITCharacter::CanBodySlam() const
{
	return AreSkillsUnlocked() && !bHasLetter && !bIsStunned && !bIsRolling;
}

/** 구르기 가능: 풀림 + 사직서 있음 + 스턴 · 구르기 아님 */
bool AQUITCharacter::CanRoll() const
{
	return AreSkillsUnlocked() && bHasLetter && !bIsStunned && !bIsRolling;
}

/** 대시: Duration 동안 Speed로 일정하게 슉 나감 (언리얼 Root Motion Source 사용) */
void AQUITCharacter::Dash(const FVector& Direction, float Speed, float Duration)
{
	FVector Dir = Direction;
	Dir.Z = 0.f;
	if (!Dir.Normalize())
	{
		Dir = GetActorForwardVector();
	}

	// 일정한 힘(속도)을 일정 시간 동안 주는 루트 모션
	// - 이 동안은 마찰 · 이동 키 입력이 끼어들지 않아서 항상 같은 거리를 나감
	// - CharacterMovementComponent가 멀티플레이 예측 · 보정을 알아서 해 줌
	TSharedPtr<FRootMotionSource_ConstantForce> DashForce = MakeShared<FRootMotionSource_ConstantForce>();
	DashForce->InstanceName = TEXT("QUITDash");
	DashForce->AccumulateMode = ERootMotionAccumulateMode::Override; // 기존 이동 속도를 덮어씀
	DashForce->Priority = 5;
	DashForce->Force = Dir * Speed;
	DashForce->Duration = Duration;
	DashForce->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate); // 높이는 중력대로

	// 끝나면 속도를 기본 이동 속도로 잘라서 미끄러지지 않게
	DashForce->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	DashForce->FinishVelocityParams.ClampVelocity = RunSpeed;

	GetCharacterMovement()->ApplyRootMotionSource(DashForce);
}

/** 테스트용: 스킬이 안 나간 이유 표시 */
void AQUITCharacter::PrintSkillDebug(const FString& Message) const
{
	if (bDebugSkillLog && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Orange, Message);
	}
}

/** 서버 → 모두: 몽타주 재생 (애니메이션 미정이라 비어 있으면 그냥 넘어감) */
void AQUITCharacter::Multicast_PlayMontage_Implementation(UAnimMontage* Montage)
{
	if (Montage)
	{
		PlayAnimMontage(Montage);
	}
}

// ===================== 스킬: 몸통 박치기 =====================

/** 마우스 왼쪽 (내 컴퓨터) */
void AQUITCharacter::HandleBodySlamPressed()
{
	if (!AreSkillsUnlocked()) { PrintSkillDebug(TEXT("몸통 박치기: 잠김 (사직서가 아직 안 풀림)")); return; }
	if (bHasLetter) { PrintSkillDebug(TEXT("몸통 박치기: 사직서 들고 있음 → 사용 불가")); return; }
	if (bIsStunned) { PrintSkillDebug(TEXT("몸통 박치기: 스턴 중")); return; }
	if (bIsRolling) { PrintSkillDebug(TEXT("몸통 박치기: 구르는 중")); return; }

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LocalLastBodySlamTime < BodySlamCooldown) { PrintSkillDebug(TEXT("몸통 박치기: 쿨타임")); return; }
	LocalLastBodySlamTime = Now;

	PrintSkillDebug(TEXT("몸통 박치기 발동"));

	// 내 화면 HUD에 몸통 박치기 쿨타임 표시 (승현 UI)
	if (UQuitHUDWidget* HUDWidget = GetMyHUDWidget())
	{
		HUDWidget->StartBodySlamCooldown(BodySlamCooldown);
	}

	// 클라는 서버 응답을 기다리지 않고 먼저 대시 (반응이 바로 느껴지게)
	// 호스트는 Server_BodySlam에서 대시하므로 여기서 하면 두 번 됨
	if (!HasAuthority())
	{
		Dash(GetActorForwardVector(), BodySlamDashSpeed, BodySlamDashTime);
	}

	Server_BodySlam();
}

/** 서버: 몸통 박치기 */
/** 서버: 몸통 박치기 */
void AQUITCharacter::Server_BodySlam_Implementation()
{
	if (!CanBodySlam()) return;

	// 쿨타임 재확인 (네트워크 지연 감안해 0.1초 여유)
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - ServerLastBodySlamTime < BodySlamCooldown - 0.1f) return;
	ServerLastBodySlamTime = Now;

	// 결과 화면 통계: 여기까지 왔으면 실제로 나가는 박치기라서 시도 1번으로 센다.
	// PlayerState는 맞힌 횟수가 시도 횟수를 넘지 못하게 막아서, 이게 없으면 맞힌 횟수가 계속 0이다.
	if (AQTPlayerState* MyPlayerState = GetPlayerState<AQTPlayerState>())
	{
		MyPlayerState->auth_record_body_slam_attempt();
	}

	Dash(GetActorForwardVector(), BodySlamDashSpeed, BodySlamDashTime);
	Multicast_PlayMontage(BodySlamMontage);

	// 대시가 조금 진행된 뒤 판정
	GetWorldTimerManager().SetTimer(BodySlamHitTimer, this, &AQUITCharacter::DoBodySlamHitCheck, BodySlamHitDelay, false);
}

/** 서버: 앞쪽에 있는 다른 캐릭터 판정 → 스턴 + GameMode 알림 + 신호 */
void AQUITCharacter::DoBodySlamHitCheck()
{
	if (bIsStunned) return; // 판정 전에 내가 스턴 맞았으면 취소

	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector() * BodySlamRange;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(
		Hits, Start, End, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(BodySlamRadius),
		Params);

	TSet<AQUITCharacter*> AlreadyHit; // 한 사람이 두 번 맞지 않게
	for (const FHitResult& Hit : Hits)
	{
		AQUITCharacter* Victim = Cast<AQUITCharacter>(Hit.GetActor());
		if (!Victim || AlreadyHit.Contains(Victim)) continue;
		AlreadyHit.Add(Victim);

		if (Victim->IsRolling()) continue; // 구르는 중이면 안 맞음

		// 스턴 + 맞은 사람 사원증에 "몸통 박치기" 표시
		Victim->ApplyStun(BodySlamStunDuration, BodySlamStunName);

		if (AQTPlayerState* MyPlayerState = GetPlayerState<AQTPlayerState>())
		{
			MyPlayerState->auth_record_body_slam_hit();
		}

		// 사직서 떨어뜨리기는 GameMode(성은)가 처리
		if (AQTGameMode* GameMode = GetWorld()->GetAuthGameMode<AQTGameMode>())
		{
			GameMode->report_player_skill_hit(
				Cast<APlayerController>(GetController()),        // 친 사람
				Cast<APlayerController>(Victim->GetController())  // 맞은 사람
			);
		}

		OnBodySlamHit.Broadcast(this, Victim);
	}
}

// ===================== 스킬: 구르기 =====================

/** Space (내 컴퓨터) */
void AQUITCharacter::HandleRollPressed()
{
	if (!AreSkillsUnlocked()) { PrintSkillDebug(TEXT("구르기: 잠김 (사직서가 아직 안 풀림)")); return; }
	if (!bHasLetter) { PrintSkillDebug(TEXT("구르기: 사직서 없음 → 사용 불가")); return; }
	if (bIsStunned) { PrintSkillDebug(TEXT("구르기: 스턴 중")); return; }
	if (bIsRolling) { PrintSkillDebug(TEXT("구르기: 이미 구르는 중")); return; }

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LocalLastRollTime < RollCooldown) { PrintSkillDebug(TEXT("구르기: 쿨타임")); return; }
	LocalLastRollTime = Now;

	PrintSkillDebug(TEXT("구르기 발동"));

	// 내 화면 HUD에 구르기 쿨타임 표시 (승현 UI)
	if (UQuitHUDWidget* HUDWidget = GetMyHUDWidget())
	{
		HUDWidget->StartRollCooldown(RollCooldown);
	}

	// 누르고 있는 이동 방향으로 구르기. 이동 키를 안 누르고 있으면 앞으로
	FVector Dir = GetLastMovementInputVector();
	Dir.Z = 0.f;
	if (Dir.IsNearlyZero())
	{
		Dir = GetActorForwardVector();
	}
	Dir.Normalize();

	if (!HasAuthority())
	{
		Dash(Dir, RollDashSpeed, RollDashTime); // 클라 먼저 반응
	}

	Server_Roll(Dir);
}

/** 서버: 구르기 */
void AQUITCharacter::Server_Roll_Implementation(FVector_NetQuantizeNormal Direction)
{
	if (!CanRoll()) return;

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - ServerLastRollTime < RollCooldown - 0.1f) return;
	ServerLastRollTime = Now;

	Dash(Direction, RollDashSpeed, RollDashTime);
	Multicast_PlayMontage(RollMontage);

	bIsRolling = true;
	GetWorldTimerManager().SetTimer(RollTimer, this, &AQUITCharacter::EndRoll, RollDuration, false);
}

/** 구르기 끝 (서버) */
void AQUITCharacter::EndRoll()
{
	bIsRolling = false;
}

// ===================== 상태: 스턴 =====================

/** 스턴 걸기 (서버) */
void AQUITCharacter::ApplyStun(float Duration, const FText& StunName)
{
	if (!HasAuthority() || Duration <= 0.f) return;

	// 이미 더 긴 스턴이 남아 있으면 짧은 스턴으로 덮어쓰지 않음
	FTimerManager& TimerManager = GetWorldTimerManager();
	if (TimerManager.IsTimerActive(StunTimer) && TimerManager.GetTimerRemaining(StunTimer) >= Duration)
	{
		return;
	}

	bIsStunned = true;
	OnRep_IsStunned(); // 서버(호스트)는 OnRep이 자동으로 안 불리므로 직접 호출

	TimerManager.SetTimer(StunTimer, this, &AQUITCharacter::EndStun, Duration, false);

	// 맞은 사람 화면의 사원증에 스턴 표시 (그 사람 컴퓨터에서 실행됨)
	Client_ShowStun(StunName, Duration);

	OnStunned.Broadcast(this);
}

/** 스턴 끝 (서버) */
void AQUITCharacter::EndStun()
{
	bIsStunned = false;
	OnRep_IsStunned();

	// 사원증의 스턴 표시 끄기
	Client_ClearStun();
}

/** 스턴 상태 반영 (모든 컴퓨터) */
void AQUITCharacter::OnRep_IsStunned()
{
	if (bIsStunned)
	{
		GetCharacterMovement()->StopMovementImmediately();
	}
	UpdateMaxWalkSpeed();
	// 스턴 애니메이션은 애님 블루프린트에서 IsStunned()로 처리
}

// ===================== UI (승현 HUD) 연결 =====================

/** 내 화면의 게임 HUD 위젯 (내 캐릭터일 때만) */
UQuitHUDWidget* AQUITCharacter::GetMyHUDWidget() const
{
	if (!IsLocallyControlled()) return nullptr;

	const APlayerController* PC = Cast<APlayerController>(GetController());
	const AQuitHUD* QuitHUD = PC ? PC->GetHUD<AQuitHUD>() : nullptr;
	return QuitHUD ? QuitHUD->GetHUDWidget() : nullptr;
}

/** 스턴 맞은 사람 컴퓨터: 사원증에 스턴 표시 */
void AQUITCharacter::Client_ShowStun_Implementation(const FText& StunName, float Seconds)
{
	if (UQuitHUDWidget* HUDWidget = GetMyHUDWidget())
	{
		HUDWidget->ShowMyStun(StunName, Seconds);
	}
}

/** 스턴 풀린 사람 컴퓨터: 사원증 스턴 표시 끄기 */
void AQUITCharacter::Client_ClearStun_Implementation()
{
	if (UQuitHUDWidget* HUDWidget = GetMyHUDWidget())
	{
		HUDWidget->ClearMyStun();
	}
}

// ===================== 상태: 이동 속도 버프 =====================

/** 이동 속도 버프 · 디버프 (서버) */
void AQUITCharacter::ApplySpeedBuff(float Multiplier, float Duration)
{
	if (!HasAuthority() || Multiplier <= 0.f || Duration <= 0.f) return;

	SpeedMultiplier = Multiplier;
	OnRep_SpeedMultiplier(); // 서버(호스트)는 직접 호출

	// 같은 타이머에 다시 설정하면 이전 시간은 취소되고 새로 시작
	GetWorldTimerManager().SetTimer(SpeedBuffTimer, this, &AQUITCharacter::EndSpeedBuff, Duration, false);
}

/** 속도 버프 끝 (서버) */
void AQUITCharacter::EndSpeedBuff()
{
	SpeedMultiplier = 1.f;
	OnRep_SpeedMultiplier();
}

/** 속도 배율 반영 (모든 컴퓨터) */
void AQUITCharacter::OnRep_SpeedMultiplier()
{
	UpdateMaxWalkSpeed();
}

/** 실제 이동 속도 계산: 스턴이면 0, 아니면 기본 속도 × 배율 */
void AQUITCharacter::UpdateMaxWalkSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = bIsStunned ? 0.f : RunSpeed * SpeedMultiplier;
}

// ===================== 외형: 셔츠 색 =====================

/** 셔츠 색 바꾸기 (각 컴퓨터. 승현 님 HUD가 자리 색으로 호출) */
void AQUITCharacter::SetShirtColor(FLinearColor NewColor)
{
	// 같은 색이면 할 일 없음 (HUD가 0.1초마다 부름)
	if (bHasShirtColor && CurrentShirtColor.Equals(NewColor))
	{
		return;
	}

	// 처음 한 번: 셔츠 슬롯 머티리얼을 색을 바꿀 수 있는 복사본으로 바꿈
	if (!ShirtMaterial)
	{
		ShirtMaterial = GetMesh()->CreateDynamicMaterialInstance(ShirtMaterialIndex);
		if (!ShirtMaterial)
		{
			return; // 슬롯 번호가 틀렸거나 머티리얼이 비어 있음
		}
	}

	ShirtMaterial->SetVectorParameterValue(ShirtColorParameterName, NewColor);
	CurrentShirtColor = NewColor;
	bHasShirtColor = true;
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
	Params.bTraceComplex = true;  // 충돌 모양이 없는 아이템 메시도 감지되도록 메시 모양 그대로 검사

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

/** 서버: 사직서 줍기 시도 → 성은 님 GameMode에서 실제 줍기 처리 */
void AQUITCharacter::server_try_pick_letter_Implementation(AActor* in_letter_actor)
{
	if (!IsInPickupRange(in_letter_actor)) return;
	if (!in_letter_actor->ActorHasTag(LetterTag)) return;

	// 실제 줍기 판정 · 보유자 기록은 GameMode(성은)
	if (AQTGameMode* GameMode = GetWorld()->GetAuthGameMode<AQTGameMode>())
	{
		GameMode->try_pick_letter(Cast<APlayerController>(GetController()), in_letter_actor);
	}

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