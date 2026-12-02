#include "TorchComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MechanicsHW1.h"
#include "MechanicsHW1Character.h"
#include "NightFire.h"
#include "NightStatusDisplay.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const FName HandBone(TEXT("hand_r"));
    const FName GlowParameter(TEXT("Glow"));
}

UTorchComponent::UTorchComponent()
    : FlameMaterial(FSoftObjectPath(TEXT("/Game/HW3/Materials/M_TorchFlame.M_TorchFlame")))
    , ToggleAction(FSoftObjectPath(TEXT("/Game/HW3/Input/IA_ToggleTorch.IA_ToggleTorch")))
    , TorchMapping(FSoftObjectPath(TEXT("/Game/HW3/Input/IMC_HW3.IMC_HW3")))
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickInterval = 0.1f;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(
        TEXT("/Engine/BasicShapes/Cone.Cone"));
    HandleMesh = Cylinder.Object;
    FlameMesh = Cone.Object;
}

bool UTorchComponent::IsNightLevel() const
{
    return GetWorld() && UGameplayStatics::GetCurrentLevelName(this, true) == TEXT("Lvl_HW3_Night");
}

void UTorchComponent::SetupInput(UEnhancedInputComponent& InputComponent)
{
    if (!IsNightLevel())
    {
        return;
    }

    SetupStatusDisplay();

    const AMechanicsHW1Character* Character = CastChecked<AMechanicsHW1Character>(GetOwner());
    const APlayerController* Controller = Character->GetController<APlayerController>();
    UEnhancedInputLocalPlayerSubsystem* Subsystem = Controller
        ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer())
        : nullptr;
    if (!Subsystem)
    {
        return;
    }

    UInputAction* Action = ToggleAction.LoadSynchronous();
    UInputMappingContext* Mapping = TorchMapping.LoadSynchronous();
    if (!Action || !Mapping)
    {
        UE_LOG(LogMechanicsHW1, Warning, TEXT("HW3 torch input assets could not be loaded."));
        return;
    }

    InputComponent.BindAction(Action, ETriggerEvent::Started, this, &UTorchComponent::ToggleTorch);
    if (InputSubsystem.Get() != Subsystem)
    {
        if (UEnhancedInputLocalPlayerSubsystem* Previous = InputSubsystem.Get())
        {
            Previous->RemoveMappingContext(ActiveMapping);
        }
        InputSubsystem = Subsystem;
        ActiveMapping = Mapping;
        Subsystem->AddMappingContext(Mapping, 1);
    }
}

void UTorchComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!IsNightLevel())
    {
        return;
    }

    AMechanicsHW1Character* Character = CastChecked<AMechanicsHW1Character>(GetOwner());
    Character->OnInteraction.AddDynamic(this, &UTorchComponent::RefillAtFire);
    CurrentFuel = FMath::Max(1.0f, MaxFuel);
    SetupVisuals();
    SetupStatusDisplay();
    UpdateLight();
    SetComponentTickEnabled(true);
}

void UTorchComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (StatusDisplay.IsValid() && StatusViewport.IsValid() && StatusPlayer.IsValid())
    {
        StatusViewport->RemoveViewportWidgetForPlayer(StatusPlayer.Get(), StatusDisplay.ToSharedRef());
    }
    StatusDisplay.Reset();

    if (AMechanicsHW1Character* Character = Cast<AMechanicsHW1Character>(GetOwner()))
    {
        Character->OnInteraction.RemoveDynamic(this, &UTorchComponent::RefillAtFire);
    }
    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = InputSubsystem.Get())
    {
        Subsystem->RemoveMappingContext(ActiveMapping);
    }

    Super::EndPlay(EndPlayReason);
}

void UTorchComponent::SetupStatusDisplay()
{
    if (StatusDisplay.IsValid())
    {
        return;
    }

    AMechanicsHW1Character* Character = CastChecked<AMechanicsHW1Character>(GetOwner());
    APlayerController* Controller = Character->GetController<APlayerController>();
    ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (LocalPlayer && Viewport)
    {
        StatusViewport = Viewport;
        StatusPlayer = LocalPlayer;
        StatusDisplay = MakeNightStatusDisplay(*Character, *this);
        Viewport->AddViewportWidgetForPlayer(LocalPlayer, StatusDisplay.ToSharedRef(), 1);
    }
}

