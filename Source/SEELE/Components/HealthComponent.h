// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SEELE_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()


	

public:
    // Sets default values for this component's properties
    UHealthComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetCurrentHealth() const
    {
        return CurrentHealth;
    }

    UFUNCTION(BlueprintPure, Category = "Health")
    float GetMaxHealth() const
    {
        return MaxHealth;
    }

    UFUNCTION(BlueprintPure, Category = "Health")
    bool IsDead() const
    {
        return CurrentHealth <= 0.0f;
    }

protected:
    // Called when the game starts
    virtual void BeginPlay() override;

    UPROPERTY(
        EditDefaultsOnly,
        Replicated,
        BlueprintReadOnly,
        Category = "Health",
        meta = (ClampMin = "1.0")
    )
    float MaxHealth = 100.0f;

    UPROPERTY(
        VisibleInstanceOnly,
        ReplicatedUsing = OnRep_CurrentHealth,
        BlueprintReadOnly,
        Category = "Health"
    )
    float CurrentHealth = 100.0f;

    UFUNCTION()
    void OnRep_CurrentHealth();
};
