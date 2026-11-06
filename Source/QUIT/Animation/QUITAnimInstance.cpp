// QUITAnimInstance.cpp

#include "QUITAnimInstance.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"


void UQUITAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());
}


void UQUITAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	
	if (!OwnerCharacter)
	{
		OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());
		if (!OwnerCharacter) return;
	}

	
	Speed = OwnerCharacter->GetVelocity().Size2D();
	
	bShouldMove = Speed > 3.f;
	bIsInAir = OwnerCharacter->GetCharacterMovement()->IsFalling();
}