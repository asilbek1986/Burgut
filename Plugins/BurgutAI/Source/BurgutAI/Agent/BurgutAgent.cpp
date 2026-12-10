#include "BurgutAgent.h"

#include "BurgutAgentMind.h"
#include "BurgutHealthComponent.h"
#include "BurgutTeamSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

void ABurgutAgentController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (const ABurgutAgent* Agent = Cast<ABurgutAgent>(GetPawn()))
	{
		SetOrder(Agent->HealthComponent->IsDead() ? EBurgutAgentOrder::Disabled : EBurgutAgentOrder::Idle);
	}
}

void ABurgutAgentController::OnUnPossess()
{
	CancelOrder();
	Super::OnUnPossess();
}

bool ABurgutAgentController::CanAcceptOrder() const
{
	const ABurgutAgent* Agent = Cast<ABurgutAgent>(GetPawn());
	return HasAuthority() && IsValid(Agent) && !Agent->HealthComponent->IsDead();
}

bool ABurgutAgentController::Follow(AActor* Leader, float Distance)
{
	if (!CanAcceptOrder() || !IsValid(Leader) || Leader == GetPawn() || Leader->GetWorld() != GetWorld()
		|| !FMath::IsFinite(Distance) || Distance <= 0.f)
	{
		return false;
	}

	CancelOrder();
	FollowTarget = Leader;
	FollowRadius = Distance;
	GetWorldTimerManager().SetTimer(FollowTimer, this, &ABurgutAgentController::UpdateFollow, 0.5f, true);
	SetOrder(EBurgutAgentOrder::Follow);
	UpdateFollow();
	return true;
}

bool ABurgutAgentController::GoTo(const FVector& Destination, float AcceptanceRadius)
{
	if (!CanAcceptOrder() || Destination.ContainsNaN() || !FMath::IsFinite(AcceptanceRadius)
		|| AcceptanceRadius <= 0.f)
	{
		return false;
	}

	CancelOrder();
	FAIMoveRequest Request(Destination);
	Request.SetAcceptanceRadius(AcceptanceRadius);
	Request.SetUsePathfinding(true);
	Request.SetAllowPartialPath(false);
	const FPathFollowingRequestResult Result = MoveTo(Request);
	if (Result.Code == EPathFollowingRequestResult::Failed)
	{
		CastChecked<ABurgutAgent>(GetPawn())->RecordMoveOutcome(false);
		SetOrder(EBurgutAgentOrder::MoveFailed);
		return false;
	}
	if (Result.Code == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		CastChecked<ABurgutAgent>(GetPawn())->RecordMoveOutcome(true);
		SetOrder(EBurgutAgentOrder::Idle);
		return true;
	}

	ActiveMove = Result.MoveId;
	SetOrder(EBurgutAgentOrder::MoveToPoint);
	return true;
}

bool ABurgutAgentController::Hold()
{
	if (!CanAcceptOrder())
	{
		return false;
	}
	CancelOrder();
	SetOrder(EBurgutAgentOrder::Hold);
	return true;
}

void ABurgutAgentController::DisableAgent()
{
	CancelOrder();
	SetOrder(EBurgutAgentOrder::Disabled);
}

void ABurgutAgentController::CancelOrder()
{
	FollowTarget.Reset();
	GetWorldTimerManager().ClearTimer(FollowTimer);
	ActiveMove = FAIRequestID::InvalidRequest;
	StopMovement();
}

void ABurgutAgentController::UpdateFollow()
{
	if (Order != EBurgutAgentOrder::Follow || !CanAcceptOrder())
	{
		return;
	}

	AActor* Leader = FollowTarget.Get();
	if (!IsValid(Leader))
	{
		CancelOrder();
		SetOrder(EBurgutAgentOrder::Idle);
		return;
	}
	if (GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		FAIMoveRequest Request(Leader);
		Request.SetAcceptanceRadius(FollowRadius);
		Request.SetUsePathfinding(true);
		Request.SetAllowPartialPath(false);
		MoveTo(Request);
	}
}