void UTorchComponent::SetupVisuals()
{
    AMechanicsHW1Character* Character = CastChecked<AMechanicsHW1Character>(GetOwner());
    USkeletalMeshComponent* CharacterMesh = Character->GetMesh();
    const bool bHasHandBone = CharacterMesh && CharacterMesh->DoesSocketExist(HandBone);
    USceneComponent* Grip = NewObject<USceneComponent>(Character, TEXT("TorchGrip"));
    Grip->SetupAttachment(bHasHandBone ? CharacterMesh : Character->GetRootComponent(),
        bHasHandBone ? HandBone : NAME_None);
    Grip->SetRelativeTransform(bHasHandBone
        ? FTransform(FRotator(0.0, 0.0, 90.0), FVector(3.0, 0.0, 0.0))
        : FTransform(FRotator::ZeroRotator, FVector(25.0, 41.0, 6.0)));
    Character->AddInstanceComponent(Grip);
    Grip->RegisterComponent();

    const auto AttachMesh = [Character, Grip](FName Name, UStaticMesh* Mesh, const FVector& Location,
        const FVector& Scale)
    {
        UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Character, Name);
        Part->SetupAttachment(Grip);
        Part->SetStaticMesh(Mesh);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetRelativeLocation(Location);
        Part->SetRelativeScale3D(Scale);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Character->AddInstanceComponent(Part);
        Part->RegisterComponent();
        return Part;
    };

    UStaticMeshComponent* Handle = AttachMesh(TEXT("TorchHandle"), HandleMesh,
        FVector(0.0, 0.0, 7.0), FVector(0.052, 0.052, 0.38));
    if (UMaterialInstanceDynamic* HandleMaterial = Handle->CreateDynamicMaterialInstance(0))
    {
        HandleMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.055f, 0.026f));
    }

    Flame = AttachMesh(TEXT("TorchFlame"), FlameMesh,
        FVector(0.0, 0.0, 32.0), FVector(0.12, 0.12, 0.20));
    if (UMaterialInterface* Material = FlameMaterial.LoadSynchronous())
    {
        FlameInstance = Flame->CreateDynamicMaterialInstance(0, Material);
    }
    else
    {
        UE_LOG(LogMechanicsHW1, Warning, TEXT("HW3 torch flame material could not be loaded."));
    }

    Light = NewObject<UPointLightComponent>(Character, TEXT("TorchLight"));
    Light->SetupAttachment(Grip);
    Light->SetRelativeLocation(FVector(0.0, 0.0, 36.0));
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetLightColor(FLinearColor(1.0f, 0.46f, 0.18f));
    Light->SetIntensityUnits(ELightUnits::Lumens);
    Light->SetVisibility(false);
    Character->AddInstanceComponent(Light);
    Light->RegisterComponent();
}

void UTorchComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bTorchLit)
    {
        CurrentFuel = FMath::Max(0.0f, CurrentFuel - FuelBurnRate * DeltaTime);
        bTorchLit = CurrentFuel > 0.0f;
        UpdateLight();
    }

    bAtSafeFire = ANightFire::IsLocationSafe(GetWorld(), GetOwner()->GetActorLocation());
}

void UTorchComponent::ToggleTorch()
{
    if (!Light || (!bTorchLit && CurrentFuel <= 0.0f))
    {
        return;
    }

    bTorchLit = !bTorchLit;
    UpdateLight();
}

void UTorchComponent::RefillAtFire()
{
    if (ANightFire::IsLocationSafe(GetWorld(), GetOwner()->GetActorLocation()))
    {
        CurrentFuel = FMath::Max(1.0f, MaxFuel);
        UpdateLight();
    }
}

void UTorchComponent::UpdateLight()
{
    const float FuelFraction = bTorchLit ? CurrentFuel / FMath::Max(1.0f, MaxFuel) : 0.0f;
    Light->SetIntensity(MaxIntensity * FuelFraction);
    Light->SetAttenuationRadius(MaxLightRadius * FMath::Lerp(0.28f, 1.0f, FuelFraction));
    Light->SetVisibility(bTorchLit);
    Flame->SetVisibility(bTorchLit);
    if (FlameInstance)
    {
        FlameInstance->SetScalarParameterValue(GlowParameter, 13.0f * FuelFraction);
    }
}

FVector UTorchComponent::GetLightLocation() const
{
    return Light ? Light->GetComponentLocation() : GetOwner()->GetActorLocation();
}

float UTorchComponent::GetLightRadius() const
{
    return bTorchLit && Light ? Light->AttenuationRadius : 0.0f;
}

float UTorchComponent::GetFuelFraction() const
{
    return FMath::Clamp(CurrentFuel / FMath::Max(1.0f, MaxFuel), 0.0f, 1.0f);
}

EGhostLightFeedback UTorchComponent::GetGhostFeedback() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() <= GhostFeedbackUntil
        ? GhostFeedback : EGhostLightFeedback::None;
}

void UTorchComponent::ShowGhostFeedback(EGhostLightFeedback Feedback, float HealthFraction)
{
    GhostFeedback = Feedback;
    GhostHealthFraction = FMath::Clamp(HealthFraction, 0.0f, 1.0f);
    GhostFeedbackUntil = GetWorld()->GetTimeSeconds() + (Feedback == EGhostLightFeedback::Banished ? 3.0 : 0.52);
}
