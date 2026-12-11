#include "BurgutEnemyBase.h"
#include "BurgutEnemyProfile.h"
#include "BurgutHealthComponent.h"
#include "BurgutPerceptionComponent.h"
#include "BurgutTeamSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "DrawDebugHelpers.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "GameFramework/DamageType.h"

ABurgutEnemyBase::ABurgutEnemyBase()
{
	PrimaryActorTick.bCanEverTick = true;

	HealthComponent = CreateDefaultSubobject<UBurgutHealthComponent>(TEXT("Health"));
	PerceptionComponent = CreateDefaultSubobject<UBurgutPerceptionComponent>(TEXT("Perception"));

	// Xaritaga qo'yilganda ham, koddan yaratilganda ham AI boshqaradi.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->RotationRate = FRotator(0.f, 300.f, 0.f);
	}

	// Manny kabi standart modellar kapsula ichiga to'g'ri tushishi uchun.
	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		SkelMesh->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));
	}
}

void ABurgutEnemyBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyProfileVisuals();
}

void ABurgutEnemyBase::ApplyProfileVisuals()
{
	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (!Profile || !SkelMesh)
	{
		return;
	}
	if (!Profile->BodyMesh.IsNull())
	{
		if (USkeletalMesh* Body = Profile->BodyMesh.LoadSynchronous())
		{
			SkelMesh->SetSkeletalMeshAsset(Body);
		}
	}
	if (!Profile->AnimClass.IsNull())
	{
		if (UClass* Anim = Profile->AnimClass.LoadSynchronous())
		{
			SkelMesh->SetAnimInstanceClass(Anim);
		}
	}
}

const UBurgutEnemyProfile* ABurgutEnemyBase::GetProfileOrDefault() const
{
	return Profile ? Profile.Get() : GetDefault<UBurgutEnemyProfile>();
}

bool ABurgutEnemyBase::GetLastThreatLocation(FVector& OutLocation) const
{
	OutLocation = LastKnownLocation;
	return bHasLastKnownLocation;
}

bool ABurgutEnemyBase::HasRadio() const
{
	return GetProfileOrDefault()->bHasRadio;
}

void ABurgutEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	ApplyProfileVisuals();

	const UBurgutEnemyProfile* P = GetProfileOrDefault();
	HealthComponent->InitHealth(P->MaxHealth);
	HealthComponent->OnDied.AddDynamic(this, &ABurgutEnemyBase::HandleDeath);
	PerceptionComponent->ApplyProfile(P);

	// Hozircha nishon - o'yinchi boshqarayotgan qahramon.
	if (!PerceptionComponent->GetTarget())
	{
		PerceptionComponent->SetTarget(UGameplayStatics::GetPlayerPawn(this, 0));
	}

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = P->PatrolSpeed;
	}

	if (UBurgutTeamSubsystem* Team = GetWorld()->GetSubsystem<UBurgutTeamSubsystem>())
	{
		Team->RegisterEnemy(this);
	}
}

void ABurgutEnemyBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UBurgutTeamSubsystem* Team = World->GetSubsystem<UBurgutTeamSubsystem>())
		{
			Team->UnregisterEnemy(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ABurgutEnemyBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		return;
	}

	// Qahramon o'zgargan bo'lishi mumkin (ikki qahramon navbat bilan o'ynaladi).
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		APawn* Wanted = UBurgutTeamSubsystem::bTestIgnoreHeroes ? nullptr : PlayerPawn;   // sinov rejimi: qahramonni ko'rmaydi
		if (PerceptionComponent->GetTarget() != Wanted)
		{
			PerceptionComponent->SetTarget(Wanted);
		}
	}

	PerceptionComponent->UpdatePerception(DeltaSeconds);
	UpdateAwareness(DeltaSeconds);
	if (!IsDead())
	{
		UpdateBehavior(DeltaSeconds);
	}

	// Sozlash yozuvi ("Tinch 0%") faqat -BurgutDebugAI bilan: aks holda o'yinda va xarita ustida ko'rinib qoladi.
	static const bool bDebugCmd = FParse::Param(FCommandLine::Get(), TEXT("BurgutDebugAI"));
	if (bDebugShowAwareness && bDebugCmd)
	{
		static const FColor Colors[] = { FColor::Green, FColor::Yellow, FColor::Red, FColor::Orange, FColor::Black };
		const FString Text = FString::Printf(TEXT("%s  %d%%"),
			*UEnum::GetDisplayValueAsText(Awareness).ToString(),
			FMath::RoundToInt(PerceptionComponent->GetSuspicion() * 100.f));
		DrawDebugString(GetWorld(), FVector(0.f, 0.f, 120.f), Text, this, Colors[(int32)Awareness], 0.f, true, 1.3f);
	}
}

