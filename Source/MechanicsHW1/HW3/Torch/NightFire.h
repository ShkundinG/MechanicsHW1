#pragma once

#include "GameFramework/Actor.h"
#include "NightFire.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class MECHANICSHW1_API ANightFire : public AActor
{
    GENERATED_BODY()

public:
    ANightFire();

    UFUNCTION(BlueprintPure, Category = "Safe Fire")
    bool ContainsLocation(const FVector& Location) const;

    UFUNCTION(BlueprintPure, Category = "Safe Fire")
    float GetSafeRadius() const { return SafeRadius; }

    static bool IsLocationSafe(const UWorld* World, const FVector& Location);


protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(EditAnywhere, Category = "Safe Fire", meta = (ClampMin = "100.0"))
    float SafeRadius = 275.0f;

    UPROPERTY(EditAnywhere, Category = "Safe Fire", meta = (ClampMin = "100.0"))
    float SafeHeight = 230.0f;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UStaticMeshComponent> Brazier;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UStaticMeshComponent> Coals;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UStaticMeshComponent> Flame;

    UPROPERTY(VisibleAnywhere, Category = "Components")
    TObjectPtr<UPointLightComponent> FireLight;

    UPROPERTY(EditDefaultsOnly, Category = "Safe Fire")
    TSoftObjectPtr<UMaterialInterface> FlameMaterial;
};
