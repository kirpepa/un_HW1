#include "HW3/BTService_SenseFire.h"

#include "AI/HW2AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "HW1Character.h"
#include "HW3/HW3Brazier.h"
#include "HW3/HW3Ghost.h"
#include "HW3/HW3Torch.h"
#include "Kismet/GameplayStatics.h"

UBTService_SenseFire::UBTService_SenseFire()
{
    NodeName = TEXT("Sense torch and lit refuges");
    Interval = 0.1f;
    RandomDeviation = 0.0f;
    bNotifyTick = true;
}

void UBTService_SenseFire::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
    AHW2AIController* Controller = Cast<AHW2AIController>(OwnerComp.GetAIOwner());
    AHW3Ghost* Ghost = Controller ? Controller->GetPawn<AHW3Ghost>() : nullptr;
    UBlackboardComponent* Board = OwnerComp.GetBlackboardComponent();
    if (!Ghost || !Board || Ghost->IsDissolving())
    {
        return;
    }

    const AHW1Character* Player = Cast<AHW1Character>(UGameplayStatics::GetPlayerPawn(Ghost, 0));
    const bool bInTorchLight = Player && Player->GetTorch()->Illuminates(*Ghost);
    const bool bSeesPlayer = Player && Board->GetValueAsObject(HW2Blackboard::TargetActor) == Player;
    const AHW3Brazier* Refuge = Player
        ? AHW3Brazier::FindShelter(*Ghost->GetWorld(), Player->GetActorLocation()) : nullptr;
    const bool bWasFleeing = Board->GetValueAsBool(HW3Blackboard::ShouldFlee);
    const bool bNearRefuge = Refuge && FVector::DistSquared2D(Ghost->GetActorLocation(),
        Refuge->GetActorLocation()) <= FMath::Square(820.0f);
    // Turning away from a brazier must not immediately restart the chase.
    const bool bRemembersRefuge = Refuge && bWasFleeing
        && Board->GetValueAsVector(HW3Blackboard::FireThreat).Equals(Refuge->GetActorLocation());
    const bool bFleeRefuge = Refuge && (bSeesPlayer || bNearRefuge || bRemembersRefuge);

    if (bInTorchLight)
    {
        Ghost->ApplyTorchDamage(FMath::Min(DeltaSeconds, Interval * 2.0f));
        if (Ghost->IsDissolving())
        {
            return;
        }
    }

    const bool bShouldFlee = bInTorchLight || bFleeRefuge;
    if (bShouldFlee)
    {
        const FVector Threat = bFleeRefuge ? Refuge->GetActorLocation() : Player->GetActorLocation();
        Board->SetValueAsVector(HW3Blackboard::FireThreat, Threat);
        Controller->SetGuardState(EHW2GuardState::Flee);
    }
    else if (bWasFleeing)
    {
        Controller->SetGuardState(bSeesPlayer ? EHW2GuardState::Chase : EHW2GuardState::Patrol);
    }
    Board->SetValueAsBool(HW3Blackboard::ShouldFlee, bShouldFlee);
}