void ABurgutAgentController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);
	if (Order == EBurgutAgentOrder::MoveToPoint && ActiveMove == RequestID)
	{
		ActiveMove = FAIRequestID::InvalidRequest;
		if (ABurgutAgent* Agent = Cast<ABurgutAgent>(GetPawn()))
		{
			Agent->RecordMoveOutcome(Result.IsSuccess());
		}
		SetOrder(Result.IsSuccess() ? EBurgutAgentOrder::Idle : EBurgutAgentOrder::MoveFailed);
	}
}

void ABurgutAgentController::SetOrder(EBurgutAgentOrder NewOrder)
{
	Order = NewOrder;
	if (ABurgutAgent* Agent = Cast<ABurgutAgent>(GetPawn()))
	{
		Agent->UpdateOrder(NewOrder);
	}
}

ABurgutAgent::ABurgutAgent()
{
	AIControllerClass = ABurgutAgentController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	HealthComponent = CreateDefaultSubobject<UBurgutHealthComponent>(TEXT("Health"));
	Mind = CreateDefaultSubobject<UBurgutAgentMind>(TEXT("Mind"));
}

float ABurgutAgent::GetGroundSpeed() const
{
	return GetVelocity().Size2D();
}

bool ABurgutAgent::IsAgentAlive() const
{
	return !HealthComponent->IsDead();
}

void ABurgutAgent::RecordMoveOutcome(bool bSucceeded)
{
	Mind->RecordMoveOutcome(bSucceeded);
}

void ABurgutAgent::BeginPlay()
{
	HealthComponent->InitHealth(MaxHealth);
	HealthComponent->OnDied.AddDynamic(this, &ABurgutAgent::HandleDeath);
	Super::BeginPlay();
	if (HasAuthority())
	{
		if (UBurgutTeamSubsystem* TeamSys = GetWorld()->GetSubsystem<UBurgutTeamSubsystem>())
		{
			TeamSys->RegisterMember(this);
		}
	}
}

void ABurgutAgent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UBurgutTeamSubsystem* TeamSys = World->GetSubsystem<UBurgutTeamSubsystem>())
		{
			TeamSys->UnregisterMember(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ABurgutAgent::OnTeamNoise(const FVector& Location, EBurgutNoiseType Type)
{
	// Betaraf agent va o'z jamoasining qadam tovushi xavf emas; o'q, portlash va jasad - xavf.
	if (Team == EBurgutTeam::Neutral || !Mind || (Type == EBurgutNoiseType::Footstep && Team == EBurgutTeam::Heroes))
	{
		return;
	}
	Mind->ReportThreat(Location);
}

void ABurgutAgent::OnTeamAlert(const FVector& Location)
{
	if (Team != EBurgutTeam::Neutral && Mind)
	{
		Mind->ReportThreat(Location);
	}
}

bool ABurgutAgent::GetLastThreatLocation(FVector& OutLocation) const
{
	float Age = 0.f;
	return Mind && Mind->GetLastThreat(OutLocation, Age);
}

float ABurgutAgent::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || HealthComponent->IsDead() || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.f)
	{
		return 0.f;
	}
	const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	return HealthComponent->ApplyDamage(Damage, DamageCauser);
}

bool ABurgutAgent::FollowActor(AActor* Leader, float Distance)
{
	ABurgutAgentController* AgentController = Cast<ABurgutAgentController>(GetController());
	return AgentController && AgentController->Follow(Leader, Distance);
}

bool ABurgutAgent::MoveToPoint(FVector Destination, float AcceptanceRadius)
{
	ABurgutAgentController* AgentController = Cast<ABurgutAgentController>(GetController());
	return AgentController && AgentController->GoTo(Destination, AcceptanceRadius);
}

bool ABurgutAgent::HoldPosition()
{
	ABurgutAgentController* AgentController = Cast<ABurgutAgentController>(GetController());
	return AgentController && AgentController->Hold();
}

void ABurgutAgent::UpdateOrder(EBurgutAgentOrder NewOrder)
{
	if (CurrentOrder != NewOrder)
	{
		CurrentOrder = NewOrder;
		OnOrderChanged.Broadcast(NewOrder);
	}
}

void ABurgutAgent::HandleDeath(AActor* Killer)
{
	GetCharacterMovement()->DisableMovement();
	if (ABurgutAgentController* AgentController = Cast<ABurgutAgentController>(GetController()))
	{
		AgentController->DisableAgent();
	}
	else
	{
		UpdateOrder(EBurgutAgentOrder::Disabled);
	}
}
