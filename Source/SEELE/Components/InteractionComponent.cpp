// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractionComponent.h"

// Sets default values for this component's properties
UInteractionComponent::UInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    /*
     * The focused object will be calculated locally from the owning
     * player's camera. It should not be replicated.
     *
     * Actual interaction requests will later be sent to the server.
     */
    SetIsReplicatedByDefault(false);
}
