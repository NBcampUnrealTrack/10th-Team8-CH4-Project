// QuitBannerWidget.cpp
#include "UI/QuitBannerWidget.h"
#include "Sound/SoundBase.h"                // PlayUISound에 넘기는 소리
#include "Components/TextBlock.h"

void UQuitBannerWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 다 나타난 모습(크기 1, 불투명)으로 미리 본다.
		SetTexts(PreviewTitle, PreviewSubtitle);
		SetRenderScale(FVector2D(1.f, 1.f));
		SetRenderOpacity(1.f);
		SetVisibility(bPreviewShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		return;
	}

	// 게임: 떠 있는 중이 아니면 숨겨 둔다. (위젯이 다시 만들어져도 떠 있던 배너는 이어서 보이게)
	if (Elapsed < 0.f)
	{
		HideWidget();
	}
}

void UQuitBannerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 디자이너 미리보기는 멈춰 있게 하고, 꺼져 있으면 할 일이 없다.
	if (IsDesignTime() || Elapsed < 0.f)
	{
		return;
	}

	Elapsed += InDeltaTime;

	// 나타나기 + 머물기 + 사라지기가 다 끝나면 숨긴다.
	if (Elapsed >= PopInTime + HoldTime + FadeOutTime)
	{
		HideBanner();
		return;
	}

	ApplyAnimation();
}

void UQuitBannerWidget::ShowBanner(const FText& Title, const FText& Subtitle)
{
	SetTexts(Title, Subtitle);

	// 이미 떠 있어도 처음부터 다시 시작한다.
	Elapsed = 0.f;
	ShowWidget();
	ApplyAnimation();
	PlayUISound(ShowSound);
}

void UQuitBannerWidget::HideBanner()
{
	Elapsed = -1.f;
	HideWidget();
}

void UQuitBannerWidget::SetTexts(const FText& Title, const FText& Subtitle)
{
	if (TitleText)
	{
		TitleText->SetText(Title);
	}
	if (SubtitleText)
	{
		SubtitleText->SetText(Subtitle);
	}

	// 아래 줄이 비면 둥근 배경째 숨긴다. (배경이 없으면 글자만 숨긴다)
	UWidget* SubtitleRow = SubtitleBadge ? SubtitleBadge.Get() : SubtitleText.Get();
	if (SubtitleRow)
	{
		SubtitleRow->SetVisibility(Subtitle.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void UQuitBannerWidget::ApplyAnimation()
{
	float Scale = 1.f;
	float Opacity = 1.f;

	if (Elapsed < PopInTime)
	{
		// 나타나기: PopScale에서 1로 줄어들면서 투명 → 불투명. 끝으로 갈수록 천천히 (Ease Out)
		const float Alpha = FMath::Clamp(Elapsed / PopInTime, 0.f, 1.f);
		const float Eased = 1.f - FMath::Square(1.f - Alpha);
		Scale = FMath::Lerp(PopScale, 1.f, Eased);
		Opacity = Eased;
	}
	else if (Elapsed > PopInTime + HoldTime)
	{
		// 사라지기: 크기는 그대로 두고 점점 투명하게
		const float Alpha = FMath::Clamp((Elapsed - PopInTime - HoldTime) / FadeOutTime, 0.f, 1.f);
		Opacity = 1.f - Alpha;
	}

	// 크기는 위젯 가운데를 기준으로 바뀐다. (Render Transform의 Pivot 기본값 0.5, 0.5)
	SetRenderScale(FVector2D(Scale, Scale));
	SetRenderOpacity(Opacity);
}