// Copyright Epic Games, Inc. All Rights Reserved.


#include "SEELEPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"

ASEELEPlayerController::ASEELEPlayerController()
{
    bReplicates = true;
}

void ASEELEPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // The server has PlayerControllers for every connected player,
    // but only a locally controlled PlayerController has a LocalPlayer.
    if (!IsLocalController())
    {
        return;
    }

    ULocalPlayer* LocalPlayer = GetLocalPlayer();

    if (!IsValid(LocalPlayer))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("%s has no valid LocalPlayer."),
            *GetName()
        );
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
        LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

    if (!IsValid(InputSubsystem))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("Enhanced Input subsystem was not found for %s."),
            *GetName()
        );
        return;
    }

    if (!IsValid(DefaultGameplayMappingContext))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "DefaultGameplayMappingContext is not assigned on %s."
            ),
            *GetName()
        );
        return;
    }

    InputSubsystem->AddMappingContext(
        DefaultGameplayMappingContext,
        0
    );

    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
    SetShowMouseCursor(false);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("Added gameplay input mapping context for %s."),
        *GetName()
    );

    if (
        IsLocalController() &&
        PlayerHUDWidgetClass
        )
    {
        PlayerHUDWidget =
            CreateWidget<UUserWidget>(
                this,
                PlayerHUDWidgetClass
            );

        if (PlayerHUDWidget)
        {
            PlayerHUDWidget->AddToViewport();
        }
    }
}