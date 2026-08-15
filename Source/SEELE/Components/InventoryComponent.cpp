// Fill out your copyright notice in the Description page of Project Settings.


#include "./Components/InventoryComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// Inventory contents will be authoritative and replicated.
	SetIsReplicatedByDefault(true);
}

bool UInventoryComponent::TryAddPrototypeItem(
    FName ItemId,
    int32 Quantity
)
{
    AActor* OwnerActor = GetOwner();

    if (
        !IsValid(OwnerActor) ||
        !OwnerActor->HasAuthority() ||
        ItemId.IsNone() ||
        Quantity <= 0
        )
    {
        return false;
    }

    for (FPrototypeInventoryEntry& Entry : Entries)
    {
        if (Entry.ItemId == ItemId)
        {
            Entry.Quantity += Quantity;

            OnInventoryChanged.Broadcast();

            UE_LOG(
                LogTemp,
                Log,
                TEXT(
                    "%s now has %d x %s."
                ),
                *GetNameSafe(OwnerActor),
                Entry.Quantity,
                *ItemId.ToString()
            );

            return true;
        }
    }

    FPrototypeInventoryEntry NewEntry;
    NewEntry.ItemId = ItemId;
    NewEntry.Quantity = Quantity;

    Entries.Add(NewEntry);

    OnInventoryChanged.Broadcast();

    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "%s received %d x %s."
        ),
        *GetNameSafe(OwnerActor),
        Quantity,
        *ItemId.ToString()
    );

    return true;
}

int32 UInventoryComponent::GetQuantity(
    FName ItemId
) const
{
    for (const FPrototypeInventoryEntry& Entry : Entries)
    {
        if (Entry.ItemId == ItemId)
        {
            return Entry.Quantity;
        }
    }

    return 0;
}

void UInventoryComponent::OnRep_Entries()
{
    OnInventoryChanged.Broadcast();

    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "Inventory replicated to %s. Entry count: %d"
        ),
        *GetNameSafe(GetOwner()),
        Entries.Num()
    );
}

void UInventoryComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    /*
     * Inventory contents are private to the owning player.
     */
    DOREPLIFETIME_CONDITION(
        UInventoryComponent,
        Entries,
        COND_OwnerOnly
    );
}


