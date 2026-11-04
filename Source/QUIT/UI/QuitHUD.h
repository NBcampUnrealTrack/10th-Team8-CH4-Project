// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "QuitHUD.generated.h"

/**
  QUIT의 HUD 매니저 (담당: UI 파트)
  - 내 화면에 띄울 UI 위젯을 만들고 들고 있는다.
  - 마우스 커서와 입력 모드(게임 조작 ↔ UI 클릭)를 바꾸는 함수를 제공한다.
  - HUD는 로컬 플레이어(이 컴퓨터에서 조작하는 플레이어)에게만 생긴다.
    리슨 서버의 방장 컴퓨터에도 HUD는 방장 것 하나뿐이다.
 
  사용법: BP_QuitHUD의 HUDWidgetClass에 WBP_HUD를 넣고,
          GameMode의 HUD Class를 BP_QuitHUD로 지정한다.
 */
UCLASS()
class QUIT_API AQuitHUD : public AHUD
{
	GENERATED_BODY()

public:
	/** 게임 조작 모드: 커서를 숨기고 입력을 게임에만 보낸다. (창을 닫을 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetGameInputMode();

	/** UI 조작 모드: 커서를 보이고 UI 클릭을 받는다. 이동 같은 게임 입력도 계속 받는다.
	 *  (엘리베이터 · 메신저 창을 열 때) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetUIInputMode();

	/** 지금 화면에 떠 있는 게임 HUD 위젯. 아직 안 만들어졌으면 nullptr */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	UQuitHUDWidget* GetHUDWidget() const { return HUDWidget; }

protected:
	virtual void BeginPlay() override;

	/** 게임이 시작되면 만들 HUD 위젯 클래스. BP_QuitHUD에서 WBP_HUD를 넣는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Quit|UI")
	TSubclassOf<UQuitHUDWidget> HUDWidgetClass;

private:
	/** 만들어 둔 HUD 위젯. UPROPERTY로 들고 있어야 가비지 컬렉션에 지워지지 않는다. */
	UPROPERTY()
	TObjectPtr<UQuitHUDWidget> HUDWidget;
};
