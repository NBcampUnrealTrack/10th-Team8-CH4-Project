// QuitElevatorTransitionWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitElevatorTransitionWidget.generated.h"

class UTextBlock;
class USoundBase;

/** 엘리베이터 이동 단계 (코드 안에서만 쓴다) */
enum class EQuitMovePhase : uint8
{
	None,       // 이동 안 함
	FadingOut,  // 화면이 어두워지는 중
	Dark,       // 다 어두워짐. 도착을 기다리는 중
	FadingIn    // 다시 밝아지는 중
};

/**
 * 엘리베이터 이동 연출 (WBP_HUD_ElevatorTransition의 부모, 담당: UI 파트)
 * - 층을 고르면(StartMove) 게임 화면이 짧게 어두워진다.
 * - 다 어두워지면 OnScreenDark로 알린다. HUD는 이때 고른 층을 방송하고, 서버가 캐릭터를 그 층으로 순간이동시킨다. (어두워서 안 보임)
 * - 도착을 알리면(NotifyArrived) 화면이 다시 밝아지면서 가운데에 "1층 로비 · 정문" 카드를 잠깐 보여 준다.
 * - 화면 어둡게 하기는 카메라 페이드(PlayerCameraManager)로 한다. 게임 화면만 어두워지고 HUD(시계 · 게이지)는 그대로 보인다.
 * - 다 어두워진 뒤에도 도착 소식이 MaxDarkTime 동안 안 오면 카드 없이 다시 밝아진다. (이동이 거절됐을 때 화면이 계속 까맣게 남지 않게)
 * - 층 번호: 0 = 지하 1층, 1 = 1층, 2 = 2층, 3 = 3층
 */
UCLASS(Abstract)
class QUIT_API UQuitElevatorTransitionWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 이동을 시작한다. 게임 화면을 어둡게 하고, 다 어두워지면 OnScreenDark를 부른 뒤 도착(NotifyArrived)을 기다린다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void StartMove();

	/** 도착했다고 알린다. 다 어두워진 뒤에 밝아지면서 도착 층 카드를 보여 준다. (이동 중이 아니면 무시) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void NotifyArrived(int32 FloorIndex);

	/** 도착 층 카드만 바로 보여 준다. (예: "1층 로비 · 정문") */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowArrival(int32 FloorIndex);

	/** 도착 층 카드를 바로 지운다. (엘리베이터 창을 다시 열 때 카드가 창을 가리지 않게) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void HideArrival();

	/** 이동 중(어두워지는 중 · 어두움 · 밝아지는 중)이면 true */
	UFUNCTION(BlueprintPure, Category = "Quit|UI")
	bool IsMoving() const;

	/** 화면이 다 어두워진 순간 불린다. (C++ 전용. HUD가 연결해 두고, 이때 고른 층을 텔레포트하는 쪽에 알린다) */
	FSimpleDelegate OnScreenDark;

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 카드를 보여 주고, 게임에서는 숨겨 둔다. */
	virtual void NativePreConstruct() override;

	/** 이동 단계와 카드가 사라지는 시간을 센다. (보일 때만 돈다) */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 도착 층 카드 (어두운 둥근 상자). WBP 안 이름: ArrivalCard */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ArrivalCard;

	/** 층 이름 "1층" (Black Han Sans, 노랑). WBP 안 이름: ArrivalFloorText */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ArrivalFloorText;

	/** 장소 "로비 · 정문" (IBM Plex, 밝은 회색). WBP 안 이름: ArrivalPlaceText */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ArrivalPlaceText;

	/** 층마다 카드에 쓸 장소 (배열 0번 = B1, 1 = 1층, 2 = 2층, 3 = 3층). 비어 있으면 층 이름만 보인다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TArray<FText> PlaceNames = {
		FText::FromString(TEXT("서버실 · 방송실 · 창고")),
		FText::FromString(TEXT("로비 · 정문")),
		FText::FromString(TEXT("사무실 · 탕비실")),
		FText::FromString(TEXT("부장실 · 회의실"))
	};

	/** 화면이 어두워지는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float FadeOutTime = 0.25f;

	/** 다 어두워진 뒤 최소한 이만큼은 어둡게 둔다(초). 층이 바로 바뀌어도 이동한 느낌이 나게 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float MinDarkTime = 0.15f;

	/** 다 어두워진 뒤 도착 소식을 기다리는 최대 시간(초). 넘으면 카드 없이 밝아진다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.1"))
	float MaxDarkTime = 2.f;

	/** 다시 밝아지는 데 걸리는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float FadeInTime = 0.35f;

	/** 도착 카드를 그대로 보여 주는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float CardHoldTime = 1.6f;

	/** 도착 카드가 흐려지며 사라지는 시간(초) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0.0"))
	float CardFadeTime = 0.3f;

	/** 어두워질 때 색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor FadeColor = FLinearColor::Black;

	/** 이동을 시작할 때 소리 (문 닫힘 · 띵). 비워 두면 소리 없음 (11/18 UI 효과음 때 넣기) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TObjectPtr<USoundBase> MoveSound;

	/** 도착할 때 소리. 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	TObjectPtr<USoundBase> ArrivalSound;

	/** 디자이너 미리보기: 도착 카드 보이기. WBP_HUD에 놓은 것은 꺼 두면 HUD 디자이너를 안 가린다. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewArrival = true;

	/** 디자이너 미리보기: 몇 층 카드를 보일지 (0 = B1 ~ 3 = 3층) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0", ClampMax = "3"))
	int32 PreviewFloor = 1;

private:
	/** 카메라 페이드를 지금 어두운 정도에서 ToAlpha까지 Duration초 동안 바꾼다. (1 = 다 어두움) */
	void FadeCameraTo(float ToAlpha, float Duration, bool bHoldWhenFinished);

	/** 카드 투명도를 바꾼다. 0이면 숨긴다. */
	void SetCardOpacity(float Opacity);

	/** 소리를 2D로 낸다. (비어 있으면 아무것도 안 함) */
	void PlayUISound(USoundBase* Sound);

	/** 층 번호를 글자로 (0 → "지하 1층", 2 → "2층") */
	static FText GetFloorLabel(int32 FloorIndex);

	/** 지금 이동 단계 */
	EQuitMovePhase Phase = EQuitMovePhase::None;

	/** 지금 단계에 들어온 뒤 지난 시간(초) */
	float PhaseTime = 0.f;

	/** 도착 소식을 받았는지 · 몇 층인지 */
	bool bArrived = false;
	int32 ArrivedFloor = INDEX_NONE;

	/** 카드가 나타난 뒤 지난 시간(초). 0보다 작으면 카드가 안 보이는 중 */
	float CardTime = -1.f;
};
