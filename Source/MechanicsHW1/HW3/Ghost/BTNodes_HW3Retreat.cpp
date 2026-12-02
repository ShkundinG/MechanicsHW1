#include "BTNodes_HW3Retreat.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "HW2/HW2GuardCharacter.h"
#include "HW3/Torch/NightFire.h"
#include "HW3GhostComponent.h"
#include "NavigationSystem.h"

namespace
{
    const FName AvoidLightKey(TEXT("AvoidLight"));
    const FName FleeLocationKey(TEXT("FleeLocation"));
}

UBTService_HW3LightReaction::UBTService_HW3LightReaction()
{
    NodeName = TEXT("React to torch light and safe fires");
    Interval = 0.10f;
    RandomDeviation = 0.0f;
    INIT_SERVICE_NODE_NOTIFY_FLAGS();
}

void UBTService_HW3LightReaction::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    AAIController* Controller = OwnerComp.GetAIOwner();
    AHW2GuardCharacter* Guard = Controller ? Cast<AHW2GuardCharacter>(Controller->GetPawn()) : nullptr;
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Guard || !Blackboard)
    {
        return;
    }

    UHW3GhostComponent* Ghost = Guard->GetGhostComponent();
    FHW3LightThreat Threat;
    const bool bAvoidLight = Ghost->FindLightThreat(Threat);
    Ghost->SetRetreating(bAvoidLight);
    if (bAvoidLight)
    {
        Guard->SetGuardState(EHW2GuardState::FleeingLight);
    }
    Blackboard->SetValueAsBool(AvoidLightKey, bAvoidLight);
    if (!bAvoidLight && Blackboard->IsVectorValueSet(FleeLocationKey))
    {
        Blackboard->ClearValue(FleeLocationKey);
    }
}

UBTTask_HW3FindRetreat::UBTTask_HW3FindRetreat()
{
    NodeName = TEXT("Find reachable retreat beyond the light");
}

EBTNodeResult::Type UBTTask_HW3FindRetreat::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    const AAIController* Controller = OwnerComp.GetAIOwner();
    const AHW2GuardCharacter* Guard = Controller ? Cast<AHW2GuardCharacter>(Controller->GetPawn()) : nullptr;
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(OwnerComp.GetWorld());
    if (!Guard || !Blackboard || !Navigation)
    {
        return EBTNodeResult::Failed;
    }

    FHW3LightThreat Threat;
    const FVector Start = Guard->GetNavAgentLocation();
    const ANavigationData* NavData = Navigation->GetNavDataForProps(Guard->GetNavAgentPropertiesRef(), Start);
    if (!NavData || !Guard->GetGhostComponent()->FindLightThreat(Threat))
    {
        return EBTNodeResult::Failed;
    }

    FVector Away = (Start - Threat.Location).GetSafeNormal2D();
    if (Away.IsNearlyZero())
    {
        Away = Guard->GetActorForwardVector().GetSafeNormal2D();
    }

    const double OutsideRadius = Threat.Radius + 125.0;
    const double StartDistance = FVector::Dist2D(Start, Threat.Location);
    const double EscapeStep = FMath::Max(320.0, OutsideRadius - StartDistance + 160.0);
    double BestDistance = StartDistance + 100.0;
    TOptional<FVector> BestDestination;
    const float Directions[] = {0.0f, -28.0f, 28.0f, -55.0f, 55.0f, -82.0f, 82.0f, -110.0f, 110.0f};
    const double Steps[] = {EscapeStep, EscapeStep + 320.0, 300.0};
    for (const double Step : Steps)
    {
        for (const float Angle : Directions)
        {
            const FVector Desired = Start + Away.RotateAngleAxis(Angle, FVector::UpVector) * Step;
            FNavLocation Projected;
            if (!Navigation->ProjectPointToNavigation(Desired, Projected, FVector(170.0, 170.0, 230.0), NavData) ||
                ANightFire::IsLocationSafe(Guard->GetWorld(), Projected.Location))
            {
                continue;
            }

            const double Distance = FVector::Dist2D(Projected.Location, Threat.Location);
            FPathFindingQuery Query(Guard, *NavData, Start, Projected.Location);
            Query.SetAllowPartialPaths(false);
            if (Distance <= BestDistance || !Navigation->TestPathSync(Query))
            {
                continue;
            }

            if (Distance >= OutsideRadius)
            {
                Blackboard->SetValueAsVector(FleeLocationKey, Projected.Location);
                return EBTNodeResult::Succeeded;
            }
            BestDestination = Projected.Location;
            BestDistance = Distance;
        }
    }

    // In a dead end, gain distance and retry instead of walking toward the source.
    if (BestDestination.IsSet())
    {
        Blackboard->SetValueAsVector(FleeLocationKey, BestDestination.GetValue());
        return EBTNodeResult::Succeeded;
    }
    return EBTNodeResult::Failed;
}
