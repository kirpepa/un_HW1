#pragma once

#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_FindRetreat.generated.h"

UCLASS()
class HW1_API UBTTask_FindRetreat : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_FindRetreat();

protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
