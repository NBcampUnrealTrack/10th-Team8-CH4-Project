// QUITAnimInstance.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "QUITAnimInstance.generated.h"

class ACharacter;

UCLASS()
class QUIT_API UQUITAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:

	virtual void NativeInitializeAnimation() override;


	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:

	UPROPERTY(BlueprintReadOnly, Category = "QUIT|Anim")
	float Speed = 0.f;

	
	UPROPERTY(BlueprintReadOnly, Category = "QUIT|Anim")
	bool bShouldMove = false;


	UPROPERTY(BlueprintReadOnly, Category = "QUIT|Anim")
	bool bIsInAir = false;

private:

	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;
};