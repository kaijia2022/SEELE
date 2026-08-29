// Fill out your copyright notice in the Description page of Project Settings.


#include "../Components/InteractionComponent.h"
#include "../Interaction/Interactable.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UInteractionComponent::UInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    /*
     * The focused object will be calculated locally from the owning
     * player's camera. It should not be replicated.
     *
     * Actual interaction requests will later be sent to the server.
     */
    SetIsReplicatedByDefault(false);
}

void UInteractionComponent::BeginPlay()
{
    Super::BeginPlay();

    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!IsValid(OwnerPawn))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "InteractionComponent owner %s is not a Pawn."
            ),
            *GetNameSafe(GetOwner())
        );
        return;
    }

    /*
     * Only the local player's copy needs to search for what the local
     * camera is looking at.
     */
    if (OwnerPawn->IsLocallyControlled())
    {
        GetWorld()->GetTimerManager().SetTimer(
            FocusTimerHandle,
            this,
            &UInteractionComponent::UpdateFocus,
            FocusUpdateInterval,
            true,
            0.0f
        );
    }
}

void UInteractionComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason
)
{
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(
            FocusTimerHandle
        );
    }

    Super::EndPlay(EndPlayReason);
}

AActor* UInteractionComponent::FindInteractableFromView(
    FHitResult* OutHit
) const
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!IsValid(OwnerPawn) || !IsValid(GetWorld()))
    {
        return nullptr;
    }

    FVector ViewLocation;
    FRotator ViewRotation;

    /*
     * PlayerController viewpoint normally represents the active camera.
     * Fall back to the Pawn eye position if no PlayerController exists.
     */
    if (
        APlayerController* PlayerController =
        Cast<APlayerController>(OwnerPawn->GetController())
        )
    {
        PlayerController->GetPlayerViewPoint(
            ViewLocation,
            ViewRotation
        );
    }
    else
    {
        OwnerPawn->GetActorEyesViewPoint(
            ViewLocation,
            ViewRotation
        );
    }

    const FVector TraceEnd =
        ViewLocation +
        ViewRotation.Vector() * InteractionDistance;

    FCollisionQueryParams QueryParams(
        SCENE_QUERY_STAT(InteractionTrace),
        false,
        OwnerPawn
    );

    FHitResult HitResult;

    const bool bHit = GetWorld()->LineTraceSingleByChannel(
        HitResult,
        ViewLocation,
        TraceEnd,
        TraceChannel,
        QueryParams
    );

    if (OutHit)
    {
        *OutHit = HitResult;
    }

    if (!bHit)
    {
        return nullptr;
    }

    AActor* HitActor = HitResult.GetActor();

    if (
        !IsValid(HitActor) ||
        !HitActor->GetClass()->ImplementsInterface(
            UInteractable::StaticClass()
        )
        )
    {
        return nullptr;
    }

    if (
        !IInteractable::Execute_CanInteract(
            HitActor,
            OwnerPawn
        )
        )
    {
        return nullptr;
    }

    return HitActor;
}

void UInteractionComponent::UpdateFocus()
{
    AActor* NewFocusedActor =
        FindInteractableFromView();

    SetFocusedActor(NewFocusedActor);

#if !UE_BUILD_SHIPPING
    if (
        bShowDebugPrompt &&
        GEngine &&
        IsValid(GetOwner())
        )
    {
        const FString Prompt =
            IsValid(FocusedActor)
            ? FString::Printf(
                TEXT("[E] %s"),
                *CurrentInteractionText.ToString()
            )
            : TEXT("");

        GEngine->AddOnScreenDebugMessage(
            static_cast<uint64>(
                GetOwner()->GetUniqueID()
                ),
            FocusUpdateInterval + 0.15f,
            FColor::Cyan,
            Prompt
        );
    }
#endif
}

void UInteractionComponent::SetFocusedActor(
    AActor* NewFocusedActor
)
{
    FText NewInteractionText = FText::GetEmpty();

    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (
        IsValid(NewFocusedActor) &&
        IsValid(OwnerPawn)
        )
    {
        NewInteractionText =
            IInteractable::Execute_GetInteractionText(
                NewFocusedActor,
                OwnerPawn
            );
    }

    const bool bActorChanged =
        FocusedActor != NewFocusedActor;

    const bool bTextChanged =
        !CurrentInteractionText.EqualTo(
            NewInteractionText
        );

    if (!bActorChanged && !bTextChanged)

    {
        return;
    }

    FocusedActor = NewFocusedActor;
    CurrentInteractionText = NewInteractionText;

    OnFocusedInteractableChanged.Broadcast(
        FocusedActor,
        CurrentInteractionText
    );
}

void UInteractionComponent::TryInteract()
{
    AActor* RequestedTarget = FocusedActor;

    if (!IsValid(RequestedTarget))
    {
        return;
    }

    /*
     * A Listen Server's local player already runs on the server.
     * Remote clients must send the request to the server.
     */
    if (GetOwner()->HasAuthority())
    {
        ServerRequestInteract_Implementation(
            RequestedTarget
        );
    }
    else
    {
        ServerRequestInteract(RequestedTarget);
    }
}

void UInteractionComponent::ServerRequestInteract_Implementation(
    AActor* RequestedTarget
)
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (
        !IsValid(OwnerPawn) ||
        !IsValid(RequestedTarget)
        )
    {
        return;
    }

    if (
        !RequestedTarget->GetClass()->ImplementsInterface(
            UInteractable::StaticClass()
        )
        )
    {
        return;
    }

    /*
     * Basic distance validation before performing the more exact trace.
     */
    const float MaximumDistance =
        InteractionDistance + 75.0f;

    const float DistanceSquared =
        FVector::DistSquared(
            OwnerPawn->GetActorLocation(),
            RequestedTarget->GetActorLocation()
        );

    if (
        DistanceSquared >
        FMath::Square(MaximumDistance)
        )
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "Rejected interaction: %s is too far from %s."
            ),
            *GetNameSafe(RequestedTarget),
            *GetNameSafe(OwnerPawn)
        );

        return;
    }

    /*
     * The server traces independently and confirms that the requested
     * Actor is still the Actor in front of the player.
     */
    AActor* ServerTraceTarget =
        FindInteractableFromView();

    if (ServerTraceTarget != RequestedTarget)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "Rejected interaction: client target %s "
                "did not match server trace target %s."
            ),
            *GetNameSafe(RequestedTarget),
            *GetNameSafe(ServerTraceTarget)
        );

        return;
    }

    if (
        !IInteractable::Execute_CanInteract(
            RequestedTarget,
            OwnerPawn
        )
        )
    {
        return;
    }

    IInteractable::Execute_Interact(
        RequestedTarget,
        OwnerPawn
    );
}

