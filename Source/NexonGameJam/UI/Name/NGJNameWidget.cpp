#include "NGJNameWidget.h"

#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Subsystem/MongoAPISubsystem.h"
#include "Subsystem/PlayerProfileSubsystem.h"
#include "Subsystem/SoundSubsystem.h"
#include "TimerManager.h"

void UNGJNameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ensure(NameField && ConfirmButton && NameErrorText))
	{
		return;
	}

	MongoAPISubsystem = &UMongoAPISubsystem::Get(this);
	MongoAPISubsystem->OnPlayerNameChecked.AddUniqueDynamic(
		this,
		&ThisClass::HandlePlayerNameChecked
	);
	MongoAPISubsystem->OnRequestFailed.AddUniqueDynamic(
		this,
		&ThisClass::HandleNameCheckFailed
	);

	ConfirmButton->OnClicked.AddUniqueDynamic(
		this,
		&ThisClass::HandleConfirmButtonClicked
	);
	NameField->OnTextCommitted.AddUniqueDynamic(
		this,
		&ThisClass::HandleNameTextCommitted
	);
	NameField->OnTextChanged.AddUniqueDynamic(
		this,
		&ThisClass::HandleNameTextChanged
	);
}

void UNGJNameWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!NameField)
	{
		return;
	}

	NameField->SetText(FText::GetEmpty());
	StopNameInputShake();
	HideNameError();
	PendingPlayerName.Empty();
	bCheckingPlayerName = false;
	SetNameInputEnabled(true);

	FocusNameInput();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(this, &ThisClass::FocusNameInput)
		);
	}
}

void UNGJNameWidget::NativeDestruct()
{
	StopNameInputShake();
	HideNameError();

	if (MongoAPISubsystem)
	{
		MongoAPISubsystem->OnPlayerNameChecked.RemoveDynamic(
			this,
			&ThisClass::HandlePlayerNameChecked
		);
		MongoAPISubsystem->OnRequestFailed.RemoveDynamic(
			this,
			&ThisClass::HandleNameCheckFailed
		);
	}

	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.RemoveDynamic(
			this,
			&ThisClass::HandleConfirmButtonClicked
		);
	}

	if (NameField)
	{
		NameField->OnTextCommitted.RemoveDynamic(
			this,
			&ThisClass::HandleNameTextCommitted
		);
		NameField->OnTextChanged.RemoveDynamic(
			this,
			&ThisClass::HandleNameTextChanged
		);
	}

	Super::NativeDestruct();
}

void UNGJNameWidget::FocusNameInput()
{
	if (!NameField)
	{
		return;
	}

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		NameField->SetUserFocus(PlayerController);
	}
	NameField->SetKeyboardFocus();
}

void UNGJNameWidget::ConfirmPlayerName()
{
	if (!NameField || bCheckingPlayerName)
	{
		return;
	}

	const FString PlayerName = NameField->GetText().ToString().TrimStartAndEnd();
	FText ValidationError;
	if (!ValidatePlayerName(PlayerName, ValidationError))
	{
		RejectPlayerName(ValidationError);
		return;
	}

	if (!MongoAPISubsystem)
	{
		ShowNameError(FText::FromString(
			TEXT("닉네임 중복 확인을 시작하지 못했습니다.")
		));
		OnInvalidPlayerName();
		FocusNameInput();
		return;
	}

	PendingPlayerName = PlayerName;
	bCheckingPlayerName = true;
	SetNameInputEnabled(false);
	MongoAPISubsystem->CheckPlayerNameAvailability(PlayerName);
}

void UNGJNameWidget::HandlePlayerNameChecked(const bool bAvailable)
{
	if (!bCheckingPlayerName)
	{
		return;
	}

	bCheckingPlayerName = false;
	SetNameInputEnabled(true);

	if (!bAvailable)
	{
		PendingPlayerName.Empty();
		RejectPlayerName(FText::FromString(TEXT("이미 사용 중인 닉네임입니다.")));
		return;
	}

	const FString ConfirmedPlayerName = PendingPlayerName;
	PendingPlayerName.Empty();
	CompletePlayerNameConfirmation(ConfirmedPlayerName);
}

