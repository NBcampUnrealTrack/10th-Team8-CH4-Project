// QuitSettingsWidget.cpp
#include "UI/QuitSettingsWidget.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameUserSettings.h"

// 이 파일 안에서만 쓰는 도우미
namespace
{
	EWindowMode::Type ToEngineWindowMode(EQuitWindowMode Mode)
	{
		switch (Mode)
		{
		case EQuitWindowMode::Windowed:
			return EWindowMode::Windowed;
		case EQuitWindowMode::Fullscreen:
			return EWindowMode::Fullscreen;
		default:
			return EWindowMode::WindowedFullscreen;
		}
	}

	EQuitWindowMode FromEngineWindowMode(EWindowMode::Type Mode)
	{
		switch (Mode)
		{
		case EWindowMode::Windowed:
			return EQuitWindowMode::Windowed;
		case EWindowMode::Fullscreen:
			return EQuitWindowMode::Fullscreen;
		default:
			return EQuitWindowMode::Borderless;
		}
	}

	// 해상도 뒤에 붙이는 비율 " (16:9)". 딱 떨어지는 흔한 비율만 붙인다.
	FString AspectSuffix(const FIntPoint& Resolution)
	{
		if (Resolution.X * 9 == Resolution.Y * 16)
		{
			return TEXT(" (16:9)");
		}
		if (Resolution.X * 10 == Resolution.Y * 16)
		{
			return TEXT(" (16:10)");
		}
		if (Resolution.X * 3 == Resolution.Y * 4)
		{
			return TEXT(" (4:3)");
		}
		return FString();
	}
}

void UQuitSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 슬라이더: 움직이는 동안은 바로 소리를 바꾸고, 손을 떼면 저장한다. 키보드 · 패드로 움직이면 1씩.
	USlider* Sliders[] = { MasterSlider, MusicSlider, EffectsSlider };
	for (USlider* Slider : Sliders)
	{
		if (Slider)
		{
			Slider->SetStepSize(0.01f);
			Slider->OnMouseCaptureEnd.AddDynamic(this, &UQuitSettingsWidget::HandleSliderReleased);
			Slider->OnControllerCaptureEnd.AddDynamic(this, &UQuitSettingsWidget::HandleSliderReleased);
		}
	}
	if (MasterSlider)
	{
		MasterSlider->OnValueChanged.AddDynamic(this, &UQuitSettingsWidget::HandleMasterChanged);
	}
	if (MusicSlider)
	{
		MusicSlider->OnValueChanged.AddDynamic(this, &UQuitSettingsWidget::HandleMusicChanged);
	}
	if (EffectsSlider)
	{
		EffectsSlider->OnValueChanged.AddDynamic(this, &UQuitSettingsWidget::HandleEffectsChanged);
	}

	// 화면 모드 칸: 지금 꾸며 둔 모양을 "안 고른 모양"으로 기억해 둔다. (고른 칸만 SegmentSelectedStyle로 바꿨다가 되돌림)
	if (WindowedButton)
	{
		WindowedIdleStyle = WindowedButton->GetStyle();
		WindowedButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleWindowedClicked);
	}
	if (FullscreenButton)
	{
		FullscreenIdleStyle = FullscreenButton->GetStyle();
		FullscreenButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleFullscreenClicked);
	}
	if (BorderlessButton)
	{
		BorderlessIdleStyle = BorderlessButton->GetStyle();
		BorderlessButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleBorderlessClicked);
	}

	if (ResolutionPrevButton)
	{
		ResolutionPrevButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleResolutionPrevClicked);
	}
	if (ResolutionNextButton)
	{
		ResolutionNextButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleResolutionNextClicked);
	}

	if (DefaultsButton)
	{
		DefaultsButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleDefaultsClicked);
	}
	if (RevertButton)
	{
		RevertButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleRevertClicked);
	}
	if (ApplyButton)
	{
		ApplyButton->OnClicked.AddDynamic(this, &UQuitSettingsWidget::HandleApplyClicked);
	}
}

void UQuitSettingsWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	// 게임에서는 창을 열 때(OpenSettings) 진짜 값으로 채운다.
	if (!IsDesignTime())
	{
		return;
	}

	// 디자이너: Preview 값으로 채운다. (Preview … 값을 바꾸면 바로 보인다)
	ShowVolumeRow(EQuitSoundChannel::Master, PreviewMasterVolume, true);
	ShowVolumeRow(EQuitSoundChannel::Music, PreviewMusicVolume, true);
	ShowVolumeRow(EQuitSoundChannel::Effects, PreviewEffectsVolume, true);

	PendingWindowMode = PreviewWindowMode;
	PendingResolution = PreviewResolution;
	ResolutionList = ResolutionOptions;
	RefreshScreen();
}

void UQuitSettingsWidget::OpenSettings()
{
	bOpen = true;

	if (!IsDesignTime())
	{
		// 지금 볼륨을 기억해 둔다. (되돌리기 · 바꾼 게 있는지 볼 때 씀)
		const UQuitSettingsSubsystem* Settings = GetSettingsSubsystem();
		OpenedMasterVolume = Settings ? Settings->GetVolume(EQuitSoundChannel::Master) : UQuitSettingsSubsystem::GetDefaultVolume(EQuitSoundChannel::Master);
		OpenedMusicVolume = Settings ? Settings->GetVolume(EQuitSoundChannel::Music) : UQuitSettingsSubsystem::GetDefaultVolume(EQuitSoundChannel::Music);
		OpenedEffectsVolume = Settings ? Settings->GetVolume(EQuitSoundChannel::Effects) : UQuitSettingsSubsystem::GetDefaultVolume(EQuitSoundChannel::Effects);

		ShowVolumeRow(EQuitSoundChannel::Master, OpenedMasterVolume, true);
		ShowVolumeRow(EQuitSoundChannel::Music, OpenedMusicVolume, true);
		ShowVolumeRow(EQuitSoundChannel::Effects, OpenedEffectsVolume, true);

		// 화면은 지금 적용된 값부터 (지난번에 적용 안 하고 닫은 건 버려졌다)
		LoadCurrentScreen();
		RefreshScreen();
		RefreshFooter();
	}

	ShowWidget();
}

void UQuitSettingsWidget::CloseSettings()
{
	// 볼륨은 이미 소리에 걸려 있으니 저장만 한다. 적용 안 한 화면 설정은 다음에 열 때 지금 값으로 다시 채워서 저절로 버려진다.
	if (bOpen && !IsDesignTime())
	{
		if (UQuitSettingsSubsystem* Settings = GetSettingsSubsystem())
		{
			Settings->SaveVolumes();
		}
	}

	bOpen = false;
	HideWidget();
}

void UQuitSettingsWidget::HandleMasterChanged(float Value)
{
	ChangeVolume(EQuitSoundChannel::Master, Value);
}

void UQuitSettingsWidget::HandleMusicChanged(float Value)
{
	ChangeVolume(EQuitSoundChannel::Music, Value);
}

void UQuitSettingsWidget::HandleEffectsChanged(float Value)
{
	ChangeVolume(EQuitSoundChannel::Effects, Value);
}

void UQuitSettingsWidget::HandleSliderReleased()
{
	if (UQuitSettingsSubsystem* Settings = GetSettingsSubsystem())
	{
		Settings->SaveVolumes();
	}
}

void UQuitSettingsWidget::HandleWindowedClicked()
{
	SetPendingWindowMode(EQuitWindowMode::Windowed);
}

void UQuitSettingsWidget::HandleFullscreenClicked()
{
	SetPendingWindowMode(EQuitWindowMode::Fullscreen);
}

void UQuitSettingsWidget::HandleBorderlessClicked()
{
	SetPendingWindowMode(EQuitWindowMode::Borderless);
}

void UQuitSettingsWidget::HandleResolutionPrevClicked()
{
	StepResolution(-1);
}

void UQuitSettingsWidget::HandleResolutionNextClicked()
{
	StepResolution(1);
}

