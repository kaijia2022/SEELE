// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

class APawn;

/**
 * Implemented by Actors that can be used by a player.
 *
 * Examples:
 * - Doors
 * - World items
 * - Containers
 * - Generators
 * - Vehicles
 */
/**
 * Reflection class for the interactable interface.
 */
UINTERFACE(BlueprintType, Blueprintable)
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface implemented by gameplay objects
 * such as doors, pickups and containers.
 */
class SEELE_API IInteractable
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
    /**
     * Returns whether this Pawn may currently interact with the Actor.
     *
     * This function is checked locally for focus presentation and checked
     * again by the server before gameplay state is changed.
     */
    UFUNCTION(
        BlueprintNativeEvent,   //allows each interaction to be implemented in C++, Blueprint, Or C++ with Blueprint overrides
        BlueprintCallable,
        Category = "Interaction"
    )
    bool CanInteract(APawn* InteractingPawn) const;

    /** Text displayed to the player while looking at the Actor. */
    UFUNCTION(
        BlueprintNativeEvent,
        BlueprintCallable,
        Category = "Interaction"
    )
    FText GetInteractionText(APawn* InteractingPawn) const;

    UFUNCTION(
        BlueprintNativeEvent,
        BlueprintCallable,
        Category = "Interaction"
    )
    void Interact(APawn* InteractingPawn);
};
