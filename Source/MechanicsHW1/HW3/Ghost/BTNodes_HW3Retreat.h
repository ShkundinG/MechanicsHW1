#pragma once

#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTNodes_HW3Retreat.generated.h"

UCLASS()
class MECHANICSHW1_API UBTService_HW3LightReaction : public UBTService
{
    GENERATED_BODY()

public:
    UBTService_HW3LightReaction();

protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};

UCLASS()
class MECHANICSHW1_API UBTTask_HW3FindRetreat : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_HW3FindRetreat();

protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
