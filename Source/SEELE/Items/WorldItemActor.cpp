#include "Items/WorldItemActor.h"

#include "Components/InventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Items/ItemDefinition.h"
#include "Net/UnrealNetwork.h"

void AWorldItemActor::BeginPlay()
{
    Super::BeginPlay();

    RefreshVisual();
}


AWorldItemActor::AWorldItemActor()
{
    PrimaryActorTick.bCanEverTick = false;

    bReplicates = true;

    SetReplicateMovement(false);


    SceneRoot =
        CreateDefaultSubobject<
        USceneComponent
        >(
            TEXT("SceneRoot")
        );

    SetRootComponent(SceneRoot);


    ItemMesh =
        CreateDefaultSubobject<
        UStaticMeshComponent
        >(
            TEXT("ItemMesh")
        );

    ItemMesh->SetupAttachment(
        SceneRoot
    );
}


void AWorldItemActor::OnConstruction(
    const FTransform& Transform
)
{
    Super::OnConstruction(Transform);

    RefreshVisual();
}


bool AWorldItemActor::
CanInteract_Implementation(
    APawn* InteractingPawn
) const
{
    if (
        !IsValid(InteractingPawn) ||
        !IsValid(ItemDefinition) ||
        Quantity <= 0
        )
    {
        return false;
    }

    return IsValid(
        InteractingPawn->
        FindComponentByClass<
        UInventoryComponent
        >()
    );
}

void AWorldItemActor::InitializeItem(
    UItemDefinition* InItemDefinition,
    int32 InQuantity
)
{
    if (!HasAuthority())
    {
        return;
    }

    if (
        !IsValid(InItemDefinition) ||
        InQuantity <= 0
        )
    {
        return;
    }

    ItemDefinition = InItemDefinition;
    Quantity = InQuantity;

    RefreshVisual();

    ForceNetUpdate();
}


FText AWorldItemActor::
GetInteractionText_Implementation(
    APawn* InteractingPawn
) const
{
    if (!IsValid(ItemDefinition))
    {
        return FText::FromString(
            TEXT("Unknown item")
        );
    }

    return FText::Format(
        NSLOCTEXT(
            "Interaction",
            "PickupItemFormat",
            "Pick up {0} x{1}"
        ),
        ItemDefinition->DisplayName,
        FText::AsNumber(Quantity)
    );
}


void AWorldItemActor::
Interact_Implementation(
    APawn* InteractingPawn
)
{
    /*
     * World-item mutation is authoritative.
     */
    if (
        !HasAuthority() ||
        !IsValid(InteractingPawn) ||
        !IsValid(ItemDefinition) ||
        Quantity <= 0
        )
    {
        return;
    }


    UInventoryComponent* Inventory =
        InteractingPawn->
        FindComponentByClass<
        UInventoryComponent
        >();

    if (!IsValid(Inventory))
    {
        return;
    }


    const int32 OriginalQuantity =
        Quantity;

    const int32 RemainingQuantity =
        Inventory->TryAddItem(
            ItemDefinition,
            Quantity
        );


    // Nothing fit.
    if (
        RemainingQuantity ==
        OriginalQuantity
        )
    {
        return;
    }


    // Everything fit.
    if (RemainingQuantity <= 0)
    {
        Destroy();

        return;
    }


    /*
     * Only part of the pickup fit.
     *
     * Keep the Actor alive and change its world quantity.
     */
    Quantity = RemainingQuantity;

    ForceNetUpdate();
}


void AWorldItemActor::OnRep_ItemState()
{
    RefreshVisual();
}


void AWorldItemActor::RefreshVisual()
{
    if (
        !IsValid(ItemMesh) ||
        !IsValid(ItemDefinition.Get())
        )
    {
        return;
    }

    if (
        !IsValid(ItemDefinition->WorldMesh.Get())
        )
    {
        return;
    }

    ItemMesh->SetStaticMesh(
        ItemDefinition->WorldMesh.Get()
    );

    ItemMesh->SetRelativeScale3D(
        ItemDefinition->WorldScale
    );

    ItemMesh->SetRelativeRotation(
        ItemDefinition->WorldRotation
    );

    ItemMesh->SetRelativeLocation(
        ItemDefinition->WorldOffset
    );

    ItemMesh->SetVisibility(
        true,
        true
    );
}


void AWorldItemActor::
GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>&
    OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(
        OutLifetimeProps
    );

    DOREPLIFETIME(
        AWorldItemActor,
        ItemDefinition
    );

    DOREPLIFETIME(
        AWorldItemActor,
        Quantity
    );
}