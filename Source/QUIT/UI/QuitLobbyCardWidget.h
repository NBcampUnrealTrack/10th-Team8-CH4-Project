// QuitLobbyCardWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitLobbyCardWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UWidget;

/** 로비 사원증 카드 한 장에 넣을 값 (참가자 한 명) */
USTRUCT(BlueprintType)
struct FQuitLobbyPlayer
{
	GENERATED_BODY()

	/** 닉네임 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FText PlayerName;

	/** 자리 번호 (1 ~ 4). 사원증 머리의 "1번 자리" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI", meta = (ClampMin = "1"))
	int32 SeatNumber = 1;

	/** 자리 색. 사원증 머리 · 목걸이 집게 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	FLinearColor SeatColor = FLinearColor(FColor(61, 123, 240));

	/** 나면 true → "나" 꼬리표 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bIsMe = false;

	/** 방장이면 true → "방장" 꼬리표 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bIsHost = false;

	/** 준비했으면 true → "준비 완료" 도장, 아니면 "대기 중" 도장 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quit|UI")
	bool bReady = false;
};

/**
 * 로비 사원증 카드 한 장 (WBP_Lobby_Card의 부모, 담당: UI 파트)
 * - 목걸이 집게(자리 색) + 사원증(머리 = 자리 색, 사진, 닉네임, "나" · "방장" 꼬리표) + 아래 도장("준비 완료" / "대기 중")
 * - SetPlayer로 참가자를, SetEmpty로 빈 자리를 보여 준다. 빈 자리는 회색 + 흐리게
 * - 로비 화면(UQuitLobbyWidget)이 CardRow 안의 카드 4장을 1번 자리부터 순서대로 채운다.
 */
UCLASS(Abstract)
class QUIT_API UQuitLobbyCardWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 참가자 한 명을 보여 준다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetPlayer(const FQuitLobbyPlayer& Player);

	/** 빈 자리를 보여 준다. (아직 아무도 안 들어온 자리) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetEmpty(int32 SeatNumber);

protected:
	/** 디자이너: 미리보기 값으로 칠한다. 게임: 아무것도 안 한다. (로비 화면이 채운다) */
	virtual void NativePreConstruct() override;

	/** "준비 완료" 도장이 카드에 닿는 순간: 쾅 소리 + 살짝 튕김 */
	virtual void OnMotionFinished(UWidget* Target) override;

	/** 목걸이 집게. 자리 색으로 칠한다. (WBP 안 이름: Clip) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Clip;

	/** 사원증 머리. 자리 색으로 칠한다. (WBP 안 이름: CardHeader) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> CardHeader;

	/** "1번 자리" (WBP 안 이름: SeatText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SeatText;

	/** 닉네임 (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** "나" 꼬리표 (WBP 안 이름: MeBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MeBadge;

	/** "방장" 꼬리표 (WBP 안 이름: HostBadge) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HostBadge;

	/** "준비 완료" 도장 (WBP 안 이름: ReadyStamp) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ReadyStamp;

	/** "대기 중" 도장 (WBP 안 이름: WaitingStamp) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> WaitingStamp;

	/** 자리 글자 형식. {0} = 자리 번호 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText SeatFormat = FText::FromString(TEXT("{0}번 자리"));

	/** 빈 자리일 때 닉네임 칸 글자 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText EmptyName = FText::FromString(TEXT("빈 자리"));

	/** 닉네임 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NameColor = FLinearColor(FColor(30, 34, 40));

	/** 빈 자리 닉네임 글자색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor EmptyNameColor = FLinearColor(FColor(142, 135, 122));

	/** 빈 자리 머리 · 집게 색 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor EmptyColor = FLinearColor(FColor(185, 178, 164));

	/** 빈 자리 카드 불투명도 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "0", ClampMax = "1"))
	float EmptyOpacity = 0.55f;

	/** "준비 완료" 도장 기울기(도). 카드마다 다르게 주면 손으로 찍은 느낌이 난다. (시안: 1번 -5 · 2번 3 · 3번 -3)
	 *  WBP_Lobby에 놓은 카드마다 Details에서 바꾼다. */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	float ReadyStampAngle = -4.f;

	/** "준비 완료" 도장이 찍힐 때 소리. 대기 중이던 사람이 준비했을 때만 낸다. 비워 두면 소리 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Sound")
	TObjectPtr<USoundBase> ReadySound;

	/** 디자이너 미리보기: 빈 자리로 보기. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	bool bPreviewEmpty = false;

	/** 디자이너 미리보기 값. 이름이 비어 있으면 "TIL장인" */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Preview")
	FQuitLobbyPlayer PreviewPlayer;

private:
	/** 보이기(클릭은 통과시킴) / 자리까지 비우기. 꼬리표는 줄 안에 있어서 숨기면 옆 꼬리표가 앞으로 온다. */
	static void SetShown(UWidget* Widget, bool bShow);

	/** 지난번에 보여 준 사람과 준비 상태. 같은 사람이 대기 중 → 준비 완료로 바뀔 때만 도장 소리를 낸다.
	 *  (로비 화면이 0.1초마다 다시 채워도, 로비를 처음 열 때 이미 준비한 사람이 있어도 조용하게) */
	FString ShownPlayerName;
	bool bShownReady = false;

	/** "준비 완료" 도장이 떨어지는 중이면 true. 닿는 순간 소리를 한 번만 내고 끈다. */
	bool bStampLanding = false;
};
