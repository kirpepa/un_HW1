#include "HW3/BTTask_FindRetreat.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "HW3/BTService_SenseFire.h"
#include "NavigationSystem.h"

UBTTask_FindRetreat::UBTTask_FindRetreat()
{
    NodeName = TEXT("Find a reachable point away from fire");
}

EBTNodeResult::Type UBTTask_FindRetreat::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AI = OwnerComp.GetAIOwner();
    const APawn* Ghost = AI ? AI->GetPawn() : nullptr;
    UBlackboardComponent* Board = OwnerComp.GetBlackboardComponent();
    const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(OwnerComp.GetWorld());
    if (!Ghost || !Board || !Nav)
    {
        return EBTNodeResult::Failed;
    }

    const FVector Origin = Ghost->GetActorLocation();
    const FVector Threat = Board->GetValueAsVector(HW3Blackboard::FireThreat);
    const double CurrentDistance = FVector::Dist2D(Origin, Threat);
    if (CurrentDistance > 1000.0)
    {
        return EBTNodeResult::Failed;
    }

    FVector Away = (Origin - Threat).GetSafeNormal2D();
    if (Away.IsNearlyZero())
    {
        Away = Ghost->GetActorForwardVector();
    }

    for (const float Distance : {430.0f, 230.0f})
    {
        for (const float Angle : {0.0f, 35.0f, -35.0f, 70.0f, -70.0f, 100.0f, -100.0f})
        {
            const FVector Candidate = Origin + Distance * Away.RotateAngleAxis(Angle, FVector::UpVector);
            FNavLocation Destination;
            if (!Nav->ProjectPointToNavigation(Candidate, Destination, FVector(85, 85, 200))
                || FVector::Dist2D(Destination.Location, Threat) < CurrentDistance + 50.0)
            {
                continue;
            }

            FVector Obstruction;
            if (!UNavigationSystemV1::NavigationRaycast(AI, Origin, Destination.Location, Obstruction, nullptr, AI))
            {
                Board->SetValueAsVector(HW3Blackboard::FleeLocation, Destination.Location);
                return EBTNodeResult::Succeeded;
            }
        }
    }
    return EBTNodeResult::Failed;
}
