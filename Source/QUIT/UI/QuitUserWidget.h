#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "QuitUserWidget.generated.h"

class USoundBase;
class UWidget;

/** PlayMotion이 시간에 따라 값을 바꾸는 방식 */
enum class EQuitMotionEase : uint8
{
	Out,		// 처음에 빠르게 → 끝에서 천천히 멈춘다. (창 · 줄이 미끄러져 들어올 때)
	OutBack,	// Out인데 끝에서 살짝 넘쳤다가 돌아온다. (톡 튀어나오는 느낌)
	In			// 처음엔 천천히 → 끝에서 빠르게. 끝에서 딱 멈춰서 쾅 하는 느낌 (도장이 내려앉을 때)
};

/** 움직이는 중인 위젯 하나. PlayMotion이 만들고 NativeTick이 시간을 흘려보낸다. */
struct FQuitUIMotion
{
	TWeakObjectPtr<UWidget> Target;
	float Duration = 0.2f;
	float Delay = 0.f;
	float Elapsed = 0.f;
	EQuitMotionEase Ease = EQuitMotionEase::Out;

	/** 시작 모습: 원래 크기의 몇 배 · 원래 자리에서 얼마나 떨어져 있나 · 원래 투명도의 몇 배 (0보다 작으면 투명도는 안 건드림) */
	float FromScale = 1.f;
	FVector2D FromOffset = FVector2D::ZeroVector;
	float FromOpacity = -1.f;

	/** 원래 모습 (움직임을 걸 때 그 위젯의 Render Transform · Render Opacity). 끝나면 이 모습으로 돌아온다. */
	FVector2D RestScale = FVector2D(1.f, 1.f);
	FVector2D RestOffset = FVector2D::ZeroVector;
	float RestOpacity = 1.f;
};

/**
 * QUIT의 모든 UI 위젯이 상속하는 공통 부모 (담당: UI 파트)
 * - 위젯 공통 기능(보이기 · 숨기기 등)을 여기에 모은다.
 * - 새 위젯 클래스를 만들 때 UserWidget 대신 이 클래스를 부모로 고른다.
 */
UCLASS()
class QUIT_API UQuitUserWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 위젯을 보이게 한다. 위젯 자신은 클릭을 막지 않고, 안에 든 버튼은 클릭된다. (SelfHitTestInvisible)
	 *  클릭을 받아야 하는 창은 이 함수를 override해서 Visible로 켠다. */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	virtual void ShowWidget();

	/** 위젯을 숨긴다. 화면에서 자리도 차지하지 않는다. (Collapsed)
	 *  움직이던 것이 있으면 원래 모습으로 바로 돌려놓는다. (다음에 보일 때 중간 모습으로 멈춰 있지 않게) */
	UFUNCTION(BlueprintCallable, Category = "Quit|UI")
	virtual void HideWidget();

protected:
	/** 움직임에 시간을 흘려보낸다. 이 함수를 override하는 자식은 Super::NativeTick을 꼭 부른다. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** UI 효과음을 낸다. 내 화면에서만 들리는 2D 소리라서 다른 사람에게는 안 들린다.
	 *  Sound가 비어 있거나 디자이너 미리보기 중이면 아무 일도 하지 않는다. (어떤 소리를 낼지는 WBP Class Defaults에서 고른다) */
	void PlayUISound(USoundBase* Sound) const;

	/**
	 * 위젯 하나를 짧게 움직인다. 시작 모습에서 원래 모습으로 Duration초 동안 돌아온다. (UMG 애니메이션 없이 코드로)
	 * - 시작 모습: 원래 크기 × FromScale, 원래 자리 + FromOffset(px), 원래 투명도 × FromOpacity (FromOpacity < 0이면 투명도는 그대로)
	 * - Delay초 동안은 시작 모습으로 기다렸다가 움직인다. 여러 개를 Delay만 다르게 걸면 차례로 나온다.
	 * - 같은 위젯에 다시 걸면 처음부터 다시 움직인다.
	 * - 크기는 위젯 가운데를 기준으로 바뀐다. (Render Transform Pivot 기본값 0.5, 0.5) 기울기(Angle)는 건드리지 않는다.
	 * - Target이 비어 있거나 디자이너 미리보기 중이면 아무 일도 하지 않는다.
	 */
	void PlayMotion(UWidget* Target, float Duration, float Delay, float FromScale, FVector2D FromOffset, float FromOpacity,
		EQuitMotionEase Ease = EQuitMotionEase::Out);

	/** 그 위젯의 움직임을 바로 끝내고 원래 모습으로 돌려놓는다. (OnMotionFinished는 안 불림) */
	void FinishMotion(UWidget* Target);

	/** 모든 움직임을 바로 끝내고 원래 모습으로 돌려놓는다. (OnMotionFinished는 안 불림) */
	void FinishAllMotions();

	/** 움직임이 끝까지 가서 원래 모습이 된 순간 불린다. 도장 소리를 내려앉는 순간에 맞출 때 쓴다. */
	virtual void OnMotionFinished(UWidget* Target) {}

	/** 움직임 빠르기. 1 = 기본, 2 = 두 배 빠르게, 0 = 움직이지 않고 바로 원래 모습 */
	UPROPERTY(EditAnywhere, Category = "Quit|UI|Motion", meta = (ClampMin = "0.0"))
	float MotionSpeed = 1.f;

	/**
	 * true면 루트(Overlay) 바로 아래의 SizeBox(1920 × 1080처럼 크기를 고정해서 그린 화면)를 지금 화면에 맞게 줄인다.
	 * - 언리얼은 화면 높이로 UI 배율을 정해서, 16:10 노트북(1920 × 1200 등)에서는 화면 폭이 1920보다 좁아진다. → 양옆이 잘린다.
	 * - 넘치는 만큼만 줄이고(위아래는 배경이 채움), 16:9 · 더 넓은 화면(21:9)에서는 1배 그대로 둔다.
	 * - 로비 · 결과 화면 · 메인 메뉴가 NativeOnInitialized에서 켠다.
	 */
	bool bFitDesignBox = false;

private:
	/** 지금 움직이는 중인 위젯들 */
	TArray<FQuitUIMotion> Motions;

	/** 0 ~ 1로 흐르는 시간(Alpha)을 Ease 방식대로 바꾼다. OutBack은 끝 무렵에 1을 조금 넘는다. */
	static float EaseMotion(float Alpha, EQuitMotionEase Ease);

	/** Alpha(0 ~ 1)만큼 진행한 모습을 위젯에 넣는다. 1이면 원래 모습 그대로 */
	static void ApplyMotion(const FQuitUIMotion& Motion, float Alpha);

	/** bFitDesignBox: SizeBox를 찾고, 화면보다 크면 Render Scale로 줄인다. (매 프레임 불려도 배율이 바뀔 때만 넣는다) */
	void UpdateDesignBoxFit();

	/** bFitDesignBox로 줄이는 SizeBox (처음 한 번 찾아 둔다) */
	TWeakObjectPtr<UWidget> DesignBox;

	/** 지금 SizeBox에 넣어 둔 배율 */
	float AppliedFitScale = 1.f;
};