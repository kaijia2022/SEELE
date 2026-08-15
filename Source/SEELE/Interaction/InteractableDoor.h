// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "Interactable.h"
#include "InteractableDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class SEELE_API AInteractableDoor 
    : public AActor,
      public IInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AInteractableDoor();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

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
    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Door"
    )
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Door"
    )
    TObjectPtr<UStaticMeshComponent> FrameMesh;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Door"
    )
    TObjectPtr<USceneComponent> DoorPivot;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Door"
    )
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Door"
    )
    float OpenYaw = 90.0f;

    UPROPERTY(
        ReplicatedUsing = OnRep_IsOpen,
        VisibleInstanceOnly,
        BlueprintReadOnly,
        Category = "Door"
    )
    bool bIsOpen = false;

    UFUNCTION()
    void OnRep_IsOpen();


private:
    void ApplyDoorState();

};