void UQuitSettingsWidget::HandleDefaultsClicked()
{
	// 볼륨은 바로 바뀐다. (소리는 바로 바뀌는 규칙)
	if (UQuitSettingsSubsystem* Settings = GetSettingsSubsystem())
	{
		Settings->ResetVolumes();
	}
	ShowCurrentVolumes();

	// 화면은 고르기만 한다. 적용을 눌러야 바뀐다.
	PendingWindowMode = DefaultWindowMode;
	if (ResolutionList.Contains(DefaultResolution))
	{
		PendingResolution = DefaultResolution;
	}
	else if (ResolutionList.Num() > 0)
	{
		PendingResolution = ResolutionList[0];   // 모니터가 작아서 기본 해상도가 목록에 없으면 목록의 제일 큰 것
	}

	RefreshScreen();
	RefreshFooter();
}

void UQuitSettingsWidget::HandleRevertClicked()
{
	// 볼륨은 창을 열 때 값으로, 화면은 지금 적용된 값으로
	if (UQuitSettingsSubsystem* Settings = GetSettingsSubsystem())
	{
		Settings->SetVolume(EQuitSoundChannel::Master, OpenedMasterVolume);
		Settings->SetVolume(EQuitSoundChannel::Music, OpenedMusicVolume);
		Settings->SetVolume(EQuitSoundChannel::Effects, OpenedEffectsVolume);
	}
	ShowCurrentVolumes();

	LoadCurrentScreen();
	RefreshScreen();
	RefreshFooter();
}

void UQuitSettingsWidget::HandleApplyClicked()
{
	if (UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings())
	{
		const EWindowMode::Type WindowMode = ToEngineWindowMode(PendingWindowMode);
		UserSettings->SetFullscreenMode(WindowMode);

		// 테두리 없는 창은 모니터 해상도를 그대로 쓴다.
		UserSettings->SetScreenResolution(WindowMode == EWindowMode::WindowedFullscreen ? UserSettings->GetDesktopResolution() : PendingResolution);

		// 화면 모드 · 해상도만 적용한다. (ApplySettings는 그래픽 품질 같은 다른 설정까지 다시 걸어서 쓰지 않는다)
		UserSettings->ApplyResolutionSettings(false);
		UserSettings->ConfirmVideoMode();
		UserSettings->SaveSettings();   // GameUserSettings.ini에 저장 → 다음에 켤 때도 이 화면으로
	}

	// 볼륨도 저장하고, 지금 상태를 새 기준으로 삼는다. (이제 되돌리기는 여기까지만 돌린다)
	if (UQuitSettingsSubsystem* Settings = GetSettingsSubsystem())
	{
		Settings->SaveVolumes();
		OpenedMasterVolume = Settings->GetVolume(EQuitSoundChannel::Master);
		OpenedMusicVolume = Settings->GetVolume(EQuitSoundChannel::Music);
		OpenedEffectsVolume = Settings->GetVolume(EQuitSoundChannel::Effects);
	}

	LoadCurrentScreen();
	RefreshScreen();
	RefreshFooter();
}

void UQuitSettingsWidget::ChangeVolume(EQuitSoundChannel Channel, float Value)
{
	// 코드로 슬라이더 값을 넣는 중에 들어온 알림이면 무시한다. (창을 열 때 · 되돌릴 때)
	if (bSettingSliders)
	{
		return;
	}

	if (UQuitSettingsSubsystem* Settings = GetSettingsSubsystem())
	{
		Settings->SetVolume(Channel, Value);
	}

	// 슬라이더는 플레이어가 끄는 중이라 건드리지 않고, 숫자 · 채움 막대만 맞춘다.
	ShowVolumeRow(Channel, Value, false);
	RefreshFooter();
}

void UQuitSettingsWidget::ShowVolumeRow(EQuitSoundChannel Channel, float Value, bool bMoveSlider)
{
	USlider* Slider = MasterSlider;
	UProgressBar* Fill = MasterFill;
	UTextBlock* ValueText = MasterValueText;
	if (Channel == EQuitSoundChannel::Music)
	{
		Slider = MusicSlider;
		Fill = MusicFill;
		ValueText = MusicValueText;
	}
	else if (Channel == EQuitSoundChannel::Effects)
	{
		Slider = EffectsSlider;
		Fill = EffectsFill;
		ValueText = EffectsValueText;
	}

	if (Slider && bMoveSlider)
	{
		// SetValue가 값 바뀜 알림(OnValueChanged)을 보낼 수도 있어서, 그동안은 소리를 바꾸지 않게 막는다.
		TGuardValue<bool> SettingGuard(bSettingSliders, true);
		Slider->SetValue(Value);
	}
	if (Fill)
	{
		Fill->SetPercent(Value);
	}
	if (ValueText)
	{
		ValueText->SetText(FText::AsNumber(FMath::RoundToInt(Value * 100.f)));
	}
}

