// QuitGameLogRowWidget.cpp
#include "UI/QuitGameLogRowWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UQuitGameLogRowWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		// 디자이너: 미리보기 값으로 한 줄을 채워서 모양을 확인한다.
		FQuitLogEntry Preview;
		Preview.Type = PreviewType;
		Preview.PlayerName = PreviewName;
		Preview.Message = PreviewMessage;
		Preview.TimeText = PreviewTime;
		SetEntry(Preview);
	}
	// 게임: 아무것도 안 한다. 내용은 로그 목록(QuitGameLogWidget)이 SetEntry로 채운다.
}

void UQuitGameLogRowWidget::SetEntry(const FQuitLogEntry& Entry)
{
	const FQuitLogStyle& Style = GetStyle(Entry.Type);

	if (TimeText)
	{
		TimeText->SetText(Entry.TimeText);
	}
	SetShown(TimeText, !Entry.TimeText.IsEmpty());

	if (TypeIcon && Style.Icon)
	{
		// 크기는 WBP에서 정한 Image Size(16 × 16) 그대로 두고 그림과 색만 바꾼다.
		TypeIcon->SetBrushFromTexture(Style.Icon, false);
		TypeIcon->SetColorAndOpacity(Style.IconColor);
	}
	SetShown(TypeIcon, Style.Icon != nullptr);

	if (NameText)
	{
		NameText->SetText(Entry.PlayerName);
	}
	// 이름 없는 안내 로그는 이름 칸을 접어서 자리도 안 차지하게 한다.
	SetShown(NameText, !Entry.PlayerName.IsEmpty());

	if (MessageText)
	{
		MessageText->SetText(Entry.Message);
		MessageText->SetColorAndOpacity(FSlateColor(Style.MessageColor));
	}

	// 사직서처럼 중요한 로그만 금색 테두리를 켠다.
	SetShown(HighlightFrame, Style.bHighlight);
}

const FQuitLogStyle& UQuitGameLogRowWidget::GetStyle(EQuitLogType Type) const
{
	switch (Type)
	{
	case EQuitLogType::Mission:		return MissionStyle;
	case EQuitLogType::Letter:		return LetterStyle;
	case EQuitLogType::Stun:		return StunStyle;
	case EQuitLogType::BodySlam:	return BodySlamStyle;
	default:						return SystemStyle;
	}
}

void UQuitGameLogRowWidget::SetShown(UWidget* Widget, bool bShow)
{
	if (Widget)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}