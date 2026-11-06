// QUITCharacter.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "QUITCharacter.generated.h"

class UCameraComponent;
class UInputMappingContext;
class UInputAction;


UCLASS()
class QUIT_API AQUITCharacter : public ACharacter
{
	GENERATED_BODY()

public:

	AQUITCharacter();

protected:

	virtual void OnConstruction(const FTransform& Transform) override;


	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;


	virtual void PawnClientRestart() override;


	void Move(const FInputActionValue& Value);


	void Look(const FInputActionValue& Value);

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FirstPersonCamera;


	UPROPERTY(EditAnywhere, Category = "QUIT|Camera")
	float EyeHeight = 64.f;

	UPROPERTY(EditAnywhere, Category = "QUIT|Camera")
	float EyeForwardOffset = 10.f;


	UPROPERTY(EditAnywhere, Category = "QUIT|Move")
	float RunSpeed = 600.f;


	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;


	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;
};