void ABurgutEnemyBase::UpdateAwareness(float DeltaSeconds)
{
	const UBurgutEnemyProfile* P = GetProfileOrDefault();
	const bool bSees = PerceptionComponent->SeesTarget();
	const float Suspicion = PerceptionComponent->GetSuspicion();

	if (bSees)
	{
		LastKnownLocation = PerceptionComponent->GetLastSeenLocation();
		bHasLastKnownLocation = true;
	}

	switch (Awareness)
	{
	case EBurgutAwareness::Calm:
		if (bSees && Suspicion >= 1.f)
		{
			SetAwareness(EBurgutAwareness::Alert);
		}
		else if (Suspicion >= 0.3f)
		{
			SetAwareness(EBurgutAwareness::Suspicious);
		}
		break;

	case EBurgutAwareness::Suspicious:
		if (bSees && Suspicion >= 1.f)
		{
			SetAwareness(EBurgutAwareness::Alert);
		}
		else if (Suspicion <= 0.f)
		{
			SetAwareness(EBurgutAwareness::Calm);
		}
		break;

	case EBurgutAwareness::Alert:
		if (!bSees && PerceptionComponent->GetTimeSinceSeen() >= P->LoseTargetTime)
		{
			SetAwareness(EBurgutAwareness::Searching);
		}
		break;

	case EBurgutAwareness::Searching:
		if (bSees && Suspicion >= 0.5f)
		{
			// Qidirayotgan askar ziyrak: yarim shubhada ham trevogaga qaytadi.
			SetAwareness(EBurgutAwareness::Alert);
		}
		else
		{
			SearchTimeLeft -= DeltaSeconds;
			if (SearchTimeLeft <= 0.f)
			{
				PerceptionComponent->ResetSuspicion();
				SetAwareness(EBurgutAwareness::Calm);
			}
		}
		break;

	default:
		break;
	}
}

void ABurgutEnemyBase::SetAwareness(EBurgutAwareness NewState)
{
	if (NewState == Awareness)
	{
		return;
	}

	const EBurgutAwareness OldState = Awareness;
	Awareness = NewState;

	const UBurgutEnemyProfile* P = GetProfileOrDefault();

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		const bool bHurry = NewState == EBurgutAwareness::Alert || NewState == EBurgutAwareness::Searching;
		Move->MaxWalkSpeed = bHurry ? P->AlertSpeed : P->PatrolSpeed;
	}

	if (NewState == EBurgutAwareness::Alert)
	{
		PerceptionComponent->AddSuspicion(1.f);
		ReactionLeft = P->ReactionTime;
		FireCooldown = 0.f;

		// Ratsiya orqali sheriklarga. Ular trevogaga o'tsa, o'zlari ham uzatadi.
		if (P->bHasRadio)
		{
			if (UBurgutTeamSubsystem* Team = GetWorld()->GetSubsystem<UBurgutTeamSubsystem>())
			{
				Team->BroadcastAlert(this, LastKnownLocation, P->RadioRange);
			}
		}
	}
	else if (NewState == EBurgutAwareness::Searching)
	{
		SearchTimeLeft = P->SearchDuration;
		bHasSearchPoint = false;
	}
	else if (NewState == EBurgutAwareness::Suspicious)
	{
		SuspiciousTime = 0.f;
	}
	else if (NewState == EBurgutAwareness::Calm)
	{
		// Postiga qaytadi: eng yaqin patrul nuqtasidan davom etadi.
		WaitTimer = 0.f;
		float Best = TNumericLimits<float>::Max();
		for (int32 i = 0; i < PatrolPoints.Num(); ++i)
		{
			const float D = FVector::DistSquared(GetActorLocation(), PatrolPoints[i]);
			if (D < Best)
			{
				Best = D;
				PatrolIndex = i;
			}
		}
	}

	SpeakFor(NewState);
	OnAwarenessChanged(OldState, NewState);
}

