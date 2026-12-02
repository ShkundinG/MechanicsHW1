#include "HW3GhostComponent.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HW2/HW2GuardCharacter.h"
#include "HW3/Torch/NightFire.h"
#include "HW3/Torch/TorchComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MechanicsHW1.h"
#include "MechanicsHW1Character.h"

UHW3GhostComponent::UHW3GhostComponent()
    : GhostMaterial(FSoftObjectPath(TEXT("/Game/HW3/Materials/M_Ghost.M_Ghost")))
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHW3GhostComponent::BeginPlay()
{
    Super::BeginPlay();

    AHW2GuardCharacter* Ghost = Cast<AHW2GuardCharacter>(GetOwner());
    if (!Ghost || !Ghost->UsesNightMechanics())
    {
        return;
    }

    CurrentHealth = MaxHealth;
    if (UMaterialInterface* Material = GhostMaterial.LoadSynchronous())
    {
        DynamicMaterial = UMaterialInstanceDynamic::Create(Material, this);
        DynamicMaterial->SetVectorParameterValue(TEXT("SpectralTint"), FLinearColor(0.055f, 0.72f, 1.45f));
        DynamicMaterial->SetVectorParameterValue(TEXT("ScorchTint"), FLinearColor(2.2f, 0.43f, 0.12f));
        DynamicMaterial->SetVectorParameterValue(TEXT("ExposedTint"), FLinearColor(0.94f, 0.51f, 0.20f));
        USkeletalMeshComponent* Mesh = Ghost->GetMesh();
        for (int32 SlotIndex = 0; SlotIndex < Mesh->GetNumMaterials(); ++SlotIndex)
        {
            Mesh->SetMaterial(SlotIndex, DynamicMaterial);
        }
        UpdateMaterial();
    }
    else
    {
        UE_LOG(LogMechanicsHW1, Warning, TEXT("Cannot load ghost material for %s."), *GetNameSafe(Ghost));
    }
    SetComponentTickEnabled(true);
}

float UHW3GhostComponent::SampleTorchExposure(const AHW2GuardCharacter& Ghost)
{
    const AMechanicsHW1Character* Player = Cast<AMechanicsHW1Character>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Player || !Player->IsTorchLit())
    {
        return 0.0f;
    }

    const FVector Source = Player->GetTorchLightLocation();
    const float Radius = Player->GetTorchLightRadius();
    const FVector Center = Ghost.GetActorLocation() + FVector(0.0, 0.0, 35.0);
    const double DistanceSquared = FVector::DistSquared(Source, Center);
    if (Radius <= 0.0f || DistanceSquared >= FMath::Square(Radius))
    {
        return 0.0f;
    }

    FCollisionQueryParams Query(SCENE_QUERY_STAT(GhostTorch), false, Player);
    Query.AddIgnoredActor(&Ghost);
    if (GetWorld()->LineTraceTestByChannel(Source, Center, ECC_Visibility, Query))
    {
        return 0.0f;
    }

    TorchThreat.Location = Source;
    TorchThreat.Radius = Radius;
    ExposingTorch = Player->GetTorchComponent();
    const float DistanceScale = static_cast<float>(FMath::Sqrt(DistanceSquared) / Radius);
    return FMath::Lerp(1.0f, 0.35f, DistanceScale);
}

bool UHW3GhostComponent::FindLightThreat(FHW3LightThreat& OutThreat) const
{
    const AHW2GuardCharacter* Ghost = Cast<AHW2GuardCharacter>(GetOwner());
    if (!Ghost || !Ghost->UsesNightMechanics() || bDissolving)
    {
        return false;
    }

    const FVector GhostFeet = Ghost->GetNavAgentLocation();
    for (TActorIterator<ANightFire> Fire(GetWorld()); Fire; ++Fire)
    {
        if (Fire->ContainsLocation(GhostFeet))
        {
            OutThreat.Location = Fire->GetActorLocation();
            OutThreat.Radius = Fire->GetSafeRadius();
            return true;
        }
    }

    if (RetreatGraceSeconds > 0.0f)
    {
        OutThreat = TorchThreat;
        return true;
    }
    return false;
}

void UHW3GhostComponent::StartDissolve(AHW2GuardCharacter& Ghost)
{
    bDissolving = true;
    bRetreating = false;
    Ghost.SetGuardState(EHW2GuardState::Dissolving);
    if (AAIController* Controller = Cast<AAIController>(Ghost.GetController()))
    {
        if (UBrainComponent* Brain = Controller->GetBrainComponent())
        {
            Brain->StopLogic(TEXT("Banished by torch light"));
        }
        Controller->StopMovement();
    }
    Ghost.GetCharacterMovement()->DisableMovement();
    Ghost.SetActorEnableCollision(false);
}

void UHW3GhostComponent::UpdateMaterial()
{
    if (DynamicMaterial)
    {
        static const FName DamageParameter(TEXT("Damage"));
        static const FName DissolveParameter(TEXT("Dissolve"));
        static const FName LightParameter(TEXT("LightExposure"));
        DynamicMaterial->SetScalarParameterValue(DamageParameter, 1.0f - CurrentHealth / FMath::Max(1.0f, MaxHealth));
        DynamicMaterial->SetScalarParameterValue(DissolveParameter, FMath::SmoothStep(0.0f, 1.0f, DissolveProgress));
        DynamicMaterial->SetScalarParameterValue(LightParameter, VisualExposure);
    }
}

void UHW3GhostComponent::TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);

    AHW2GuardCharacter& Ghost = *CastChecked<AHW2GuardCharacter>(GetOwner());
    if (bDissolving)
    {
        DissolveProgress = FMath::Min(1.0f, DissolveProgress + DeltaSeconds / DissolveDuration);
        UpdateMaterial();
        if (UTorchComponent* Torch = ExposingTorch.Get())
        {
            Torch->ShowGhostFeedback(DissolveProgress >= 1.0f
                ? EGhostLightFeedback::Banished : EGhostLightFeedback::Dissolving, 0.0f);
        }
        if (DissolveProgress >= 1.0f)
        {
            Ghost.Destroy();
        }
        return;
    }

    const float Exposure = SampleTorchExposure(Ghost);
    // Preserve the translucent rim against the lit background as the tint warms.
    VisualExposure = FMath::FInterpTo(VisualExposure, Exposure * 0.36f, DeltaSeconds, 4.0f);
    if (Exposure > 0.0f)
    {
        // Brief occlusion can interrupt damage without cancelling the retreat.
        RetreatGraceSeconds = 0.45f;
        ExposureSeconds += DeltaSeconds;
        const float BurnSeconds = FMath::Clamp(ExposureSeconds - DamageWarmup, 0.0f, DeltaSeconds);
        CurrentHealth = FMath::Max(0.0f, CurrentHealth - Exposure * TorchDamagePerSecond * BurnSeconds);
        if (UTorchComponent* Torch = ExposingTorch.Get())
        {
            Torch->ShowGhostFeedback(BurnSeconds > 0.0f
                ? EGhostLightFeedback::Burning : EGhostLightFeedback::Retreating,
                CurrentHealth / FMath::Max(1.0f, MaxHealth));
        }
    }
    else
    {
        RetreatGraceSeconds = FMath::Max(0.0f, RetreatGraceSeconds - DeltaSeconds);
        if (RetreatGraceSeconds <= 0.20f)
        {
            ExposureSeconds = 0.0f;
        }
    }
    if (CurrentHealth <= 0.0f)
    {
        StartDissolve(Ghost);
    }
    UpdateMaterial();
}
