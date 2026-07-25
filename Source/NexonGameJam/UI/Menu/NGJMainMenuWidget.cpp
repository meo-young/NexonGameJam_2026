#include "NGJMainMenuWidget.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Subsystem/SoundSubsystem.h"

void UNGJMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(BGMToggle && SFXToggle && ConfirmButton))
	{
		return;
	}

	BGMToggle->OnCheckStateChanged.AddUniqueDynamic(
		this,
		&ThisClass::HandleBGMToggleChanged
	);
	SFXToggle->OnCheckStateChanged.AddUniqueDynamic(
		this,
		&ThisClass::HandleSFXToggleChanged
	);
	ConfirmButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleConfirmButtonClicked
	);
}

void UNGJMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!BGMToggle || !SFXToggle)
	{
		return;
	}

	const USoundSubsystem& SoundSubsystem = USoundSubsystem::Get(this);
	BGMToggle->SetIsChecked(SoundSubsystem.IsBGMEnabled());
	SFXToggle->SetIsChecked(SoundSubsystem.IsSFXEnabled());
}

void UNGJMainMenuWidget::NativeDestruct()
{
	if (BGMToggle)
	{
		BGMToggle->OnCheckStateChanged.RemoveDynamic(
			this,
			&ThisClass::HandleBGMToggleChanged
		);
	}

	if (SFXToggle)
	{
		SFXToggle->OnCheckStateChanged.RemoveDynamic(
			this,
			&ThisClass::HandleSFXToggleChanged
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

void UNGJMainMenuWidget::HandleBGMToggleChanged(const bool bIsChecked)
{
	USoundSubsystem::Get(this).SetBGMEnabled(bIsChecked);
}

void UNGJMainMenuWidget::HandleSFXToggleChanged(const bool bIsChecked)
{
	USoundSubsystem::Get(this).SetSFXEnabled(bIsChecked);
}

void UNGJMainMenuWidget::HandleConfirmButtonClicked()
{
	OnSettingsConfirmed.Broadcast();
	RemoveFromParent();
}