void ABurgutEnemyBase::OnAwarenessChanged_Implementation(EBurgutAwareness OldState, EBurgutAwareness NewState)
{
}

void ABurgutEnemyBase::HearNoise(FVector Location, EBurgutNoiseType Type)
{
	if (IsDead())
	{
		return;
	}

	const UBurgutEnemyProfile* P = GetProfileOrDefault();
	const float Distance = FVector::Dist(GetActorLocation(), Location);

	switch (Type)
	{
	case EBurgutNoiseType::Gunshot:
	case EBurgutNoiseType::Explosion:
		if (Distance <= P->GunshotHearingRange)
		{
			AlertTo(Location);
		}
		break;

	case EBurgutNoiseType::Footstep:
		if (Distance <= P->FootstepHearingRange && Awareness != EBurgutAwareness::Alert)
		{
			// Qanchalik yaqin bo'lsa, shunchalik shubhali.
			const float Closeness = 1.f - FMath::Clamp(Distance / FMath::Max(1.f, P->FootstepHearingRange), 0.f, 1.f);
			PerceptionComponent->AddSuspicion(0.25f + 0.35f * Closeness);
			Investigate(Location);
		}
		break;

	case EBurgutNoiseType::Body:
		AlertTo(Location);
		break;
	}
}

void ABurgutEnemyBase::AlertTo(FVector Location)
{
	if (IsDead())
	{
		return;
	}
	LastKnownLocation = Location;
	bHasLastKnownLocation = true;
	SetAwareness(EBurgutAwareness::Alert);
}

void ABurgutEnemyBase::Investigate(FVector Location)
{
	if (IsDead())
	{
		return;
	}
	LastKnownLocation = Location;
	bHasLastKnownLocation = true;
	if (Awareness == EBurgutAwareness::Calm)
	{
		PerceptionComponent->AddSuspicion(0.3f);
		SetAwareness(EBurgutAwareness::Suspicious);
	}
}

float ABurgutEnemyBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (IsDead() || Actual <= 0.f)
	{
		return Actual;
	}

	HealthComponent->ApplyDamage(Actual, DamageCauser);

	// Tirik qolsa - o'q qayerdan kelganini biladi.
	if (!IsDead())
	{
		const AActor* Source = EventInstigator && EventInstigator->GetPawn() ? EventInstigator->GetPawn() : DamageCauser;
		AlertTo(Source ? Source->GetActorLocation() : GetActorLocation());
	}
	return Actual;
}

void ABurgutEnemyBase::HandleDeath(AActor* Killer)
{
	SetAwareness(EBurgutAwareness::Dead);

	StopMoving();
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->DisableMovement();
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	// Ragdoll: tana yerga yiqiladi.
	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		SkelMesh->SetCollisionProfileName(TEXT("Ragdoll"));
		SkelMesh->SetSimulatePhysics(true);
	}
}

void ABurgutEnemyBase::SetPatrolPoints(const TArray<FVector>& Points)
{
	PatrolPoints = Points;
	PatrolIndex = 0;
	WaitTimer = 0.f;
}

