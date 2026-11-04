#include "UI/QuitHUD.h"
#include "UI/QuitHUDWidget.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"

void AQuitHUD::BeginPlay()
{
	Super::BeginPlay();

	// 이 HUD를 가진 플레이어 컨트롤러
	APlayerController* PC = GetOwningPlayerController();

	// HUD는 원래 로컬 플레이어에게만 생기지만,
	// 리슨 서버에서 다른 플레이어 몫의 위젯이 생기지 않도록 한 번 더 막는다.
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	// BP_QuitHUD에 WBP_HUD를 안 넣었으면 로그로 알리고 끝낸다.
	if (!HUDWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("AQuitHUD: HUDWidgetClass is empty. Set it in BP_QuitHUD."));
		return;
	}

	// 위젯을 만들어 화면에 붙인다. 위젯의 주인은 내 플레이어 컨트롤러.
	HUDWidget = CreateWidget<UQuitHUDWidget>(PC, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToViewport();
	}

	// 게임은 게임 조작 모드로 시작한다.
	SetGameInputMode();
}

void AQuitHUD::SetGameInputMode()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 게임에만 보내고, 커서는 숨긴다.
	PC->SetInputMode(FInputModeGameOnly());
	PC->SetShowMouseCursor(false);
}

void AQuitHUD::SetUIInputMode()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}

	// 입력은 게임과 UI 둘 다 받고, 커서는 보인다.
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 마우스를 게임 창 안에 가두지 않음
	InputMode.SetHideCursorDuringCapture(false);                        // 클릭하는 동안에도 커서를 숨기지 않음
	PC->SetInputMode(InputMode);
	PC->SetShowMouseCursor(true);
}