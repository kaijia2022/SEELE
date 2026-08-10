// Copyright Epic Games, Inc. All Rights Reserved.
#include "Core/SEELEGameMode.h"

#include "Character/SEELECharacter.h"
#include "Core/SEELEGameState.h"
#include "Core/SEELEPlayerController.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

ASEELEGameMode::ASEELEGameMode()
{
    DefaultPawnClass =
        ASEELECharacter::StaticClass();

    PlayerControllerClass =
        ASEELEPlayerController::StaticClass();

    GameStateClass =
        ASEELEGameState::StaticClass();
}

void ASEELEGameMode::RespawnPlayer(
    AController* Controller
)
{
    if (!HasAuthority() || !IsValid(Controller))
    {
        return;
    }

    if (APawn* CurrentPawn = Controller->GetPawn())
    {
        Controller->UnPossess();
        CurrentPawn->Destroy();
    }

    RestartPlayer(Controller);
}
