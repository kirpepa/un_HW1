#include "HW1PlayerController.h"
#include "HW1.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "HW1Character.h"
#include "HW3/HW3Torch.h"
#include "InputAction.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Widgets/Input/SVirtualJoystick.h"

void AHW1PlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (IsLocalPlayerController() && ShouldUseTouchControls() && MobileControlsWidgetClass)
    {
        MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);
        if (MobileControlsWidget)
        {
            MobileControlsWidget->AddToPlayerScreen(0);
        }
        else
        {
            UE_LOG(LogHW1, Error, TEXT("Could not create mobile controls."));
        }
    }
}

void AHW1PlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!IsLocalPlayerController())
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* Subsystem =
        ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    if (!Subsystem)
    {
        return;
    }

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
    {
        if (!TorchMapping)
        {
            TorchAction = NewObject<UInputAction>(this, TEXT("IA_ToggleTorch"));
            TorchAction->ValueType = EInputActionValueType::Boolean;
            TorchMapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Torch"));
            TorchMapping->MapKey(TorchAction, EKeys::F);
        }
        Subsystem->AddMappingContext(TorchMapping, 0);
        EnhancedInput->BindAction(TorchAction, ETriggerEvent::Started, this, &AHW1PlayerController::ToggleTorch);
    }

    for (UInputMappingContext* Context : DefaultMappingContexts)
    {
        if (Context)
        {
            Subsystem->AddMappingContext(Context, 0);
        }
    }
    if (!ShouldUseTouchControls())
    {
        for (UInputMappingContext* Context : MobileExcludedMappingContexts)
        {
            if (Context)
            {
                Subsystem->AddMappingContext(Context, 0);
            }
        }
    }
}

void AHW1PlayerController::ToggleTorch()
{
    if (AHW1Character* Character = GetPawn<AHW1Character>())
    {
        Character->GetTorch()->Toggle();
    }
}

bool AHW1PlayerController::ShouldUseTouchControls() const
{
    return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
