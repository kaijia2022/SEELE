// Copyright Epic Games, Inc. All Rights Reserved.

#include "SEELECharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"

#include "../Components/HealthComponent.h"
#include "../Components/InteractionComponent.h"
#include "../Components/InventoryComponent.h"
#include "../Components/SurvivalNeedsComponent.h"

#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "Net/UnrealNetwork.h"


ASEELECharacter::ASEELECharacter()
{
    PrimaryActorTick.bCanEverTick = false;

    bReplicates = true;
    SetReplicateMovement(true);

    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

    /*
     * In a first-person game, controller yaw should rotate the character.
     * Pitch is applied to the camera rather than tilting the capsule.
     */
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    Movement->bOrientRotationToMovement = false;
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->JumpZVelocity = 500.0f;
    Movement->AirControl = 0.25f;

    FirstPersonCamera =
        CreateDefaultSubobject<UCameraComponent>(
            TEXT("FirstPersonCamera")
        );

    FirstPersonCamera->SetupAttachment(
        GetCapsuleComponent()
    );

    FirstPersonCamera->SetRelativeLocation(
        FVector(-10.0f, 0.0f, 64.0f)
    );

    FirstPersonCamera->bUsePawnControlRotation = true;

    HealthComponent =
        CreateDefaultSubobject<UHealthComponent>(
            TEXT("HealthComponent")
        );

    NeedsComponent =
        CreateDefaultSubobject<USurvivalNeedsComponent>(
            TEXT("NeedsComponent")
        );

    InventoryComponent =
        CreateDefaultSubobject<UInventoryComponent>(
            TEXT("InventoryComponent")
        );

    InteractionComponent =
        CreateDefaultSubobject<UInteractionComponent>(
            TEXT("InteractionComponent")
        );

    /*
     * A full-body mesh assigned in the Blueprint will remain visible to
     * other players while being hidden from its owning first-person camera.
     */
    GetMesh()->SetOwnerNoSee(true);
}

void ASEELECharacter::BeginPlay()
{
    Super::BeginPlay();

    ApplyMovementSpeed();

    UE_LOG(
        LogTemp,
        Log,
        TEXT(
            "Character %s: Authority=%s, LocallyControlled=%s"
        ),
        *GetName(),
        HasAuthority() ? TEXT("true") : TEXT("false"),
        IsLocallyControlled() ? TEXT("true") : TEXT("false")
    );
}

void ASEELECharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent
)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (!IsValid(EnhancedInputComponent))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "%s did not receive a UEnhancedInputComponent."
            ),
            *GetName()
        );
        return;
    }

    if (MoveAction)
    {
        EnhancedInputComponent->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &ASEELECharacter::Move
        );
    }

    if (LookAction)
    {
        EnhancedInputComponent->BindAction(
            LookAction,
            ETriggerEvent::Triggered,
            this,
            &ASEELECharacter::Look
        );
    }

    if (JumpAction)
    {
        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Started,
            this,
            &ACharacter::Jump
        );

        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Completed,
            this,
            &ACharacter::StopJumping
        );
    }

    if (SprintAction)
    {
        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Started,
            this,
            &ASEELECharacter::StartSprinting
        );

        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Completed,
            this,
            &ASEELECharacter::StopSprinting
        );

        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Canceled,
            this,
            &ASEELECharacter::StopSprinting
        );
    }

    if (InteractAction)
    {
        EnhancedInputComponent->BindAction(
            InteractAction,
            ETriggerEvent::Started,
            this,
            &ASEELECharacter::Interact
        );
    }
    else
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "InteractAction is not assigned on %s."
            ),
            *GetName()
        );
    }
}

void ASEELECharacter::Move(
    const FInputActionValue& Value
)
{
    const FVector2D MovementInput =
        Value.Get<FVector2D>();

    if (!Controller)
    {
        return;
    }

    AddMovementInput(
        GetActorForwardVector(),
        MovementInput.Y
    );

    AddMovementInput(
        GetActorRightVector(),
        MovementInput.X
    );
}

void ASEELECharacter::Look(
    const FInputActionValue& Value
)
{
    const FVector2D LookInput =
        Value.Get<FVector2D>();

    AddControllerYawInput(LookInput.X);
    AddControllerPitchInput(LookInput.Y);
}

void ASEELECharacter::StartSprinting(
    const FInputActionValue& Value
)
{
    SetSprintingLocally(true);

    if (!HasAuthority())
    {
        ServerSetSprinting(true);
    }
}

void ASEELECharacter::StopSprinting(
    const FInputActionValue& Value
)
{
    SetSprintingLocally(false);

    if (!HasAuthority())
    {
        ServerSetSprinting(false);
    }
}

void ASEELECharacter::ServerSetSprinting_Implementation(
    bool bNewSprinting
)
{
    /*
     * Later this function should validate:
     * - Is the player alive?
     * - Does the player have enough stamina?
     * - Is the player carrying too much?
     * - Is sprinting blocked by an injury?
     */
    SetSprintingLocally(bNewSprinting);
}

void ASEELECharacter::SetSprintingLocally(
    bool bNewSprinting
)
{
    bIsSprinting = bNewSprinting;
    ApplyMovementSpeed();
}

void ASEELECharacter::ApplyMovementSpeed()
{
    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    if (!IsValid(Movement))
    {
        return;
    }

    Movement->MaxWalkSpeed =
        bIsSprinting ? SprintSpeed : WalkSpeed;
}

void ASEELECharacter::OnRep_IsSprinting()
{
    ApplyMovementSpeed();
}

void ASEELECharacter::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(
        ASEELECharacter,
        bIsSprinting
    );
}

void ASEELECharacter::Interact(
    const FInputActionValue& Value
)
{
    if (IsValid(InteractionComponent))
    {
        InteractionComponent->TryInteract();
    }
}