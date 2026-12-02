#pragma once

#include "Components/ActorComponent.h"
#include "HW3GhostComponent.generated.h"

class AHW2GuardCharacter;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UTorchComponent;

struct FHW3LightThreat
{
    FVector Location = FVector::ZeroVector;
    float Radius = 0.0f;
};

UCLASS()
class MECHANICSHW1_API UHW3GhostComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHW3GhostComponent();

    bool IsDissolving() const { return bDissolving; }
    bool FindLightThreat(FHW3LightThreat& OutThreat) const;
    bool IsRetreating() const { return bRetreating; }
    void SetRetreating(bool bNewRetreating) { bRetreating = bNewRetreating; }

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    float SampleTorchExposure(const AHW2GuardCharacter& Ghost);
    void StartDissolve(AHW2GuardCharacter& Ghost);
    void UpdateMaterial();

    UPROPERTY(EditAnywhere, Category = "Ghost", meta = (ClampMin = "1.0"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditAnywhere, Category = "Ghost", meta = (ClampMin = "0.0"))
    float TorchDamagePerSecond = 25.0f;

    UPROPERTY(EditAnywhere, Category = "Ghost", meta = (ClampMin = "0.0", Units = "s"))
    float DamageWarmup = 0.75f;

    UPROPERTY(EditAnywhere, Category = "Ghost", meta = (ClampMin = "0.1", Units = "s"))
    float DissolveDuration = 2.6f;

    UPROPERTY(EditAnywhere, Category = "Ghost")
    TSoftObjectPtr<UMaterialInterface> GhostMaterial;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ghost",
        meta = (AllowPrivateAccess = "true"))
    float CurrentHealth = 0.0f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Ghost",
        meta = (AllowPrivateAccess = "true"))
    bool bDissolving = false;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;

    FHW3LightThreat TorchThreat;
    TWeakObjectPtr<UTorchComponent> ExposingTorch;
    float ExposureSeconds = 0.0f;
    float RetreatGraceSeconds = 0.0f;
    float VisualExposure = 0.0f;
    float DissolveProgress = 0.0f;
    bool bRetreating = false;
};