void UQuitSettingsWidget::ShowCurrentVolumes()
{
	const UQuitSettingsSubsystem* Settings = GetSettingsSubsystem();
	if (!Settings)
	{
		return;
	}

	ShowVolumeRow(EQuitSoundChannel::Master, Settings->GetVolume(EQuitSoundChannel::Master), true);
	ShowVolumeRow(EQuitSoundChannel::Music, Settings->GetVolume(EQuitSoundChannel::Music), true);
	ShowVolumeRow(EQuitSoundChannel::Effects, Settings->GetVolume(EQuitSoundChannel::Effects), true);
}

void UQuitSettingsWidget::SetPendingWindowMode(EQuitWindowMode Mode)
{
	PendingWindowMode = Mode;
	RefreshScreen();
	RefreshFooter();
}

void UQuitSettingsWidget::StepResolution(int32 Direction)
{
	// 테두리 없는 창은 해상도를 못 고른다.
	if (ResolutionList.Num() == 0 || PendingWindowMode == EQuitWindowMode::Borderless)
	{
		return;
	}

	const int32 Count = ResolutionList.Num();
	const int32 Index = ResolutionList.IndexOfByKey(PendingResolution);
	const int32 NewIndex = (Index == INDEX_NONE) ? 0 : (Index + Direction + Count) % Count;
	PendingResolution = ResolutionList[NewIndex];

	RefreshScreen();
	RefreshFooter();
}

void UQuitSettingsWidget::LoadCurrentScreen()
{
	if (const UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings())
	{
		PendingWindowMode = FromEngineWindowMode(UserSettings->GetFullscreenMode());
		PendingResolution = UserSettings->GetScreenResolution();
	}
	BuildResolutionList();
}

void UQuitSettingsWidget::BuildResolutionList()
{
	const UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
	const FIntPoint Desktop = UserSettings ? UserSettings->GetDesktopResolution() : FIntPoint::ZeroValue;
	const bool bKnowDesktop = Desktop.X > 0 && Desktop.Y > 0;

	// 모니터보다 큰 해상도는 뺀다. (창이 화면 밖으로 나가거나 전체 화면이 안 맞음)
	ResolutionList.Reset();
	for (const FIntPoint& Option : ResolutionOptions)
	{
		const bool bValid = Option.X > 0 && Option.Y > 0;
		const bool bFits = !bKnowDesktop || (Option.X <= Desktop.X && Option.Y <= Desktop.Y);
		if (bValid && bFits)
		{
			ResolutionList.AddUnique(Option);
		}
	}

	// 지금 고른 해상도가 목록에 없으면 넣는다. (예: 처음 켰을 때 모니터 해상도 2560 × 1440)
	if (PendingResolution.X > 0 && PendingResolution.Y > 0)
	{
		ResolutionList.AddUnique(PendingResolution);
	}
	if (ResolutionList.Num() == 0)
	{
		ResolutionList.Add(bKnowDesktop ? Desktop : FIntPoint(1280, 720));
	}

	// 큰 것부터 (시안의 목록 순서)
	ResolutionList.Sort([](const FIntPoint& A, const FIntPoint& B)
	{
		return A.X * A.Y > B.X * B.Y;
	});

	if (!ResolutionList.Contains(PendingResolution))
	{
		PendingResolution = ResolutionList[0];
	}
}

