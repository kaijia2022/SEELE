// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SEELEGameMode.generated.h"

/**
 *  Simple GameMode for a first person game
 */
UCLASS(abstract)
class ASEELEGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASEELEGameMode();

	UFUNCTION(BlueprintCallable, Category = "Player")
	void RespawnPlayer(AController* Controller);
};



