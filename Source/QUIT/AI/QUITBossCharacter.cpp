// QUITBossCharacter.cpp

#include "AI/QUITBossCharacter.h"

#include "AI/QUITBossAIController.h"
#include "Character/QUITCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"

/** 생성자: AI 컨트롤러 · 회전 · 메시 · 속도 · 태그 */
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
	LastCatchTimes.Add(Player, GetWorld()->GetTimeSeconds());

	PrintBossDebug(FString::Printf(TEXT("부장: %s 잡음! 잔소리 %.0f초"), *Player->GetName(), NagStunDuration));
	// TODO: "일 잘하고 있죠?" 대사 · 잔소리 말풍선 연출은 나중에
}

/** 추적 · 순찰 속도 전환 */
void AQUITBossCharacter::SetChasing(bool bChasing)
{
	GetCharacterMovement()->MaxWalkSpeed = bChasing ? ChaseSpeed : PatrolSpeed;
}

// ===================== 순찰 =====================

/** 다음 순찰 지점 (순서대로, 끝나면 처음으로) */
bool AQUITBossCharacter::GetNextPatrolLocation(FVector& OutLocation)
{
	// 비어 있거나 지워진 지점은 건너뜀
	for (int32 Tries = 0; Tries < PatrolPoints.Num(); ++Tries)
	{
		AActor* Point = PatrolPoints[PatrolIndex % PatrolPoints.Num()];
		PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();

		if (IsValid(Point))
		{
			OutLocation = Point->GetActorLocation();
			return true;
		}
	}
	return false;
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