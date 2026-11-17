// QUITBossCharacter.cpp

#include "AI/QUITBossCharacter.h"

#include "AI/QUITBossAIController.h"
#include "Character/QUITCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "FrameWork/QTPlayerState.h"

/** 생성자: AI 컨트롤러 · 회전 · 메시 · 속도 · 태그 · 층 위치 */
AQUITBossCharacter::AQUITBossCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	// 레벨에 배치하거나 스폰되면 자동으로 부장 AI 컨트롤러가 조종
	AIControllerClass = AQUITBossAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// AI는 이동하는 방향으로 몸을 돌림
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;

	// 잔소리 스턴 이름 기본값 (BP에서 바꿀 수 있음)
	NagStunName = NSLOCTEXT("QUIT", "NagStun", "잔소리 스턴");

	// UI(승현)가 부장을 찾을 때 쓰는 태그. BP에 따로 안 달아도 자동으로 붙음
	Tags.Add(TEXT("QuitBoss"));

	// 발이 캡슐 바닥, 앞(X축)을 보도록 (캐릭터 에셋에 따라 BP에서 조절)
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	// MainMap 층별 바닥 가운데 (0 = B1 ~ 3 = 3층). 승현 님 HUD와 같은 값. 층이 Y축으로 나란히 있음
	FloorCenters = {
		FVector(-8.0, -9078.0, 0.0),
		FVector(-8.0, -2888.0, 0.0),
		FVector(-8.0, 3164.0, 0.0),
		FVector(-8.0, 9504.0, 0.0)
	};
}

void AQUITBossCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AQUITBossCharacter, bIsSugarStunned);
}

// ===================== 추적 · 잡기 =====================

/** 쫓을 수 있는 회사원인지: 유효 + 스턴 아님 + 최근에 안 잡음 */
bool AQUITBossCharacter::CanTarget(AQUITCharacter* Player) const
{
	if (!IsValid(Player) || Player->IsStunned()) return false;

	if (const float* LastTime = LastCatchTimes.Find(Player))
	{
		if (GetWorld()->GetTimeSeconds() - *LastTime < RecatchCooldown)
		{
			return false;
		}
	}
	return true;
}

/** 잡기: 잔소리 스턴(사원증에 이름 표시) + 잡은 시각 기록 */
void AQUITBossCharacter::CatchPlayer(AQUITCharacter* Player)
{
	if (!HasAuthority() || !IsValid(Player)) return;

	Player->ApplyStun(NagStunDuration, NagStunName);
	if (AQTPlayerState* VictimPlayerState = Player->GetPlayerState<AQTPlayerState>())
	{
		VictimPlayerState->auth_record_boss_stun_received();
	}
	LastCatchTimes.Add(Player, GetWorld()->GetTimeSeconds());

	PrintBossDebug(FString::Printf(TEXT("부장: %s 잡음! 잔소리 %.0f초"), *Player->GetName(), NagStunDuration));
	// TODO: "일 잘하고 있죠?" 대사 · 잔소리 말풍선 연출은 나중에
}

/** 추적 · 순찰 속도 전환 (사직서 모드면 배율 적용) */
void AQUITBossCharacter::SetChasing(bool bChasing)
{
	bIsChasing = bChasing;

	const float BaseSpeed = bChasing ? ChaseSpeed : PatrolSpeed;
	const float Multiplier = bLetterRush ? LetterSpeedMultiplier : 1.f;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed * Multiplier;
}

// ===================== 사직서 모드 =====================

/** 사직서 들고 있는 회사원 찾기 (맵의 회사원을 다 확인) */
AQUITCharacter* AQUITBossCharacter::FindLetterHolder() const
{
	for (TActorIterator<AQUITCharacter> It(GetWorld()); It; ++It)
	{
		AQUITCharacter* Player = *It;
		if (IsValid(Player) && Player->HasLetter())
		{
			return Player;
		}
	}
	return nullptr;
}

