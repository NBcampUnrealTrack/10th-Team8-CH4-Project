#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "QTGameMode.generated.h"

UCLASS()
class QUIT_API AQTGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQTGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;
};
