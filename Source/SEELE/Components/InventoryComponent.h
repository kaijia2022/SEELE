#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "InventoryComponent.generated.h"

class UItemDefinition;
class UInventoryComponent;
class AWorldItemActor;

/**
 * One stack inside an inventory.
 *
 * Example:
 *   WaterBottle x4
 *
 * FFastArraySerializerItem supplies Unreal's internal replication
 * bookkeeping fields such as ReplicationID and ReplicationKey.
 */
USTRUCT(BlueprintType)
struct SEELE_API FInventoryEntry
    : public FFastArraySerializerItem
{
    GENERATED_BODY()

public:

    /** Static definition describing this item type. */
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Inventory"
    )
    TObjectPtr<UItemDefinition> ItemDefinition = nullptr;

    /** Number of items contained in this stack. */
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Inventory"
    )
    int32 Quantity = 0;
};


/**
 * Replicated Fast Array wrapper.
 *
 * Do not use Entries array indices as permanent slot IDs.
 */
USTRUCT(BlueprintType)
struct SEELE_API FInventoryList
    : public FFastArraySerializer
{
    GENERATED_BODY()

public:

    /**
     * This must be a UPROPERTY because Fast Array replication operates
     * on this reflected TArray.
     */
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Inventory"
    )
    TArray<FInventoryEntry> Entries;

    /**
     * Called by Unreal's custom delta replication path.
     */
    bool NetDeltaSerialize(
        FNetDeltaSerializeInfo& DeltaParams
    )
    {
        return FFastArraySerializer::
            FastArrayDeltaSerialize<
            FInventoryEntry,
            FInventoryList
            >(
                Entries,
                DeltaParams,
                *this
            );
    }

    /**
     * Called on the receiving side after a Fast Array replication
     * update has been applied.
     */
    void PostReplicatedReceive(
        const FFastArraySerializer::
        FPostReplicatedReceiveParameters&
        Parameters
    );

    void SetOwnerComponent(
        UInventoryComponent* InOwnerComponent
    )
    {
        OwnerComponent = InOwnerComponent;
    }

private:

    /**
     * Local helper pointer only.
     *
     * This is deliberately NOT a UPROPERTY and is not replicated.
     */
    UInventoryComponent* OwnerComponent = nullptr;
};


/**
 * Tells Unreal that FInventoryList has its own NetDeltaSerialize
 * implementation.
 */
template<>
struct TStructOpsTypeTraits<FInventoryList>
    : public TStructOpsTypeTraitsBase2<
    FInventoryList
    >
{
    enum
    {
        WithNetDeltaSerializer = true
    };
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FOnInventoryChanged
);


/**
 * Server-authoritative player inventory.
 *
 * Player inventory contents replicate only to their owning client.
 */
UCLASS(
    ClassGroup = (Survival),
    meta = (BlueprintSpawnableComponent)
)
class SEELE_API UInventoryComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:

    UInventoryComponent();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>&
        OutLifetimeProps
    ) const override;

    /**
     * Attempt to add Quantity items.
     *
     * SERVER ONLY.
     *
     * Return value:
     *   number of items that could NOT be added.
     *
     * Example:
     *   TryAddItem(Water, 10)
     *   returns 3
     *
     * means:
     *   7 were added
     *   3 did not fit.
     */
    int32 TryAddItem(
        UItemDefinition* ItemDefinition,
        int32 Quantity
    );

    /**
     * Remove exactly Quantity items.
     *
     * SERVER ONLY.
     *
     * Returns false if there are not enough items.
     */
    bool RemoveItem(
        UItemDefinition* ItemDefinition,
        int32 Quantity
    );

    /**
     * Called by the owning local player/UI.
     *
     * Sends a server request when called from a client.
     */
    UFUNCTION(
        BlueprintCallable,
        Category = "Inventory"
    )
    void RequestDropItem(
        UItemDefinition* ItemDefinition,
        int32 Quantity
    );

    /** Total quantity across every stack of this item. */
    UFUNCTION(
        BlueprintPure,
        Category = "Inventory"
    )
    int32 GetTotalQuantity(
        UItemDefinition* ItemDefinition
    ) const;

    /** Current number of occupied stacks/slots. */
    UFUNCTION(
        BlueprintPure,
        Category = "Inventory"
    )
    int32 GetUsedSlots() const
    {
        return InventoryList.Entries.Num();
    }

    UFUNCTION(
        BlueprintPure,
        Category = "Inventory"
    )
    int32 GetMaxSlots() const
    {
        return MaxSlots;
    }

    /**
     * Copy of entries for UMG/debugging.
     *
     * Don't retain array indices as persistent item identifiers.
     */
    UFUNCTION(
        BlueprintPure,
        Category = "Inventory"
    )
    TArray<FInventoryEntry> GetEntries() const
    {
        return InventoryList.Entries;
    }

    UPROPERTY(
        BlueprintAssignable,
        Category = "Inventory"
    )
    FOnInventoryChanged OnInventoryChanged;

protected:

    virtual void BeginPlay() override;

    /**
     * Authoritative drop implementation.
     */
    UFUNCTION(
        Server,
        Reliable
    )
    void ServerDropItem(
        UItemDefinition* ItemDefinition,
        int32 Quantity
    );

    /**
     * Generic world-pickup Actor used when dropping items.
     */
    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Inventory|Drop"
    )
    TSubclassOf<AWorldItemActor>
        WorldItemActorClass;

    /**
     * Horizontal distance in front of the player.
     */
    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Inventory|Drop",
        meta = (ClampMin = "0.0")
    )
    float DropDistance = 120.0f;

    /**
     * Vertical offset from the player's origin.
     */
    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Inventory|Drop"
    )
    float DropHeightOffset = 30.0f;

private:

    /**
     * Replicated Fast Array itself.
     *
     * Registration in GetLifetimeReplicatedProps decides that player
     * inventories are OwnerOnly.
     */
    UPROPERTY(
        Replicated,
        VisibleInstanceOnly,
        BlueprintReadOnly,
        Category = "Inventory",
        meta = (AllowPrivateAccess = "true")
    )
    FInventoryList InventoryList;

    /**
     * Each stack consumes one slot.
     */
    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Inventory",
        meta = (
            AllowPrivateAccess = "true",
            ClampMin = "1"
            )
    )
    int32 MaxSlots = 20;

    /**
     * Called locally after authoritative changes and on clients
     * after Fast Array replication.
     */
    void NotifyInventoryChanged();

    /**
     * Called by FInventoryList::PostReplicatedReceive().
     */
    void HandleReplicatedInventoryChanged();

    friend struct FInventoryList;
};