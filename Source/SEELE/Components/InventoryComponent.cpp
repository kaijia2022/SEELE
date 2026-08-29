#include "../Components/InventoryComponent.h"
#include "../Items/WorldItemActor.h"
#include "../Items/ItemDefinition.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"


void UInventoryComponent::
ServerDropItem_Implementation(
    UItemDefinition* ItemDefinition,
    int32 Quantity
)
{
    AActor* OwnerActor = GetOwner();

    // ------------------------------------------------------------
    // Validation
    // ------------------------------------------------------------

    if (
        !IsValid(OwnerActor) ||
        !OwnerActor->HasAuthority() ||
        !IsValid(ItemDefinition) ||
        Quantity <= 0
        )
    {
        return;
    }

    if (!WorldItemActorClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "Cannot drop item from %s: "
                "WorldItemActorClass is not assigned."
            ),
            *GetNameSafe(OwnerActor)
        );

        return;
    }

    /*
     * Never trust the client-provided quantity.
     */
    const int32 OwnedQuantity =
        GetTotalQuantity(ItemDefinition);

    if (OwnedQuantity < Quantity)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "Drop rejected for %s: "
                "requested %d x %s but owns only %d."
            ),
            *GetNameSafe(OwnerActor),
            Quantity,
            *GetNameSafe(ItemDefinition),
            OwnedQuantity
        );

        return;
    }


    // ------------------------------------------------------------
    // Determine drop position.
    // ------------------------------------------------------------

    const FVector Forward =
        OwnerActor->GetActorForwardVector();

    const FVector SpawnLocation =
        OwnerActor->GetActorLocation()
        + Forward * DropDistance
        + FVector(
            0.0f,
            0.0f,
            DropHeightOffset
        );

    const FRotator SpawnRotation(
        0.0f,
        OwnerActor->GetActorRotation().Yaw,
        0.0f
    );


    // ------------------------------------------------------------
    // Remove from inventory first.
    // ------------------------------------------------------------

    if (
        !RemoveItem(
            ItemDefinition,
            Quantity
        )
        )
    {
        return;
    }


    // ------------------------------------------------------------
    // Spawn replicated world item.
    // ------------------------------------------------------------

    FActorSpawnParameters SpawnParams;

    SpawnParams.Owner = OwnerActor;

    SpawnParams.Instigator =
        Cast<APawn>(OwnerActor);

    SpawnParams.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::
        AdjustIfPossibleButAlwaysSpawn;


    AWorldItemActor* DroppedItem =
        GetWorld()->SpawnActor<
        AWorldItemActor
        >(
            WorldItemActorClass,
            SpawnLocation,
            SpawnRotation,
            SpawnParams
        );


    // ------------------------------------------------------------
    // Roll back inventory if spawning somehow failed.
    // ------------------------------------------------------------

    if (!IsValid(DroppedItem))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "Failed to spawn dropped %s. "
                "Restoring item to inventory."
            ),
            *GetNameSafe(ItemDefinition)
        );

        const int32 Remaining =
            TryAddItem(
                ItemDefinition,
                Quantity
            );

        if (Remaining > 0)
        {
            /*
             * This should be practically impossible because removing
             * the item just created enough room to restore it.
             */
            UE_LOG(
                LogTemp,
                Error,
                TEXT(
                    "CRITICAL: Could not completely "
                    "restore failed drop. Remaining=%d"
                ),
                Remaining
            );
        }

        return;
    }


    DroppedItem->InitializeItem(
        ItemDefinition,
        Quantity
    );


    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "%s dropped %d x %s"
        ),
        *GetNameSafe(OwnerActor),
        Quantity,
        *GetNameSafe(ItemDefinition)
    );
}

void UInventoryComponent::RequestDropItem(
    UItemDefinition* ItemDefinition,
    int32 Quantity
)
{
    if (
        !IsValid(ItemDefinition) ||
        Quantity <= 0
        )
    {
        return;
    }

    AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return;
    }

    /*
     * Listen-server host already has authority.
     */
    if (OwnerActor->HasAuthority())
    {
        ServerDropItem_Implementation(
            ItemDefinition,
            Quantity
        );
    }
    else
    {
        /*
         * Remote client's request travels to server.
         */
        ServerDropItem(
            ItemDefinition,
            Quantity
        );
    }
}