bool ABurgutEnemyBase::MoveTo(const FVector& Destination, float AcceptRadius)
{
	if (FVector::Dist2D(GetActorLocation(), Destination) <= AcceptRadius)
	{
		StopMoving();
		return true;
	}

	const bool bNewTarget = FVector::DistSquared(LastMoveTarget, Destination) > FMath::Square(80.f);
	if (bNewTarget)
	{
		LastMoveTarget = Destination;
		bMoveRequested = false;
		bDirectMove = false;
	}

	AAIController* AIC = Cast<AAIController>(GetController());
	if (!bDirectMove && AIC)
	{
		const bool bIdle = AIC->GetMoveStatus() == EPathFollowingStatus::Idle;
		if (!bMoveRequested || bIdle)
		{
			const EPathFollowingRequestResult::Type Result = AIC->MoveToLocation(Destination, AcceptRadius * 0.8f, false, true, true, true);
			bMoveRequested = true;
			if (Result == EPathFollowingRequestResult::Failed)
			{
				// NavMesh yo'q yoki yo'l topilmadi: to'g'ri yo'nalishda yuramiz.
				bDirectMove = true;
			}
			else if (Result == EPathFollowingRequestResult::AlreadyAtGoal)
			{
				return true;
			}
		}
	}
	else
	{
		bDirectMove = true;
	}

	if (bDirectMove)
	{
		AddMovementInput((Destination - GetActorLocation()).GetSafeNormal2D());
	}
	return false;
}

void ABurgutEnemyBase::StopMoving()
{
	if (AAIController* AIC = Cast<AAIController>(GetController()))
	{
		if (bMoveRequested)
		{
			AIC->StopMovement();
		}
	}
	bMoveRequested = false;
	bDirectMove = false;
	LastMoveTarget = FVector(1.0e9f);
}

void ABurgutEnemyBase::FaceTowards(const FVector& Location, float DeltaSeconds)
{
	const FVector Dir = (Location - GetActorLocation()).GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		return;
	}
	const FRotator Want(0.f, Dir.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Want, DeltaSeconds, 6.f));
}

FVector ABurgutEnemyBase::PickSearchPoint() const
{
	const UBurgutEnemyProfile* P = GetProfileOrDefault();
	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation Out;
		if (Nav->GetRandomReachablePointInRadius(LastKnownLocation, P->SearchMaxRadius, Out))
		{
			return Out.Location;
		}
	}
	const float Angle = FMath::FRandRange(0.f, 2.f * PI);
	const float Radius = FMath::FRandRange(300.f, FMath::Max(300.f, P->SearchMaxRadius));
	return LastKnownLocation + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius;
}

void ABurgutEnemyBase::UpdateBehavior(float DeltaSeconds)
{
	const UBurgutEnemyProfile* P = GetProfileOrDefault();

	switch (Awareness)
	{
	case EBurgutAwareness::Calm:
		if (PatrolPoints.Num() > 0)
		{
			if (WaitTimer > 0.f)
			{
				WaitTimer -= DeltaSeconds;
			}
			else if (MoveTo(PatrolPoints[PatrolIndex], 60.f))
			{
				WaitTimer = P->WaitAtPoint;
				PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();
			}
		}
		break;

	case EBurgutAwareness::Suspicious:
		// Avval to'xtab qaraydi, keyin borib tekshiradi.
		SuspiciousTime += DeltaSeconds;
		if (SuspiciousTime < 1.5f || MoveTo(LastKnownLocation, 150.f))
		{
			StopMoving();
			FaceTowards(LastKnownLocation, DeltaSeconds);
		}
		break;

	case EBurgutAwareness::Alert:
	{
		AActor* Target = PerceptionComponent->GetTarget();
		if (Target && PerceptionComponent->SeesTarget())
		{
			const float Distance = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
			if (Distance > P->PreferredCombatRange)
			{
				MoveTo(Target->GetActorLocation(), P->PreferredCombatRange * 0.8f);
			}
			else
			{
				StopMoving();
			}
			FaceTowards(Target->GetActorLocation(), DeltaSeconds);

			if (ReactionLeft > 0.f)
			{
				ReactionLeft -= DeltaSeconds;
			}
			else
			{
				FireCooldown -= DeltaSeconds;
				if (FireCooldown <= 0.f)
				{
					ShootAt(Target);
					FireCooldown = P->FireInterval * FMath::FRandRange(0.8f, 1.2f);
				}
			}
		}
		else
		{
			// Ko'rmayapti: oxirgi ko'rilgan joyga yuguradi. Qayta ko'rsa yana reaksiya vaqti kerak.
			ReactionLeft = FMath::Max(ReactionLeft, P->ReactionTime * 0.5f);
			if (MoveTo(LastKnownLocation, 120.f))
			{
				FaceTowards(LastKnownLocation, DeltaSeconds);
			}
		}
		break;
	}

	case EBurgutAwareness::Searching:
		if (!bHasSearchPoint)
		{
			SearchPoint = PickSearchPoint();
			bHasSearchPoint = true;
			SearchPointWait = 0.f;
			SearchPointTime = 0.f;
		}
		if (SearchPointWait > 0.f)
		{
			// Nuqtaga yetdi: atrofga qarab turadi.
			SearchPointWait -= DeltaSeconds;
			AddActorWorldRotation(FRotator(0.f, 50.f * DeltaSeconds, 0.f));
			if (SearchPointWait <= 0.f)
			{
				bHasSearchPoint = false;
			}
		}
		else
		{
			SearchPointTime += DeltaSeconds;
			if (MoveTo(SearchPoint, 100.f) || SearchPointTime > 12.f)
			{
				SearchPointWait = FMath::FRandRange(1.5f, 3.f);
			}
		}
		break;

	default:
		break;
	}
}

