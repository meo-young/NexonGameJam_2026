#include "NGJMainMenuWidget.h"

#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Subsystem/SoundSubsystem.h"

void UNGJMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(BGMBar && BGMSlider && SFXBar && SFXSlider && ConfirmButton))
	{
		return;
	}

	BGMSlider->SetMinValue(0.0f);
	BGMSlider->SetMaxValue(1.0f);
	BGMSlider->SetStepSize(0.01f);
	SFXSlider->SetMinValue(0.0f);
	SFXSlider->SetMaxValue(1.0f);
	SFXSlider->SetStepSize(0.01f);

	BGMSlider->OnValueChanged.AddUniqueDynamic(
		this,
		&ThisClass::HandleBGMVolumeChanged
	);
	SFXSlider->OnValueChanged.AddUniqueDynamic(
		this,
		&ThisClass::HandleSFXVolumeChanged
	);
	ConfirmButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleConfirmButtonClicked
	);
}

void UNGJMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!BGMBar || !BGMSlider || !SFXBar || !SFXSlider)
	{
		return;
	}

	const USoundSubsystem& SoundSubsystem = USoundSubsystem::Get(this);
	const float BGMVolume = SoundSubsystem.GetBGMVolume();
	const float SFXVolume = SoundSubsystem.GetSFXVolume();

	BGMSlider->SetValue(BGMVolume);
	BGMBar->SetPercent(BGMVolume);
	SFXSlider->SetValue(SFXVolume);
	SFXBar->SetPercent(SFXVolume);
}

void UNGJMainMenuWidget::NativeDestruct()
{
	if (BGMSlider)
	{
		BGMSlider->OnValueChanged.RemoveDynamic(
			this,
			&ThisClass::HandleBGMVolumeChanged
		);
	}

	if (SFXSlider)
	{
		SFXSlider->OnValueChanged.RemoveDynamic(
			this,
			&ThisClass::HandleSFXVolumeChanged
		);
	}

	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleConfirmButtonClicked
		);
	}

	Super::NativeDestruct();
}

void UNGJMainMenuWidget::HandleBGMVolumeChanged(const float Value)
{
	const float ClampedValue = FMath::Clamp(Value, 0.0f, 1.0f);
	USoundSubsystem::Get(this).SetBGMVolume(ClampedValue);

	if (BGMBar)
	{
		BGMBar->SetPercent(ClampedValue);
	}
}

void UNGJMainMenuWidget::HandleSFXVolumeChanged(const float Value)
{
	const float ClampedValue = FMath::Clamp(Value, 0.0f, 1.0f);
	USoundSubsystem::Get(this).SetSFXVolume(ClampedValue);

	if (SFXBar)
	{
		SFXBar->SetPercent(ClampedValue);
	}
}

void UNGJMainMenuWidget::HandleConfirmButtonClicked()
{
	OnSettingsConfirmed.Broadcast();
	RemoveFromParent();
}
