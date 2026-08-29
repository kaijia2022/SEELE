// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "SEELECharacter.generated.h"

class UCameraComponent;
class UHealthComponent;
class USurvivalNeedsComponent;
class UInventoryComponent;
class UInteractionComponent;
class UInputAction;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class SEELE_API ASEELECharacter : public ACharacter
{
	GENERATED_BODY()

public:
    ASEELECharacter();

    virtual void SetupPlayerInputComponent(
        UInputComponent* PlayerInputComponent
    ) override;

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

    UFUNCTION(BlueprintPure, Category = "Components")
    UHealthComponent* GetHealthComponent() const
    {
        return HealthComponent;
    }

    UFUNCTION(BlueprintPure, Category = "Components")
    USurvivalNeedsComponent* GetNeedsComponent() const
    {
        return NeedsComponent;
    }

    UFUNCTION(BlueprintPure, Category = "Components")
    UInventoryComponent* GetInventoryComponent() const
    {
        return InventoryComponent;
    }

    UFUNCTION(BlueprintPure, Category = "Components")
    UInteractionComponent* GetInteractionComponent() const
    {
        return InteractionComponent;
    }

    UFUNCTION(BlueprintPure, Category = "Camera")
    UCameraComponent* GetFirstPersonCameraComponent() const
    {
        return FirstPersonCamera;
    }

protected:
    virtual void BeginPlay() override;

    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);

    void StartSprinting(const FInputActionValue& Value);
    void StopSprinting(const FInputActionValue& Value);

    void StartJumping(const FInputActionValue& Value);
    void StopJumpingInput(const FInputActionValue& Value);

    void StartCrouching(const FInputActionValue& Value);
    void StopCrouching(const FInputActionValue& Value);

    void SetSprintingLocally(bool bNewSprinting);
    void ApplyMovementSpeed();

    void Interact(const FInputActionValue& Value);

    UFUNCTION(Server, Reliable)
    void ServerSetSprinting(bool bNewSprinting);

    UFUNCTION()
    void OnRep_IsSprinting();

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Camera",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Components",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UHealthComponent> HealthComponent;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Components",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<USurvivalNeedsComponent> NeedsComponent;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Components",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInventoryComponent> InventoryComponent;

    UPROPERTY(
        VisibleAnywhere,
        BlueprintReadOnly,
        Category = "Components",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInteractionComponent> InteractionComponent;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> InteractAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> CrouchAction;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Movement",
        meta = (AllowPrivateAccess = "true", ClampMin = "0.0")
    )
    float WalkSpeed = 350.0f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Movement",
        meta = (AllowPrivateAccess = "true", ClampMin = "0.0")
    )
    float SprintSpeed = 600.0f;

    /* Debug Drop Begin */
    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Input",
        meta = (AllowPrivateAccess = "true")
    )
    TObjectPtr<UInputAction> DropTestAction;

    void DropFirstItemForTesting(
        const FInputActionValue& Value
    );
    /* Debug Drop End */


    UPROPERTY(
        ReplicatedUsing = OnRep_IsSprinting
    )
    bool bIsSprinting = false;

};
