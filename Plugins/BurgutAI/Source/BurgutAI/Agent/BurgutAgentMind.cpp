#include "BurgutAgentMind.h"

#include "BurgutAgent.h"
#include "BurgutHealthComponent.h"
#include "BurgutTeamSubsystem.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UBurgutAgentMind::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner()->HasAuthority())
	{
		GetWorld()->GetTimerManager().SetTimer(MindTimer, this, &UBurgutAgentMind::UpdateMind, 0.25f, true);
	}
}

void UBurgutAgentMind::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MindTimer);
	}
	Super::EndPlay(EndPlayReason);
}

bool UBurgutAgentMind::GetLastThreat(FVector& Location, float& SecondsAgo) const
{
	Location = FVector::ZeroVector;
	SecondsAgo = 0.f;
	const UWorld* World = GetWorld();
	if (!World || LastThreatTime < 0.0 || World->GetTimeSeconds() - LastThreatTime > MemorySeconds)
	{
		return false;
	}

	Location = LastThreatLocation;
	SecondsAgo = static_cast<float>(World->GetTimeSeconds() - LastThreatTime);
	return true;
}

bool UBurgutAgentMind::ShareThreatWith(ABurgutAgent* Other)
{
	const ABurgutAgent* Agent = Cast<ABurgutAgent>(GetOwner());
	if (!Agent || !Agent->HasAuthority() || !Agent->IsAgentAlive() || !IsValid(Other) ||
		Other == Agent || Other->GetWorld() != GetWorld() || !Other->IsAgentAlive() ||
		Agent->Team == EBurgutTeam::Neutral || Other->Team != Agent->Team ||
		Agent->Squad.IsNone() || Other->Squad != Agent->Squad ||
		FVector::DistSquared(Agent->GetActorLocation(), Other->GetActorLocation()) > FMath::Square(2500.0))
	{
		return false;
	}

	UBurgutAgentMind* Recipient = Other->Mind.Get();
	FVector Location;
	float Age;
	if (!Recipient || !GetLastThreat(Location, Age) || Age > Recipient->MemorySeconds ||
		LastThreatTime <= Recipient->LastThreatTime)
	{
		return false;
	}

	Recipient->LastThreatLocation = Location;
	Recipient->LastThreatTime = LastThreatTime;
	return true;
}

bool UBurgutAgentMind::PlayMoodLine()
{
	const UWorld* World = GetWorld();
	const TObjectPtr<USoundBase>* Clip = MoodLines.Find(Mood);
	if (!World || World->GetNetMode() == NM_DedicatedServer || !IsValid(GetOwner()) ||
		!Clip || !IsValid(Clip->Get()) || World->GetTimeSeconds() - LastSpeechTime < 2.0)
	{
		return false;
	}

	LastSpeechTime = World->GetTimeSeconds();
	UGameplayStatics::PlaySoundAtLocation(this, Clip->Get(), GetOwner()->GetActorLocation());
	return true;
}

void UBurgutAgentMind::ReportThreat(FVector Location)
{
	if (const UWorld* World = GetWorld())
	{
		LastThreatLocation = Location;
		LastThreatTime = World->GetTimeSeconds();
	}
}

void UBurgutAgentMind::RecordMoveOutcome(bool bSucceeded)
{
	MovementConfidence = FMath::Lerp(MovementConfidence, bSucceeded ? 1.f : 0.f, 0.2f);
	if (MoveSamples < MAX_int32)
	{
		++MoveSamples;
	}
}

