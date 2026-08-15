// Fill out your copyright notice in the Description page of Project Settings.


#include "../Interaction/InteractableDoor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

// Sets default values
AInteractableDoor::AInteractableDoor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = false;

    bReplicates = true;
    SetReplicateMovement(false);

    SceneRoot =
        CreateDefaultSubobject<USceneComponent>(
            TEXT("SceneRoot")
        );

    SetRootComponent(SceneRoot);

    FrameMesh =
        CreateDefaultSubobject<UStaticMeshComponent>(
            TEXT("FrameMesh")
        );

    FrameMesh->SetupAttachment(SceneRoot);

    DoorPivot =
        CreateDefaultSubobject<USceneComponent>(
            TEXT("DoorPivot")
        );

    DoorPivot->SetupAttachment(SceneRoot);

    DoorMesh =
        CreateDefaultSubobject<UStaticMeshComponent>(
            TEXT("DoorMesh")
        );

    DoorMesh->SetupAttachment(DoorPivot);

}

bool AInteractableDoor::CanInteract_Implementation(
    APawn* InteractingPawn
) const
{
    return IsValid(InteractingPawn);
}

FText AInteractableDoor::GetInteractionText_Implementation(
    APawn* InteractingPawn
) const
{
    return bIsOpen
        ? FText::FromString(TEXT("Close door"))
        : FText::FromString(TEXT("Open door"));
}

void AInteractableDoor::Interact_Implementation(
    APawn* InteractingPawn
)
{
    if (!HasAuthority())
    {
        return;
    }

    bIsOpen = !bIsOpen;

    ApplyDoorState();

    /*
     * Request that this replicated change be considered promptly rather
     * than waiting for the normal update interval.
     */
    ForceNetUpdate();
}

void AInteractableDoor::OnRep_IsOpen()
{
    ApplyDoorState();
}

void AInteractableDoor::ApplyDoorState()
{
    if (!IsValid(DoorPivot))
    {
        return;
    }

    DoorPivot->SetRelativeRotation(
        FRotator(
            0.0f,
            bIsOpen ? OpenYaw : 0.0f,
            0.0f
        )
    );
}

void AInteractableDoor::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(
        AInteractableDoor,
        bIsOpen
    );
}