void ABurgutEnemyBase::ShootAt(AActor* Target)
{
	UWorld* World = GetWorld();
	if (!Target || !World)
	{
		return;
	}
	const UBurgutEnemyProfile* P = GetProfileOrDefault();

	FVector Eye;
	FRotator EyeRot;
	GetActorEyesViewPoint(Eye, EyeRot);
	const FVector TargetLoc = Target->GetActorLocation();
	const float Distance = FVector::Dist(Eye, TargetLoc);

	// Aniqlik masofa bilan pasayadi (Accuracy 0.35 bo'lsa: yonida ~75%, 25 m da ~10%).
	const float HitChance = FMath::Clamp(P->Accuracy + 0.4f - Distance / 4000.f, 0.08f, 0.9f);
	const bool bHit = FMath::FRand() < HitChance;
	const FVector Aim = bHit ? TargetLoc : TargetLoc + FMath::VRand() * 160.f;

	// O'q yo'lida devor bo'lsa tegmaydi.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutShot), true, this);
	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(Hit, Eye, Aim, ECC_Visibility, Params) && Hit.GetActor() != Target;

	DrawDebugLine(World, Eye + GetActorForwardVector() * 50.f, bBlocked ? Hit.ImpactPoint : Aim, FColor(255, 60, 40), false, 0.06f, 0, 0.6f);

	if (P->ShotSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, P->ShotSound, GetActorLocation());
	}

	if (bHit && !bBlocked)
	{
		UGameplayStatics::ApplyDamage(Target, P->ShotDamage, GetController(), this, UDamageType::StaticClass());
	}

	// O'q ovozi sheriklarga ham eshitiladi.
	UBurgutTeamSubsystem::ReportNoiseInWorld(World, GetActorLocation(), EBurgutNoiseType::Gunshot, this);
}

void ABurgutEnemyBase::SpeakFor(EBurgutAwareness State)
{
	const UBurgutEnemyProfile* P = GetProfileOrDefault();
	const double Now = GetWorld()->GetTimeSeconds();
	if (State != EBurgutAwareness::Dead && Now - LastVoiceTime < P->VoiceCooldown)
	{
		return;
	}

	const TArray<TObjectPtr<USoundBase>>* Lines = nullptr;
	switch (State)
	{
	case EBurgutAwareness::Calm:		Lines = &P->CalmLines; break;
	case EBurgutAwareness::Suspicious:	Lines = &P->SuspiciousLines; break;
	case EBurgutAwareness::Alert:		Lines = &P->AlertLines; break;
	case EBurgutAwareness::Searching:	Lines = &P->SearchLines; break;
	case EBurgutAwareness::Dead:		Lines = &P->DeathLines; break;
	}

	if (!Lines || Lines->Num() == 0)
	{
		return;
	}

	if (USoundBase* Sound = (*Lines)[FMath::RandRange(0, Lines->Num() - 1)])
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation() + FVector(0.f, 0.f, 60.f));
		LastVoiceTime = Now;
	}
}
