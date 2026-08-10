// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalNeedsComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SEELE_API USurvivalNeedsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
    USurvivalNeedsComponent();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

    UFUNCTION(BlueprintPure, Category = "Needs")
    float GetHunger() const
    {
        return Hunger;
    }

    UFUNCTION(BlueprintPure, Category = "Needs")
    float GetThirst() const
    {
        return Thirst;
    }

    UFUNCTION(BlueprintPure, Category = "Needs")
    float GetStamina() const
    {
        return Stamina;
    }

protected:
    UPROPERTY(
        VisibleInstanceOnly,
        Replicated,
        BlueprintReadOnly,
        Category = "Needs"
    )
    float Hunger = 100.0f;

    UPROPERTY(
        VisibleInstanceOnly,
        Replicated,
        BlueprintReadOnly,
        Category = "Needs"
    )
    float Thirst = 100.0f;

    UPROPERTY(
        VisibleInstanceOnly,
        Replicated,
        BlueprintReadOnly,
        Category = "Needs"
    )
    float Stamina = 100.0f;
};