// ============================================================================
// FInventoryList
// ============================================================================

void FInventoryList::PostReplicatedReceive(
    const FFastArraySerializer::
    FPostReplicatedReceiveParameters&
    Parameters
)
{
    if (OwnerComponent)
    {
        OwnerComponent->
            HandleReplicatedInventoryChanged();
    }
}


// ============================================================================
// UInventoryComponent
// ============================================================================

UInventoryComponent::UInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    SetIsReplicatedByDefault(true);

    /*
     * Local-only back-reference used by Fast Array replication callbacks.
     */
    InventoryList.SetOwnerComponent(this);
}


void UInventoryComponent::BeginPlay()
{
    Super::BeginPlay();

    /*
     * Set this again at runtime for clarity/safety.
     */
    InventoryList.SetOwnerComponent(this);
}


void UInventoryComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>&
    OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(
        OutLifetimeProps
    );

    /*
     * Player inventory is private.
     *
     * Server always owns authoritative state.
     * Only the Pawn's owning client receives this Fast Array.
     */
    DOREPLIFETIME_CONDITION(
        UInventoryComponent,
        InventoryList,
        COND_OwnerOnly
    );
}


// ============================================================================
// ADD
// ============================================================================

int32 UInventoryComponent::TryAddItem(
    UItemDefinition* ItemDefinition,
    int32 Quantity
)
{
    AActor* OwnerActor = GetOwner();

    // ------------------------------------------------------------------------
    // Validation
    // ------------------------------------------------------------------------

    if (
        !IsValid(OwnerActor) ||
        !OwnerActor->HasAuthority()
        )
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "TryAddItem rejected: inventory owner "
                "does not have authority."
            )
        );

        return Quantity;
    }

    if (
        !IsValid(ItemDefinition) ||
        Quantity <= 0
        )
    {
        return Quantity;
    }

    const int32 MaxStackSize =
        FMath::Max(
            ItemDefinition->MaxStackSize,
            1
        );

    int32 RemainingQuantity = Quantity;

    bool bInventoryChanged = false;


    // ------------------------------------------------------------------------
    // Phase 1:
    // Fill existing incomplete stacks first.
    // ------------------------------------------------------------------------

    for (
        FInventoryEntry& Entry :
        InventoryList.Entries
        )
    {
        if (RemainingQuantity <= 0)
        {
            break;
        }

        if (
            Entry.ItemDefinition !=
            ItemDefinition
            )
        {
            continue;
        }

        if (
            Entry.Quantity >= MaxStackSize
            )
        {
            continue;
        }

        const int32 FreeSpace =
            MaxStackSize - Entry.Quantity;

        const int32 AmountToAdd =
            FMath::Min(
                RemainingQuantity,
                FreeSpace
            );

        Entry.Quantity += AmountToAdd;

        RemainingQuantity -= AmountToAdd;

        /*
         * REQUIRED:
         * Existing item changed.
         */
        InventoryList.MarkItemDirty(
            Entry
        );

        bInventoryChanged = true;
    }


    // ------------------------------------------------------------------------
    // Phase 2:
    // Create new stacks while slots remain.
    // ------------------------------------------------------------------------

    while (
        RemainingQuantity > 0 &&
        InventoryList.Entries.Num() <
        MaxSlots
        )
    {
        FInventoryEntry& NewEntry =
            InventoryList.Entries.
            AddDefaulted_GetRef();

        NewEntry.ItemDefinition =
            ItemDefinition;

        NewEntry.Quantity =
            FMath::Min(
                RemainingQuantity,
                MaxStackSize
            );

        RemainingQuantity -=
            NewEntry.Quantity;

        /*
         * REQUIRED:
         * A newly added Fast Array item must also be marked dirty.
         */
        InventoryList.MarkItemDirty(
            NewEntry
        );

        bInventoryChanged = true;
    }


    // ------------------------------------------------------------------------
    // Notify local authoritative side.
    // ------------------------------------------------------------------------

    if (bInventoryChanged)
    {
        NotifyInventoryChanged();

        /*
         * Ask Unreal to consider this Actor promptly for replication.
         */
        OwnerActor->ForceNetUpdate();
    }


    const int32 AddedQuantity =
        Quantity - RemainingQuantity;

    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "%s added %d/%d x %s. "
            "Remaining=%d Slots=%d/%d"
        ),
        *GetNameSafe(OwnerActor),
        AddedQuantity,
        Quantity,
        *GetNameSafe(ItemDefinition),
        RemainingQuantity,
        InventoryList.Entries.Num(),
        MaxSlots
    );

    return RemainingQuantity;
}


