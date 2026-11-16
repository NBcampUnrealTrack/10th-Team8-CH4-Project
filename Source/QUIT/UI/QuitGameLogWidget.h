// QuitGameLogWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "UI/QuitGameLogRowWidget.h"   // FQuitLogEntry를 쓰려고
#include "QuitGameLogWidget.generated.h"

/**
 * HUD 오른쪽 위 "게임 로그" 칸 (WBP_HUD_GameLog의 부모, 담당: UI 파트)
 * - AddLog로 한 줄씩 넣는다. 새 로그가 맨 위에 오고, 아래로 갈수록 조금씩 흐려진다.
 * - 최근 5줄만 보여 준다. 6번째가 들어오면 가장 오래된 줄이 빠진다.
 */
UCLASS(Abstract)
class QUIT_API UQuitGameLogWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 로그를 한 줄 추가한다. (새 줄이 맨 위) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void AddLog(const FQuitLogEntry& Entry);

	/** 로그를 모두 지운다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearLog();

protected:
	/** 디자이너에서는 5줄을 다 켜서 줄마다 넣은 Preview 값을 보여 주고, 게임은 빈 상태로 시작한다. */
	virtual void NativePreConstruct() override;

	/** 맨 위 줄 = 가장 새 로그 (WBP 안 이름: Row1, WBP_HUD_LogRow) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGameLogRowWidget> Row1;

	/** 두 번째 줄 (WBP 안 이름: Row2) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGameLogRowWidget> Row2;

	/** 세 번째 줄 (WBP 안 이름: Row3) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGameLogRowWidget> Row3;

	/** 네 번째 줄 (WBP 안 이름: Row4) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGameLogRowWidget> Row4;

	/** 맨 아래 줄 = 가장 오래된 로그 (WBP 안 이름: Row5) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UQuitGameLogRowWidget> Row5;

	/** 한 줄 내려갈 때마다 줄어드는 불투명도 (0.06이면 1 → 0.94 → 0.88 → 0.82 → 0.76) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0", ClampMax = "0.2"))
	float FadePerRow = 0.06f;

	/** 로그가 한 줄 들어올 때 소리 (영수증 찍히는 소리). 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> AddSound;

private:
	/** Entries 내용대로 Row1 ~ Row5를 다시 채운다. */
	void Refresh();

	/** Row1 ~ Row5를 위에서부터 순서대로 돌려준다. */
	TArray<UQuitGameLogRowWidget*> GetRows() const;

	/** 몇 번째 줄인지에 따른 불투명도 */
	float GetRowOpacity(int32 Index) const;

	/** 지금 보여 주는 로그. 0번이 가장 새 것 */
	TArray<FQuitLogEntry> Entries;

	/** 최대 줄 수 (Row1 ~ Row5 개수와 같아야 한다) */
	static constexpr int32 MaxRows = 5;
};