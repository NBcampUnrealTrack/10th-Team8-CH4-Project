// QuitInteractPromptWidget.cpp
#include "UI/QuitInteractPromptWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"

void UQuitInteractPromptWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 링 머티리얼 사본(MID)은 게임에서만 만든다. (디자이너에서 만들면 브러시에 사본이 저장돼 검은 네모가 된다)
	if (RingImage)
	{
		RingMaterial = RingImage->GetDynamicMaterial();
		if (RingMaterial)
		{
			// 쿨타임 링보다 두꺼운 링으로 쓴다.
			RingMaterial->SetScalarParameterValue(TEXT("Thickness"), RingThickness);
		}
	}
}

void UQuitInteractPromptWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (KeyText)
	{
		KeyText->SetText(KeyLabel);
	}

	if (!IsDesignTime())
	{
		// 게임: 미션 오브젝트 가까이 가기 전까지는 숨겨 둔다.
		HideWidget();
		return;
	}

	// 디자이너: Preview Kind에 맞는 시안 예시로 채운다.
	switch (PreviewKind)
	{
	case EQuitPromptKind::Press:
		ShowPrompt(EQuitPromptKind::Press, FText::FromString(TEXT("업무전화 끊어버리기")), FText::GetEmpty());
		break;

	case EQuitPromptKind::Hold:
		ShowPrompt(EQuitPromptKind::Hold, FText::FromString(TEXT("서버실 전원 내리기")), FText::GetEmpty());
		SetHoldProgress(0.62f);
		break;

	case EQuitPromptKind::Mash:
		// 연타 칸은 게임에서만 만들어서, 디자이너에서는 글자만 보인다.
		ShowPrompt(EQuitPromptKind::Mash, FText::FromString(TEXT("복합기 종이 걸리게 하기")), FText::GetEmpty());
		break;

	default:
		ShowPrompt(EQuitPromptKind::Locked, FText::FromString(TEXT("에어컨 끄기")), FText::FromString(TEXT("리모컨 필요 · 3층 부장실")));
		break;
	}
}

void UQuitInteractPromptWidget::ShowPrompt(EQuitPromptKind Kind, const FText& MissionName, const FText& LockedHint)
{
	const bool bLocked = (Kind == EQuitPromptKind::Locked);

	if (MissionText)
	{
		MissionText->SetText(MissionName);
		MissionText->SetColorAndOpacity(FSlateColor(bLocked ? LockedNameColor : NameColor));
	}

	// 아이템 필요: 키를 회색으로 (못 누른다는 뜻)
	if (KeyCap)
	{
		KeyCap->SetBrushColor(bLocked ? LockedKeyColor : KeyColor);
	}
	if (KeyText)
	{
		KeyText->SetColorAndOpacity(FSlateColor(bLocked ? LockedKeyTextColor : KeyTextColor));
	}

	// 종류마다 켜는 것: 꾹 → 링 / 연타 → 칸 / 아이템 필요 → 자물쇠
	SetShown(RingImage, Kind == EQuitPromptKind::Hold);
	SetShown(RingTrack, Kind == EQuitPromptKind::Hold);
	SetShown(MashArea, Kind == EQuitPromptKind::Mash);
	SetShown(LockIcon, bLocked);

	// 작은 글씨. 꾹 · 연타는 진행 함수가 숫자까지 넣으니 0부터 시작시킨다.
	switch (Kind)
	{
	case EQuitPromptKind::Hold:
		SetHoldProgress(0.f);
		break;

	case EQuitPromptKind::Mash:
		SetMashProgress(0, DefaultMashCount);
		break;

	case EQuitPromptKind::Locked:
		SetSubText(LockedHint, LockedHintColor);
		break;

	default:
		SetSubText(FText::FromString(TEXT("누르면 바로 완료")), HintColor);
		break;
	}

	ShowWidget();
}

void UQuitInteractPromptWidget::SetHoldProgress(float Progress)
{
	const float Clamped = FMath::Clamp(Progress, 0.f, 1.f);

	if (RingMaterial)
	{
		RingMaterial->SetScalarParameterValue(TEXT("Percent"), Clamped);
	}

	// "꾹 누르기 · 62%" (%%는 % 글자 하나)
	const int32 Percent = FMath::RoundToInt(Clamped * 100.f);
	SetSubText(FText::FromString(FString::Printf(TEXT("꾹 누르기 · %d%%"), Percent)), HoldColor);
}

void UQuitInteractPromptWidget::SetMashProgress(int32 Count, int32 MaxCount)
{
	MaxCount = FMath::Clamp(MaxCount, 1, 40);
	Count = FMath::Clamp(Count, 0, MaxCount);

	SetSubText(FText::FromString(FString::Printf(TEXT("연타 · %d / %d"), Count, MaxCount)), HintColor);

	// 칸은 게임에서만 만든다. (디자이너에서 위젯을 만들면 WBP에 섞여 저장될 수 있어서)
	if (IsDesignTime() || !MashBar || !WidgetTree)
	{
		return;
	}

	// 칸 수가 바뀌었을 때만 칸을 새로 만든다.
	if (MashBar->GetChildrenCount() != MaxCount)
	{
		// 칸 하나의 모양: 높이 MashHeight, 모서리 2px 둥근 막대 (시안과 같게)
		// 크기는 브러시의 Image Size로 정한다. 브러시는 Image 객체에 저장돼서,
		// 화면용 위젯이 나중에 만들어져도 이 값을 그대로 읽어 간다.
		// (SetDesiredSizeOverride는 화면용 위젯이 생기기 전에 부르면 적용되지 않아 기본 크기 32가 쓰였다)
		FSlateBrush SegmentBrush;
		SegmentBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
		SegmentBrush.SetImageSize(FVector2D(1.f, MashHeight));
		SegmentBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		SegmentBrush.OutlineSettings.CornerRadii = FVector4(2.f, 2.f, 2.f, 2.f);

		MashBar->ClearChildren();
		for (int32 Index = 0; Index < MaxCount; ++Index)
		{
			// 그림 없는 Image = 색 막대. 높이는 브러시로 정하고 가로는 Fill로 나눠 쓴다.
			UImage* Segment = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Segment->SetBrush(SegmentBrush);

			if (UHorizontalBoxSlot* SegmentSlot = MashBar->AddChildToHorizontalBox(Segment))
			{
				SegmentSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				SegmentSlot->SetPadding(FMargin(Index == 0 ? 0.f : MashGap, 0.f, 0.f, 0.f));
			}
		}
	}

	// 앞에서부터 Count칸만 채운 색으로
	for (int32 Index = 0; Index < MashBar->GetChildrenCount(); ++Index)
	{
		if (UImage* Segment = Cast<UImage>(MashBar->GetChildAt(Index)))
		{
			Segment->SetColorAndOpacity(Index < Count ? MashOnColor : MashOffColor);
		}
	}
}

void UQuitInteractPromptWidget::HidePrompt()
{
	HideWidget();
}

void UQuitInteractPromptWidget::SetSubText(const FText& Text, const FLinearColor& Color)
{
	if (SubText)
	{
		SubText->SetText(Text);
		SubText->SetColorAndOpacity(FSlateColor(Color));
	}
}

void UQuitInteractPromptWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}