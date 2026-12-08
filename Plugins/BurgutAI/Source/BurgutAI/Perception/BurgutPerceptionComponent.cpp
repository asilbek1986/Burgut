#include "BurgutPerceptionComponent.h"
#include "BurgutEnemyProfile.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

UBurgutPerceptionComponent::UBurgutPerceptionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBurgutPerceptionComponent::ApplyProfile(const UBurgutEnemyProfile* Profile)
{
	if (!Profile)
	{
		return;
	}
	SightRange = Profile->SightRange;
	DarkSightRange = Profile->DarkSightRange;
	SightHalfAngle = Profile->SightHalfAngle;
	TimeToNotice = FMath::Max(0.05f, Profile->TimeToNotice);
	SuspicionDecay = Profile->SuspicionDecay;
}

bool UBurgutPerceptionComponent::CanSee(const AActor* Other, float& OutDistance) const
{
	OutDistance = 0.f;
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !Other || !World)
	{
		return false;
	}

	FVector EyeLocation;
	FRotator EyeRotation;
	Owner->GetActorEyesViewPoint(EyeLocation, EyeRotation);

	// Ko'krak balandligiga qaraymiz, oyoqqa emas.
	const FVector TargetPoint = Other->GetActorLocation() + FVector(0.f, 0.f, 40.f);
	const FVector ToTarget = TargetPoint - EyeLocation;
	OutDistance = ToTarget.Size();

	const float Range = bTargetInDarkness ? DarkSightRange : SightRange;
	if (OutDistance > Range)
	{
		return false;
	}

	if (OutDistance > CloseSenseRange)
	{
		const float CosLimit = FMath::Cos(FMath::DegreesToRadians(SightHalfAngle));
		const FVector Forward = Owner->GetActorForwardVector();
		if (FVector::DotProduct(Forward, ToTarget.GetSafeNormal()) < CosLimit)
		{
			return false;
		}
	}

	// To'siqlar orqali ko'rmaydi.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutSight), true, Owner);
	Params.AddIgnoredActor(Other);
	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, EyeLocation, TargetPoint, ECC_Visibility, Params);
}

void UBurgutPerceptionComponent::AddSuspicion(float Amount)
{
	Suspicion = FMath::Clamp(Suspicion + Amount, 0.f, 1.f);
}

void UBurgutPerceptionComponent::UpdatePerception(float DeltaSeconds)
{
	AActor* Current = Target.Get();
	float Distance = 0.f;
	bSeesTarget = Current && CanSee(Current, Distance);

	if (bSeesTarget)
	{
		TimeSinceSeen = 0.f;
		LastSeenLocation = Current->GetActorLocation();

		// Yaqinroq bo'lsa tezroq payqaydi: uzoqda 0.3x, yonida 2x tezlik.
		const float Range = FMath::Max(1.f, bTargetInDarkness ? DarkSightRange : SightRange);
		const float Closeness = 1.f - FMath::Clamp(Distance / Range, 0.f, 1.f);
		const float Rate = FMath::Lerp(0.3f, 2.f, Closeness) / TimeToNotice;
		AddSuspicion(Rate * DeltaSeconds);
	}
	else
	{
		TimeSinceSeen += DeltaSeconds;
		AddSuspicion(-SuspicionDecay * DeltaSeconds);
	}
}
