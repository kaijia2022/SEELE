#include "./Items/WorldItemActor.h"

#include "./Components/InventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"

AWorldItemActor::AWorldItemActor()
{
    PrimaryActorTick.bCanEverTick = false;

    /*
     * The server owns this Actor and its destruction will be propagated
     * to clients.
     */
    bReplicates = true;
    SetReplicateMovement(false);

    SceneRoot =
        CreateDefaultSubobject<USceneComponent>(
            TEXT("SceneRoot")
        );

    SetRootComponent(SceneRoot);

    ItemMesh =
        CreateDefaultSubobject<UStaticMeshComponent>(
            TEXT("ItemMesh")
        );

    ItemMesh->SetupAttachment(SceneRoot);
}

bool AWorldItemActor::CanInteract_Implementation(
    APawn* InteractingPawn
) const
{
    if (
        !IsValid(InteractingPawn) ||
        ItemId.IsNone() ||
        Quantity <= 0
    )
    {
        return false;
    }

    return IsValid(
        InteractingPawn->FindComponentByClass<
            UInventoryComponent
        >()
    );
}

FText AWorldItemActor::GetInteractionText_Implementation(
    APawn* InteractingPawn
) const
{
    return FText::Format(
        NSLOCTEXT(
            "Interaction",
            "PickupItemFormat",
            "Pick up {0} x{1}"
        ),
        FText::FromName(ItemId),
        FText::AsNumber(Quantity)
    );
}

void AWorldItemActor::Interact_Implementation(
    APawn* InteractingPawn
)
{
    if (
        !HasAuthority() ||
        !IsValid(InteractingPawn)
    )
    {
        return;
    }

    UInventoryComponent* Inventory =
        InteractingPawn->FindComponentByClass<
            UInventoryComponent
        >();

    if (!IsValid(Inventory))
    {
        return;
    }

    if (
        Inventory->TryAddPrototypeItem(
            ItemId,
            Quantity
        )
    )
    {
        /*
         * Because this Actor replicates, server-side destruction removes
         * the item for all connected clients.
         */
        Destroy();
    }
}