/** 사직서 모드 시작 (한 번만) */
void AQUITBossCharacter::StartLetterRush()
{
	if (!HasAuthority() || bLetterRush) return;

	bLetterRush = true;
	SetChasing(bIsChasing); // 지금 상태 그대로 속도만 다시 계산

	PrintBossDebug(FString::Printf(TEXT("부장: 사직서 모드! 속도 x%.2f"), LetterSpeedMultiplier));
}

// ===================== 순찰 =====================

/** 다음 순찰 위치 (층 이동 예약 → 엘리베이터, 아니면 지금 층 순찰 지점) */
bool AQUITBossCharacter::GetNextPatrolLocation(FVector& OutLocation)
{
	const int32 CurrentFloor = GetCurrentFloor();

	// 1) 한 층에 충분히 있었으면 사람 많은 층 확인 → 다른 층이면 예약 (같으면 무시됨)
	if (!HasPendingFloor() && GetWorld()->GetTimeSeconds() - FloorArrivedTime >= MinFloorStayTime)
	{
		RequestFloor(FindBusiestFloor());
	}

	// 2) 층 이동 예약이 있으면 지금 층 엘리베이터로
	if (HasPendingFloor() && GetElevatorLocation(CurrentFloor, OutLocation))
	{
		return true;
	}

	// 3) 지금 층 순찰 지점을 순서대로 (비었거나 다른 층 지점은 건너뜀)
	for (int32 Tries = 0; Tries < PatrolPoints.Num(); ++Tries)
	{
		AActor* Point = PatrolPoints[PatrolIndex % PatrolPoints.Num()];
		PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();

		if (!IsValid(Point)) continue;
		if (CurrentFloor != INDEX_NONE && GetFloorAt(Point->GetActorLocation()) != CurrentFloor) continue;

		OutLocation = Point->GetActorLocation();
		return true;
	}

	// 4) 이 층에 순찰 지점이 없으면 엘리베이터 앞에라도 가 있음
	return GetElevatorLocation(CurrentFloor, OutLocation);
}

// ===================== 층 이동 (엘리베이터) =====================

