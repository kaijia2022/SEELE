#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "WorldItemActor.generated.h"

class UInventoryComponent;
class UItemDefinition;
class USceneComponent;
class UStaticMeshComponent;


UCLASS()
class SEELE_API AWorldItemActor
    : public AActor,
    public IInteractable
{
    GENERATED_BODY()

public:

    AWorldItemActor();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>&
        OutLifetimeProps
    ) const override;

    virtual void OnConstruction(
        const FTransform& Transform
    ) override;

    virtual bool CanInteract_Implementation(
        APawn* InteractingPawn
    ) const override;

    virtual FText
        GetInteractionText_Implementation(
            APawn* InteractingPawn
        ) const override;

    virtual void Interact_Implementation(
        APawn* InteractingPawn
    ) override;

    /**
     * Initializes a server-spawned world pickup.
     *
     * Used when an inventory drops an item.
     */
    void InitializeItem(
        UItemDefinition* InItemDefinition,
        int32 InQuantity
    );

protected:

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Item"
    )
    TObjectPtr<USceneComponent>
        SceneRoot;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Item"
    )
    TObjectPtr<UStaticMeshComponent>
        ItemMesh;

    /**
     * Static data describing what this item is.
     */
    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        ReplicatedUsing = OnRep_ItemState,
        Category = "Item"
    )
    TObjectPtr<UItemDefinition>
        ItemDefinition;

    /**
     * Number of items represented by this world pickup.
     */
    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        ReplicatedUsing = OnRep_ItemState,
        Category = "Item",
        meta = (ClampMin = "1")
    )
    int32 Quantity = 1;

    UFUNCTION()
    void OnRep_ItemState();

    virtual void BeginPlay() override;

private:

    void RefreshVisual();

};