#pragma once

#include "BehaviorTree/BTService.h"
#include "BTService_SenseFire.generated.h"

namespace HW3Blackboard
{
    inline const FName ShouldFlee(TEXT("ShouldFlee"));
    inline const FName FireThreat(TEXT("FireThreat"));
    inline const FName FleeLocation(TEXT("FleeLocation"));
}

UCLASS()
class HW1_API UBTService_SenseFire : public UBTService
{
    GENERATED_BODY()

public:
    UBTService_SenseFire();

protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