void UNGJNameWidget::HandleNameCheckFailed(
	const int32 StatusCode,
	const FString ErrorMessage
)
{
	if (!bCheckingPlayerName)
	{
		return;
	}

	bCheckingPlayerName = false;
	PendingPlayerName.Empty();
	SetNameInputEnabled(true);
	ShowNameError(FText::FromString(
		TEXT("닉네임 중복 확인에 실패했습니다. 다시 시도해 주세요.")
	));
	OnInvalidPlayerName();
	FocusNameInput();

	UE_LOG(
		LogTemp,
		Error,
		TEXT("닉네임 중복 확인 실패. StatusCode=%d, Error=%s"),
		StatusCode,
		*ErrorMessage
	);
}

bool UNGJNameWidget::ValidatePlayerName(
	const FString& PlayerName,
	FText& OutErrorMessage
) const
{
	const int32 SafeMinLength = FMath::Max(1, MinPlayerNameLength);
	const int32 SafeMaxLength = FMath::Max(SafeMinLength, MaxPlayerNameLength);
	if (PlayerName.Len() < SafeMinLength || PlayerName.Len() > SafeMaxLength)
	{
		OutErrorMessage = FText::Format(
			FText::FromString(TEXT("닉네임은 {0}자 이상 {1}자 이하로 입력해 주세요.")),
			FText::AsNumber(SafeMinLength),
			FText::AsNumber(SafeMaxLength)
		);
		return false;
	}

	for (const TCHAR Character : PlayerName)
	{
		const uint32 CodePoint = static_cast<uint32>(Character);
		const bool bIsStandaloneHangulJamo =
			(CodePoint >= 0x1100 && CodePoint <= 0x11FF)
			|| (CodePoint >= 0x3130 && CodePoint <= 0x318F)
			|| (CodePoint >= 0xA960 && CodePoint <= 0xA97F)
			|| (CodePoint >= 0xD7B0 && CodePoint <= 0xD7FF)
			|| (CodePoint >= 0xFFA0 && CodePoint <= 0xFFDC);

		if (bIsStandaloneHangulJamo)
		{
			OutErrorMessage = FText::FromString(
				TEXT("자음이나 모음만 있는 글자는 사용할 수 없습니다.")
			);
			return false;
		}
	}

	OutErrorMessage = FText::GetEmpty();
	return true;
}

void UNGJNameWidget::CompletePlayerNameConfirmation(const FString& PlayerName)
{
	UPlayerProfileSubsystem& PlayerProfileSubsystem =
		UPlayerProfileSubsystem::Get(this);

	if (!PlayerProfileSubsystem.SetPlayerName(PlayerName))
	{
		ShowNameError(FText::FromString(TEXT("닉네임을 저장하지 못했습니다.")));
		OnInvalidPlayerName();
		FocusNameInput();
		return;
	}

	NameField->SetText(FText::FromString(
		PlayerProfileSubsystem.GetPlayerName()
	));

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		if (APlayerState* PlayerState =
			PlayerController->GetPlayerState<APlayerState>())
		{
			PlayerState->SetPlayerName(PlayerProfileSubsystem.GetPlayerName());
		}
	}

	OnPlayerNameConfirmed.Broadcast(PlayerProfileSubsystem.GetPlayerName());
	RemoveFromParent();
}

void UNGJNameWidget::RejectPlayerName(const FText& ErrorMessage)
{
	USoundSubsystem::Get(this).PlaySFXByName(TEXT("WrongRequest"));

	if (NameField)
	{
		NameField->SetText(FText::GetEmpty());
	}

	PlayNameInputShake();
	ShowNameError(ErrorMessage);
	OnInvalidPlayerName();
	FocusNameInput();
}

void UNGJNameWidget::PlayNameInputShake()
{
	if (!NameField
		|| NameInputShakeDuration <= 0.0f
		|| NameInputShakeDistance <= 0.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!bNameInputShakeActive)
	{
		NameFieldBaseTranslation = NameField->GetRenderTransform().Translation;
		bNameInputShakeActive = true;
	}

	NameInputShakeElapsed = 0.0f;
	NameField->SetRenderTranslation(NameFieldBaseTranslation);

	World->GetTimerManager().ClearTimer(NameInputShakeTimerHandle);
	World->GetTimerManager().SetTimer(
		NameInputShakeTimerHandle,
		this,
		&ThisClass::UpdateNameInputShake,
		FMath::Max(0.01f, NameInputShakeInterval),
		true
	);
}

