// QuitPostItWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitTodoRowWidget.h"   // FQuitTodoEntry를 쓰려고
#include "QuitPostItWidget.generated.h"

class UDynamicEntryBox;
class UQuitTodoTabWidget;

/**
 * HUD 왼쪽 포스트잇 "오늘의 할 일" (WBP_HUD_PostIt의 부모, 담당: UI 파트)
 * - 머리줄의 층 탭(B1 · 1층 · 2층 · 3층) 중 지금 보여 주는 층에 빨간 동그라미를 친다.
 * - 그 층 미션을 받은 수만큼 줄로 만든다. 층마다 미션 수가 달라서 Dynamic Entry Box를 쓴다.
 */
UCLASS(Abstract)
class QUIT_API UQuitPostItWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 포스트잇 내용을 바꾼다. FloorIndex 층 탭에 동그라미를 치고, 그 층 미션을 위에서부터 보여 준다.
	 *  (층 번호: 0 = B1, 1 = 1층, 2 = 2층, 3 = 3층) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetTodoList(int32 FloorIndex, const TArray<FQuitTodoEntry>& Entries);

protected:
	/** 게임에서는 동그라미 없이, 미션 줄 없이 시작한다. */
	virtual void NativePreConstruct() override;

	/** 미션 줄 목록. 줄은 코드가 만든다. (WBP 안 이름: TodoList, Dynamic Entry Box) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UDynamicEntryBox> TodoList;

	/** "B1" 탭 (WBP 안 이름: TabB1, WBP_HUD_TodoTab) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> TabB1;

	/** "1층" 탭 (WBP 안 이름: Tab1F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> Tab1F;

	/** "2층" 탭 (WBP 안 이름: Tab2F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> Tab2F;

	/** "3층" 탭 (WBP 안 이름: Tab3F) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitTodoTabWidget> Tab3F;

private:
	/** FloorIndex 탭에만 동그라미를 친다. (범위 밖 숫자면 전부 끈다) */
	void SetFloorTab(int32 FloorIndex);
};