// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FPrototypeInventoryEntry
{
    GENERATED_BODY()

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Inventory"
    )
    FName ItemId = NAME_None;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Inventory"
    )
    int32 Quantity = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FOnPrototypeInventoryChanged
);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SEELE_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()


public:	
	// Sets default values for this component's properties
	UInventoryComponent();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

    /**
     * Server-only mutation used by world items.
     */
    bool TryAddPrototypeItem(
        FName ItemId,
        int32 Quantity
    );

    UFUNCTION(BlueprintPure, Category = "Inventory")
    int32 GetQuantity(FName ItemId) const;

    UFUNCTION(BlueprintPure, Category = "Inventory")
    const TArray<FPrototypeInventoryEntry>&
        GetEntries() const
    {
        return Entries;
    }

    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnPrototypeInventoryChanged OnInventoryChanged;

protected:
    UPROPERTY(
        ReplicatedUsing = OnRep_Entries,
        VisibleInstanceOnly,
        BlueprintReadOnly,
        Category = "Inventory"
    )
    TArray<FPrototypeInventoryEntry> Entries;

    UFUNCTION()
    void OnRep_Entries();
};