void UNGJNameWidget::UpdateNameInputShake()
{
	if (!NameField)
	{
		StopNameInputShake();
		return;
	}

	NameInputShakeElapsed += FMath::Max(0.01f, NameInputShakeInterval);
	if (NameInputShakeElapsed >= NameInputShakeDuration)
	{
		StopNameInputShake();
		return;
	}

	const float Progress = NameInputShakeElapsed / NameInputShakeDuration;
	const float Damping = 1.0f - Progress;
	const float HorizontalOffset =
		FMath::Sin(Progress * UE_PI * 8.0f) * NameInputShakeDistance * Damping;

	NameField->SetRenderTranslation(
		NameFieldBaseTranslation + FVector2D(HorizontalOffset, 0.0f)
	);
}

void UNGJNameWidget::StopNameInputShake()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NameInputShakeTimerHandle);
	}

	if (bNameInputShakeActive && NameField)
	{
		NameField->SetRenderTranslation(NameFieldBaseTranslation);
	}

	NameInputShakeElapsed = 0.0f;
	bNameInputShakeActive = false;
}

void UNGJNameWidget::ShowNameError(const FText& ErrorMessage)
{
	if (!NameErrorText)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NameErrorFadeTimerHandle);
	}

	NameErrorFadeElapsed = 0.0f;
	NameErrorText->SetText(ErrorMessage);
	NameErrorText->SetRenderOpacity(1.0f);
	NameErrorText->SetVisibility(ESlateVisibility::HitTestInvisible);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (NameErrorFadeDuration <= 0.0f)
	{
		if (NameErrorDisplayDuration <= 0.0f)
		{
			HideNameError();
			return;
		}

		World->GetTimerManager().SetTimer(
			NameErrorFadeTimerHandle,
			this,
			&ThisClass::HideNameError,
			NameErrorDisplayDuration,
			false
		);
		return;
	}

	World->GetTimerManager().SetTimer(
		NameErrorFadeTimerHandle,
		this,
		&ThisClass::UpdateNameErrorFade,
		FMath::Max(0.01f, NameErrorFadeInterval),
		true,
		FMath::Max(0.0f, NameErrorDisplayDuration)
	);
}

void UNGJNameWidget::UpdateNameErrorFade()
{
	if (!NameErrorText)
	{
		HideNameError();
		return;
	}

	NameErrorFadeElapsed += FMath::Max(0.01f, NameErrorFadeInterval);
	const float FadeProgress = FMath::Clamp(
		NameErrorFadeElapsed / FMath::Max(0.01f, NameErrorFadeDuration),
		0.0f,
		1.0f
	);
	NameErrorText->SetRenderOpacity(1.0f - FadeProgress);

	if (FadeProgress >= 1.0f)
	{
		HideNameError();
	}
}

void UNGJNameWidget::HideNameError()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NameErrorFadeTimerHandle);
	}

	if (NameErrorText)
	{
		NameErrorText->SetText(FText::GetEmpty());
		NameErrorText->SetRenderOpacity(0.0f);
		NameErrorText->SetVisibility(ESlateVisibility::Hidden);
	}

	NameErrorFadeElapsed = 0.0f;
}

void UNGJNameWidget::SetNameInputEnabled(const bool bEnabled)
{
	if (NameField)
	{
		NameField->SetIsEnabled(bEnabled);
	}

	if (ConfirmButton)
	{
		ConfirmButton->SetIsEnabled(bEnabled);
	}
}

void UNGJNameWidget::HandleConfirmButtonClicked()
{
	ConfirmPlayerName();
}

void UNGJNameWidget::HandleNameTextCommitted(
	const FText& Text,
	const ETextCommit::Type CommitMethod
)
{
	if (CommitMethod != ETextCommit::OnEnter)
	{
		return;
	}

	ConfirmPlayerName();
}

void UNGJNameWidget::HandleNameTextChanged(const FText& Text)
{
	if (!NameField || bUpdatingNameFieldText)
	{
		return;
	}

	const int32 SafeMaxLength = FMath::Max(1, MaxPlayerNameLength);
	const FString EnteredName = Text.ToString();
	if (EnteredName.Len() <= SafeMaxLength)
	{
		return;
	}

	TGuardValue<bool> UpdatingGuard(bUpdatingNameFieldText, true);
	NameField->SetText(FText::FromString(EnteredName.Left(SafeMaxLength)));
}
