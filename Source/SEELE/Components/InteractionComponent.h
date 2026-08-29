// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

class AActor;
struct FHitResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FOnFocusedInteractableChanged,
    AActor*,
    FocusedActor,
    FText,
    InteractionText
);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SEELE_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

    /** Called by the character when IA_Interact is pressed. */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void TryInteract();

    UFUNCTION(BlueprintPure, Category = "Interaction")
    AActor* GetFocusedActor() const
    {
        return FocusedActor;
    }

    UFUNCTION(BlueprintPure, Category = "Interaction")
    FText GetCurrentInteractionText() const
    {
        return CurrentInteractionText;
    }

    /**
     * Day 4 UI can bind directly to this delegate.
     */
    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnFocusedInteractableChanged OnFocusedInteractableChanged;

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    /**
    * Runs on the authoritative server.
    *
    * We pass the requested target, but the server performs its own trace
    * and validation rather than trusting the client.
    */
    UFUNCTION(Server, Reliable)
    void ServerRequestInteract(AActor* RequestedTarget);

private:
    /** Updates the local player's focused Actor. */
    void UpdateFocus();

    /** Performs a trace from the player's viewpoint. */
    AActor* FindInteractableFromView(
        FHitResult* OutHit = nullptr
    ) const;

    void SetFocusedActor(AActor* NewFocusedActor);

    /**
     * Maximum interaction distance in Unreal units.
     * Approximately 300 cm / 3 metres.
     */
    UPROPERTY(
        EditDefaultsOnly,
        Category = "Interaction",
        meta = (ClampMin = "50.0")
    )
    float InteractionDistance = 300.0f;

    /**
    * Focus does not need to be recalculated every rendered frame.
    * 0.1 seconds gives approximately 10 checks per second.
    */
    UPROPERTY(
        EditDefaultsOnly,
        Category = "Interaction",
        meta = (ClampMin = "0.02")
    )
    float FocusUpdateInterval = 0.1f;

    UPROPERTY(EditDefaultsOnly, Category = "Interaction")
    TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

    /** Temporary on-screen prompt until the real HUD is built. */
    UPROPERTY(EditDefaultsOnly, Category = "Interaction|Debug")
    bool bShowDebugPrompt = false;

    /**
     * Local-only. Do not mark this property Replicated.
     */
    UPROPERTY(Transient)
    TObjectPtr<AActor> FocusedActor;

    FText CurrentInteractionText;

    FTimerHandle FocusTimerHandle;
};
