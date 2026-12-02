#include "NightFire.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ANightFire::ANightFire()
    : FlameMaterial(FSoftObjectPath(TEXT("/Game/HW3/Materials/M_TorchFlame.M_TorchFlame")))
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("FireOrigin"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(
        TEXT("/Engine/BasicShapes/Cone.Cone"));

    const auto SetMesh = [this](UStaticMeshComponent* Component, UStaticMesh* Mesh,
        const FVector& Location, const FVector& Scale)
    {
        Component->SetupAttachment(RootComponent);
        Component->SetStaticMesh(Mesh);
        Component->SetRelativeLocation(Location);
        Component->SetRelativeScale3D(Scale);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
    };

    Brazier = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Brazier"));
    SetMesh(Brazier, Cylinder.Object, FVector(0.0, 0.0, 11.0), FVector(0.82, 0.82, 0.22));
    Coals = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Coals"));
    SetMesh(Coals, Sphere.Object, FVector(0.0, 0.0, 23.0), FVector(0.60, 0.60, 0.16));
    Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FireFlame"));
    SetMesh(Flame, Cone.Object, FVector(0.0, 0.0, 53.0), FVector(0.49, 0.49, 0.57));
    Coals->SetCastShadow(false);
    Flame->SetCastShadow(false);

    FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
    FireLight->SetupAttachment(RootComponent);
    FireLight->SetMobility(EComponentMobility::Movable);
    FireLight->SetRelativeLocation(FVector(0.0, 0.0, 83.0));
    FireLight->SetLightColor(FLinearColor(1.0f, 0.40f, 0.14f));
    FireLight->SetIntensityUnits(ELightUnits::Lumens);
    FireLight->SetIntensity(3200.0f);
    FireLight->SetAttenuationRadius(830.0f);
    FireLight->SetCastShadows(false);

}

void ANightFire::BeginPlay()
{
    Super::BeginPlay();

    if (UMaterialInstanceDynamic* Stone = Brazier->CreateDynamicMaterialInstance(0))
    {
        Stone->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.16f, 0.18f, 0.22f));
    }
    if (UMaterialInterface* Material = FlameMaterial.LoadSynchronous())
    {
        UMaterialInstanceDynamic* Ember = Coals->CreateDynamicMaterialInstance(0, Material);
        UMaterialInstanceDynamic* Core = Flame->CreateDynamicMaterialInstance(0, Material);
        if (Ember)
        {
            Ember->SetScalarParameterValue(TEXT("Glow"), 3.0f);
        }
        if (Core)
        {
            Core->SetScalarParameterValue(TEXT("Glow"), 10.0f);
        }
    }
}

bool ANightFire::ContainsLocation(const FVector& Location) const
{
    const FVector Offset = Location - GetActorLocation();
    return Offset.Z >= -20.0 && Offset.Z <= SafeHeight &&
        Offset.SizeSquared2D() <= FMath::Square(SafeRadius);
}

bool ANightFire::IsLocationSafe(const UWorld* World, const FVector& Location)
{
    if (!World)
    {
        return false;
    }

    for (TActorIterator<ANightFire> Fire(World); Fire; ++Fire)
    {
        if (Fire->ContainsLocation(Location))
        {
            return true;
        }
    }
    return false;
}