void UBurgutAgentMind::UpdateMind()
{
	ABurgutAgent* Agent = Cast<ABurgutAgent>(GetOwner());
	if (!IsValid(Agent) || !Agent->IsAgentAlive())
	{
		GetWorld()->GetTimerManager().ClearTimer(MindTimer);
		return;
	}

	ScanForThreat(*Agent);

	FVector ThreatLocation;
	float ThreatAge;
	EBurgutAgentMood NewMood = EBurgutAgentMood::Calm;
	if (Agent->HealthComponent->GetHealth() <= Agent->HealthComponent->GetMaxHealth() * 0.3f)
	{
		NewMood = EBurgutAgentMood::Distressed;
	}
	else if (GetLastThreat(ThreatLocation, ThreatAge))
	{
		NewMood = EBurgutAgentMood::Alert;
	}

	if (NewMood != Mood)
	{
		Mood = NewMood;
		OnMoodChanged.Broadcast(Mood);
	}

	if (IsValid(Agent) && Agent->IsAgentAlive())
	{
		UpdateDecision(*Agent, GetWorld()->GetTimeSeconds());
	}
}

void UBurgutAgentMind::ScanForThreat(const ABurgutAgent& Agent)
{
	if (Agent.Team == EBurgutTeam::Neutral || SightRange <= 0.f)
	{
		return;
	}

	FVector Eyes;
	FRotator EyeRotation;
	Agent.GetActorEyesViewPoint(Eyes, EyeRotation);
	const FVector Forward = EyeRotation.Vector();
	const double MinDot = FMath::Cos(FMath::DegreesToRadians(SightHalfAngle));
	const UWorld* World = GetWorld();
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BurgutAgentSight), false, &Agent);
	const FCollisionObjectQueryParams Objects(ECC_Pawn);
	TArray<FOverlapResult> NearbyPawns;
	World->OverlapMultiByObjectType(NearbyPawns, Eyes, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(SightRange), QueryParams);

	// Nishon: har qanday dushman jamoadagi pawn - yangi agent, eski dushman (ABurgutEnemyBase) yoki o'yinchi qahramoni.
	const AActor* NearestVisible = nullptr;
	double NearestDistanceSquared = FMath::Square(static_cast<double>(SightRange));
	for (const FOverlapResult& Overlap : NearbyPawns)
	{
		const AActor* Candidate = Overlap.GetActor();
		if (!IsValid(Candidate) || Candidate == &Agent || !UBurgutTeamSubsystem::IsActorAlive(Candidate) ||
			!UBurgutTeamSubsystem::AreHostile(&Agent, Candidate))
		{
			continue;
		}

		FVector TargetEyes;
		FRotator TargetRotation;
		Candidate->GetActorEyesViewPoint(TargetEyes, TargetRotation);
		const FVector Direction = TargetEyes - Eyes;
		const double DistanceSquared = Direction.SizeSquared();
		if (DistanceSquared > NearestDistanceSquared ||
			FVector::DotProduct(Forward, Direction.GetSafeNormal()) < MinDot)
		{
			continue;
		}

		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Eyes, TargetEyes, ECC_Visibility, QueryParams) ||
			Hit.GetActor() == Candidate)
		{
			NearestVisible = Candidate;
			NearestDistanceSquared = DistanceSquared;
		}
	}

	if (NearestVisible)
	{
		LastThreatLocation = NearestVisible->GetActorLocation();
		LastThreatTime = World->GetTimeSeconds();
		LastSeenTarget = const_cast<AActor*>(NearestVisible);
	}
}

void UBurgutAgentMind::UpdateDecision(ABurgutAgent& Agent, double Now)
{
	if (!bAutonomyEnabled || Policy == EBurgutAgentPolicy::Manual || Now < NextDecisionTime ||
		(Agent.GetOrder() != EBurgutAgentOrder::Idle && Agent.GetOrder() != EBurgutAgentOrder::MoveFailed))
	{
		return;
	}

	NextDecisionTime = Now + FMath::Lerp(3.5, 0.75, static_cast<double>(MovementConfidence));
	if (Policy == EBurgutAgentPolicy::FollowLeader)
	{
		Agent.FollowActor(Leader.Get());
		return;
	}

	FVector Location;
	float Age;
	if (GetLastThreat(Location, Age) &&
		FVector::DistSquared2D(Agent.GetActorLocation(), Location) > FMath::Square(150.0))
	{
		Agent.MoveToPoint(Location);
	}
}