// ============================================================================
// REMOVE
// ============================================================================

bool UInventoryComponent::RemoveItem(
    UItemDefinition* ItemDefinition,
    int32 Quantity
)
{
    AActor* OwnerActor = GetOwner();

    // ------------------------------------------------------------------------
    // Validation
    // ------------------------------------------------------------------------

    if (
        !IsValid(OwnerActor) ||
        !OwnerActor->HasAuthority() ||
        !IsValid(ItemDefinition) ||
        Quantity <= 0
        )
    {
        return false;
    }

    /*
     * Make removal atomic:
     *
     * if the inventory does not contain the entire requested amount,
     * don't modify anything.
     */
    if (
        GetTotalQuantity(ItemDefinition) <
        Quantity
        )
    {
        return false;
    }

    int32 RemainingToRemove =
        Quantity;

    bool bChangedExistingEntry =
        false;

    bool bRemovedEntry =
        false;


    // ------------------------------------------------------------------------
    // Remove from the end of the array.
    // ------------------------------------------------------------------------

    for (
        int32 Index =
        InventoryList.Entries.Num() - 1;

        Index >= 0 &&
        RemainingToRemove > 0;

        --Index
        )
    {
        FInventoryEntry& Entry =
            InventoryList.Entries[Index];

        if (
            Entry.ItemDefinition !=
            ItemDefinition
            )
        {
            continue;
        }

        const int32 AmountToRemove =
            FMath::Min(
                Entry.Quantity,
                RemainingToRemove
            );

        Entry.Quantity -=
            AmountToRemove;

        RemainingToRemove -=
            AmountToRemove;


        if (Entry.Quantity <= 0)
        {
            InventoryList.Entries.
                RemoveAt(Index);

            bRemovedEntry = true;
        }
        else
        {
            /*
             * Entry remains but quantity changed.
             */
            InventoryList.MarkItemDirty(
                Entry
            );

            bChangedExistingEntry = true;
        }
    }


    /*
     * Fast Array deletion requires MarkArrayDirty().
     */
    if (bRemovedEntry)
    {
        InventoryList.MarkArrayDirty();
    }


    if (
        bRemovedEntry ||
        bChangedExistingEntry
        )
    {
        NotifyInventoryChanged();

        OwnerActor->ForceNetUpdate();
    }


    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "%s removed %d x %s"
        ),
        *GetNameSafe(OwnerActor),
        Quantity,
        *GetNameSafe(ItemDefinition)
    );

    return true;
}


// ============================================================================
// QUERIES
// ============================================================================

int32 UInventoryComponent::GetTotalQuantity(
    UItemDefinition* ItemDefinition
) const
{
    if (!IsValid(ItemDefinition))
    {
        return 0;
    }

    int32 TotalQuantity = 0;

    for (
        const FInventoryEntry& Entry :
        InventoryList.Entries
        )
    {
        if (
            Entry.ItemDefinition ==
            ItemDefinition
            )
        {
            TotalQuantity +=
                Entry.Quantity;
        }
    }

    return TotalQuantity;
}


// ============================================================================
// NOTIFICATION
// ============================================================================

void UInventoryComponent::
NotifyInventoryChanged()
{
    OnInventoryChanged.Broadcast();
}


void UInventoryComponent::
HandleReplicatedInventoryChanged()
{
    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "Fast Array inventory replicated "
            "to %s. Stacks=%d"
        ),
        *GetNameSafe(GetOwner()),
        InventoryList.Entries.Num()
    );

    OnInventoryChanged.Broadcast();
}