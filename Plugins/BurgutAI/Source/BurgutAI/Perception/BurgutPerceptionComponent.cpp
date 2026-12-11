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
	// Profil qiymatlari tekshiriladi: manfiy masofa yoki noto'g'ri burchak sezgini butunlay buzadi.
	auto Finite = [](float V, float Fallback) { return FMath::IsFinite(V) ? V : Fallback; };
	SightRange = FMath::Max(0.f, Finite(Profile->SightRange, 2500.f));
	DarkSightRange = FMath::Clamp(Finite(Profile->DarkSightRange, 900.f), 0.f, SightRange);
	SightHalfAngle = FMath::Clamp(Finite(Profile->SightHalfAngle, 55.f), 1.f, 180.f);
	TimeToNotice = FMath::Max(0.05f, Finite(Profile->TimeToNotice, 1.f));
	SuspicionDecay = FMath::Max(0.f, Finite(Profile->SuspicionDecay, 0.25f));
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
	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.f)
	{
		return;
	}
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
