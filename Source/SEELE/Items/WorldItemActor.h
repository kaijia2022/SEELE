#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "./Interaction/Interactable.h"
#include "WorldItemActor.generated.h"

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

    virtual bool CanInteract_Implementation(
        APawn* InteractingPawn
    ) const override;

    virtual FText GetInteractionText_Implementation(
        APawn* InteractingPawn
    ) const override;

    virtual void Interact_Implementation(
        APawn* InteractingPawn
    ) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> ItemMesh;

    /**
     * Temporary ID.
     *
     * Day 3 will replace this with a reference to UItemDefinition.
     */
    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Item"
    )
    FName ItemId = TEXT("PrototypeItem");

    UPROPERTY(
        EditAnywhere,
        BlueprintReadOnly,
        Category = "Item",
        meta = (ClampMin = "1")
    )
    int32 Quantity = 1;
};