void UQuitSettingsWidget::RefreshScreen()
{
	SetSegment(WindowedButton, WindowedIdleStyle, WindowedText, PendingWindowMode == EQuitWindowMode::Windowed);
	SetSegment(FullscreenButton, FullscreenIdleStyle, FullscreenText, PendingWindowMode == EQuitWindowMode::Fullscreen);
	SetSegment(BorderlessButton, BorderlessIdleStyle, BorderlessText, PendingWindowMode == EQuitWindowMode::Borderless);

	// 테두리 없는 창은 모니터 해상도를 그대로 쓴다. → 그 해상도를 보여 주고, 칸을 흐리게 하고, ‹ ›를 막는다.
	const bool bBorderless = PendingWindowMode == EQuitWindowMode::Borderless;
	FIntPoint ShownResolution = PendingResolution;
	if (bBorderless && !IsDesignTime())
	{
		if (const UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings())
		{
			ShownResolution = UserSettings->GetDesktopResolution();
		}
	}

	if (ResolutionText)
	{
		ResolutionText->SetText(MakeResolutionText(ShownResolution));
	}
	if (ResolutionBox)
	{
		ResolutionBox->SetRenderOpacity(bBorderless ? DisabledResolutionOpacity : 1.f);
	}

	const bool bCanStep = !bBorderless && ResolutionList.Num() > 1;
	if (ResolutionPrevButton)
	{
		ResolutionPrevButton->SetIsEnabled(bCanStep);
	}
	if (ResolutionNextButton)
	{
		ResolutionNextButton->SetIsEnabled(bCanStep);
	}

	if (ScreenNoteText)
	{
		const FText& Note = bBorderless ? BorderlessNote : (PendingWindowMode == EQuitWindowMode::Fullscreen ? FullscreenNote : WindowedNote);
		ScreenNoteText->SetText(Note);
	}
}

void UQuitSettingsWidget::SetSegment(UButton* Button, const FButtonStyle& IdleStyle, UTextBlock* Label, bool bSelected)
{
	if (Button && bSwapSegmentStyle)
	{
		// 디자이너에서는 안 고른 모양을 기억해 두지 못한다(NativeOnInitialized가 게임에서만 불림). 그래서 고른 칸만 바꾼다.
		if (bSelected)
		{
			Button->SetStyle(SegmentSelectedStyle);
		}
		else if (!IsDesignTime())
		{
			Button->SetStyle(IdleStyle);
		}
	}

	if (Label)
	{
		Label->SetColorAndOpacity(FSlateColor(bSelected ? SegmentSelectedTextColor : SegmentIdleTextColor));
	}
}

void UQuitSettingsWidget::RefreshFooter()
{
	// 디자이너에서는 버튼을 흐리게 만들지 않는다. (꾸민 모양이 그대로 보이게)
	if (IsDesignTime())
	{
		return;
	}

	const bool bScreenChanged = HasScreenChanges();
	if (ApplyButton)
	{
		ApplyButton->SetIsEnabled(bScreenChanged);
	}
	if (RevertButton)
	{
		RevertButton->SetIsEnabled(bScreenChanged || HasVolumeChanges());
	}
}

bool UQuitSettingsWidget::HasScreenChanges() const
{
	const UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
	if (!UserSettings)
	{
		return false;
	}

	if (FromEngineWindowMode(UserSettings->GetFullscreenMode()) != PendingWindowMode)
	{
		return true;
	}

	// 테두리 없는 창은 해상도를 안 쓴다.
	return PendingWindowMode != EQuitWindowMode::Borderless && UserSettings->GetScreenResolution() != PendingResolution;
}

bool UQuitSettingsWidget::HasVolumeChanges() const
{
	const UQuitSettingsSubsystem* Settings = GetSettingsSubsystem();
	if (!Settings)
	{
		return false;
	}

	return !FMath::IsNearlyEqual(Settings->GetVolume(EQuitSoundChannel::Master), OpenedMasterVolume)
		|| !FMath::IsNearlyEqual(Settings->GetVolume(EQuitSoundChannel::Music), OpenedMusicVolume)
		|| !FMath::IsNearlyEqual(Settings->GetVolume(EQuitSoundChannel::Effects), OpenedEffectsVolume);
}

UQuitSettingsSubsystem* UQuitSettingsWidget::GetSettingsSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UQuitSettingsSubsystem>() : nullptr;
}

FText UQuitSettingsWidget::MakeResolutionText(const FIntPoint& Resolution)
{
	return FText::FromString(FString::Printf(TEXT("%d × %d"), Resolution.X, Resolution.Y) + AspectSuffix(Resolution));
}
