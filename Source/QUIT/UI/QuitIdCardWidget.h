// QuitIdCardWidget.h
#pragma once

#include "CoreMinimal.h"
#include "UI/QuitUserWidget.h"
#include "QuitIdCardWidget.generated.h"

class UBorder;
class UTextBlock;

/**
 * 사원증 카드 (WBP_HUD_IdCard의 부모, 담당: UI 파트)
 * - 위쪽 띠: 자리 색 + "N번 자리" / 아래: 닉네임과 상태 한 줄("정상 · 부장에게 안 걸림", "잔소리 스턴 · 3초")
 * - ShowStun을 한 번 부르면 남은 초를 스스로 줄이고, 0이 되면 "정상"으로 돌아간다.
 * - 로비 · 결과 화면의 큰 사원증도 이 클래스를 부모로 WBP 모양만 다르게 만들 수 있다. (상태 줄은 없어도 됨)
 */
UCLASS(Abstract)
class QUIT_API UQuitIdCardWidget : public UQuitUserWidget
{
	GENERATED_BODY()

public:
	/** 닉네임 · 자리 번호(1 ~ 4) · 자리 색을 넣는다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void SetPlayerInfo(const FText& PlayerName, int32 SeatNumber, FLinearColor SeatColor);

	/** 스턴을 보여 준다. (예: "잔소리 스턴", 3초) Seconds가 지나면 저절로 "정상"으로 돌아간다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ShowStun(const FText& StunName, float Seconds);

	/** 스턴 표시를 바로 끝내고 "정상"으로 돌린다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	void ClearStun();

protected:
	/** 디자이너와 게임 둘 다에서 불린다. 디자이너에서는 미리보기 값을 넣는다. */
	virtual void NativePreConstruct() override;

	/** 스턴 중일 때만 남은 초를 줄인다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 위쪽 띠. C++이 Brush Color를 자리 색으로 바꾼다. (WBP 안 이름: HeaderBorder) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> HeaderBorder;

	/** "1번 자리" (WBP 안 이름: SeatText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SeatText;

	/** 닉네임 (WBP 안 이름: NameText) */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** 상태 한 줄. 없어도 된다. (WBP 안 이름: StatusText) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	/** 평소 상태 문장 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText NormalStatus = FText::FromString(TEXT("정상 · 부장에게 안 걸림"));

	/** 평소 상태 글자색 (#1F7A47) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor NormalColor = FLinearColor(FColor(31, 122, 71));

	/** 스턴 글자색 (#C42B33) */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor StunColor = FLinearColor(FColor(196, 43, 51));

	/** 에디터 미리보기: 닉네임. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FText PreviewName;

	/** 에디터 미리보기: 자리 번호. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI", meta = (ClampMin = "1", ClampMax = "4"))
	int32 PreviewSeat = 1;

	/** 에디터 미리보기: 자리 색 (1번 파랑 #3D7BF0). 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	FLinearColor PreviewSeatColor = FLinearColor(FColor(61, 123, 240));

	/** 에디터 미리보기: 스턴 모습으로 볼지. 게임에는 영향 없음 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI")
	bool bPreviewStunned = false;

private:
	/** 스턴 남은 초에 맞게 상태 한 줄을 바꾼다. */
	void ApplyStatus();

	/** 지금 걸린 스턴 이름 (예: "잔소리 스턴") */
	FText CurrentStunName;

	/** 스턴 남은 초. 0이면 정상 */
	float StunRemaining = 0.f;
};