/** 위치가 몇 층인지: 층 가운데 점 중 가장 가까운 점 (X · Y만) */
int32 AQUITBossCharacter::GetFloorAt(const FVector& Location) const
{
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

/** 회사원이 가장 많은 층 (같으면 지금 층) */
int32 AQUITBossCharacter::FindBusiestFloor() const
{
	TArray<int32> Counts;
	Counts.Init(0, FloorCenters.Num());

	for (TActorIterator<AQUITCharacter> It(GetWorld()); It; ++It)
	{
		const int32 Floor = GetFloorAt(It->GetActorLocation());
		if (Counts.IsValidIndex(Floor))
		{
			++Counts[Floor];
		}
	}

	// 지금 층을 기준으로 두고, 확실히 더 많은 층이 있을 때만 바꿈
	const int32 CurrentFloor = GetCurrentFloor();
	int32 BestFloor = CurrentFloor;
	int32 BestCount = Counts.IsValidIndex(CurrentFloor) ? Counts[CurrentFloor] : -1;

	for (int32 Floor = 0; Floor < Counts.Num(); ++Floor)
	{
		if (Counts[Floor] > BestCount)
		{
			BestCount = Counts[Floor];
			BestFloor = Floor;
		}
	}
	return BestFloor;
}

/** 층 이동 예약 */
void AQUITBossCharacter::RequestFloor(int32 Floor)
{
	if (!HasAuthority()) return;

	// 지금 층이면 예약 취소 (예: 쫓던 사람이 이 층으로 돌아옴)
	if (Floor == GetCurrentFloor())
	{
		PendingFloor = INDEX_NONE;
		return;
	}

	// 엘리베이터 지점이 없는 층은 못 감
	FVector Dummy;
	if (!GetElevatorLocation(Floor, Dummy)) return;

	if (PendingFloor == Floor) return;
	PendingFloor = Floor;

	PrintBossDebug(FString::Printf(TEXT("부장: %d층 → %d층 이동 예약 (0 = B1)"), GetCurrentFloor(), Floor));
}

/** 그 층 엘리베이터 지점 위치 */
bool AQUITBossCharacter::GetElevatorLocation(int32 Floor, FVector& OutLocation) const
{
	if (!FloorElevatorPoints.IsValidIndex(Floor)) return false;

	const AActor* Point = FloorElevatorPoints[Floor];
	if (!IsValid(Point)) return false;

	OutLocation = Point->GetActorLocation();
	return true;
}

/** 엘리베이터 앞에 오면 예약한 층으로 순간이동 */
bool AQUITBossCharacter::TryUseElevator()
{
	if (!HasAuthority() || !HasPendingFloor() || bIsSugarStunned) return false;

	const int32 CurrentFloor = GetCurrentFloor();

	// 이미 그 층이면 예약 끝
	if (PendingFloor == CurrentFloor)
	{
		PendingFloor = INDEX_NONE;
		return false;
	}

	// 지금 층 엘리베이터 앞인지
	FVector Here;
	if (!GetElevatorLocation(CurrentFloor, Here))
	{
		PendingFloor = INDEX_NONE; // 이 층엔 엘리베이터 지점이 없어서 못 감
		return false;
	}
	if (FVector::Dist2D(GetActorLocation(), Here) > ElevatorUseRadius) return false;

	// 도착할 층 엘리베이터 앞
	FVector There;
	if (!GetElevatorLocation(PendingFloor, There))
	{
		PendingFloor = INDEX_NONE;
		return false;
	}

	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}

	// Target Point는 바닥에 놓으니 캡슐 반 높이만큼 올려서 이동 (바닥에 안 박히게)
	const FVector Destination = There + FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (!TeleportTo(Destination, GetActorRotation()))
	{
		return false; // 도착 자리가 막혀 있음 → 다음에 다시 시도
	}

	const int32 ArrivedFloor = PendingFloor;
	PendingFloor = INDEX_NONE;
	FloorArrivedTime = GetWorld()->GetTimeSeconds();
	SetChasing(false); // 도착하면 일단 순찰 속도 (쫓을 사람이 있으면 서비스가 바로 다시 올림)

	PrintBossDebug(FString::Printf(TEXT("부장: 엘리베이터로 %d층 도착 (0 = B1)"), ArrivedFloor));
	return true;
}

// ===================== 간식 (혈당 스파이크) =====================

/** 간식 먹이기 (서버) */
bool AQUITBossCharacter::ApplySugarStun()
{
	if (!HasAuthority()) return false;

	const float Now = GetWorld()->GetTimeSeconds();
	if (bIsSugarStunned || Now < SugarImmuneUntil)
	{
		PrintBossDebug(TEXT("부장: 간식 안 통함 (스턴 중이거나 면역)"));
		return false;
	}

	bIsSugarStunned = true;
	SugarImmuneUntil = Now + SugarStunDuration + SugarImmuneDuration;
	SetChasing(false);

	if (AQUITBossAIController* BossAI = Cast<AQUITBossAIController>(GetController()))
	{
		BossAI->SetSugarStunned(true); // BT에 알려서 멈추게 함
	}

	GetWorldTimerManager().SetTimer(SugarStunTimer, this, &AQUITBossCharacter::EndSugarStun, SugarStunDuration, false);

	PrintBossDebug(FString::Printf(TEXT("부장: 혈당 스파이크! %.0f초 멍"), SugarStunDuration));
	return true;
}

/** 혈당 스턴 끝 (서버) */
void AQUITBossCharacter::EndSugarStun()
{
	bIsSugarStunned = false;

	if (AQUITBossAIController* BossAI = Cast<AQUITBossAIController>(GetController()))
	{
		BossAI->SetSugarStunned(false);
	}

	PrintBossDebug(TEXT("부장: 혈당 스턴 끝"));
}

/** 테스트용 화면 메시지 */
void AQUITBossCharacter::PrintBossDebug(const FString& Message) const
{
	if (bDebugBossLog && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan, Message);
	}
}