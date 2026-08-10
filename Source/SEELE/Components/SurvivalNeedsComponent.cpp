// Fill out your copyright notice in the Description page of Project Settings.


#include "SurvivalNeedsComponent.h"

#include "Net/UnrealNetwork.h"

USurvivalNeedsComponent::USurvivalNeedsComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void USurvivalNeedsComponent::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps
) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(USurvivalNeedsComponent, Hunger);
    DOREPLIFETIME(USurvivalNeedsComponent, Thirst);
    DOREPLIFETIME(USurvivalNeedsComponent, Stamina);
}
