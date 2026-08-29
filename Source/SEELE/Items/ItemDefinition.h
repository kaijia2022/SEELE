#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ItemDefinition.generated.h"

class UStaticMesh;
class UTexture2D;

UCLASS(BlueprintType)
class SEELE_API UItemDefinition
    : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item"
    )
    FName ItemId = NAME_None;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item"
    )
    FText DisplayName;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item",
        meta = (MultiLine = "true")
    )
    FText Description;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item",
        meta = (ClampMin = "1")
    )
    int32 MaxStackSize = 1;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item",
        meta = (ClampMin = "0.0")
    )
    float Weight = 0.0f;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item|World"
    )
    TObjectPtr<UStaticMesh> WorldMesh;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item|World"
    )
    FVector WorldScale = FVector(1.0f);

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item|World"
    )
    FRotator WorldRotation = FRotator::ZeroRotator;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item|World"
    )
    FVector WorldOffset = FVector::ZeroVector;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item"
    )
    TObjectPtr<UTexture2D> Icon;

    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "Item"
    )
    FGameplayTagContainer ItemTags;
};