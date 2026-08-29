// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SEELEPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;

UCLASS()
class SEELE_API ASEELEPlayerController
    : public APlayerController
{
    GENERATED_BODY()

public:
    ASEELEPlayerController();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input"
    )
    TObjectPtr<UInputMappingContext> DefaultGameplayMappingContext;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "UI",
        meta = (AllowPrivateAccess = "true")
    )
    TSubclassOf<UUserWidget> PlayerHUDWidgetClass;

    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> PlayerHUDWidget;
};
