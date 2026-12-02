#pragma once

#include "Components/ActorComponent.h"
#include "TorchComponent.generated.h"

class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UGameViewportClient;
class ULocalPlayer;
class SWidget;

enum class EGhostLightFeedback : uint8
{
    None,
    Retreating,
    Burning,
    Dissolving,
    Banished
};

UCLASS(ClassGroup = (Gameplay))
class MECHANICSHW1_API UTorchComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UTorchComponent();

    void SetupInput(UEnhancedInputComponent& InputComponent);
    bool IsTorchLit() const { return bTorchLit; }
    FVector GetLightLocation() const;
    float GetLightRadius() const;
    float GetFuelFraction() const;
    bool IsAtSafeFire() const { return bAtSafeFire; }
    bool HasStatusDisplay() const { return StatusDisplay.IsValid(); }
    float GetGhostHealthFraction() const { return GhostHealthFraction; }
    EGhostLightFeedback GetGhostFeedback() const;
    void ShowGhostFeedback(EGhostLightFeedback Feedback, float HealthFraction);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

private:
    void SetupVisuals();
    void SetupStatusDisplay();
    void ToggleTorch();
    void UpdateLight();
    bool IsNightLevel() const;

    UFUNCTION()
    void RefillAtFire();

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Fuel", meta = (ClampMin = "1.0"))
    float MaxFuel = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Fuel", meta = (ClampMin = "0.1"))
    float FuelBurnRate = 3.2f;

    UPROPERTY(VisibleInstanceOnly, Category = "Torch|Fuel")
    float CurrentFuel = 0.0f;

    UPROPERTY(VisibleInstanceOnly, Category = "Torch|Fuel")
    bool bTorchLit = false;

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Light", meta = (ClampMin = "0.0"))
    float MaxIntensity = 1100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Light", meta = (ClampMin = "100.0"))
    float MaxLightRadius = 780.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Light")
    TSoftObjectPtr<UMaterialInterface> FlameMaterial;

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Input")
    TSoftObjectPtr<UInputAction> ToggleAction;

    UPROPERTY(EditDefaultsOnly, Category = "Torch|Input")
    TSoftObjectPtr<UInputMappingContext> TorchMapping;

    UPROPERTY()
    TObjectPtr<UStaticMesh> HandleMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> FlameMesh;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> Light;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Flame;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> FlameInstance;

    UPROPERTY()
    TObjectPtr<UInputMappingContext> ActiveMapping;

    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputSubsystem;
    TWeakObjectPtr<UGameViewportClient> StatusViewport;
    TWeakObjectPtr<ULocalPlayer> StatusPlayer;
    TSharedPtr<SWidget> StatusDisplay;
    EGhostLightFeedback GhostFeedback = EGhostLightFeedback::None;
    double GhostFeedbackUntil = 0.0;
    float GhostHealthFraction = 1.0f;
    bool bAtSafeFire = false;
};
