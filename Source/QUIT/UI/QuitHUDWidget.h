// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/QuitUserWidget.h"          
#include "QuitHUDWidget.generated.h" 

/*
  게임 중 화면 전체 위젯 (WBP_HUD의 부모, 담당: UI 파트)
  - 남은 시간, 현재 층, 분노 게이지, 인벤토리 같은 칸을 BindWidget으로 하나씩 붙일 예정
  - 값은 SetAnger(75)처럼 Set 함수로 받아서 화면을 바꾼다.
*/

UCLASS()
class QUIT_API UQuitHUDWidget : public UQuitUserWidget
{
	GENERATED_BODY()
	
};
