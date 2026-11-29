#include "BurgutGuard.h"

#include "AIController.h"
#include "BurgutCharacter.h"
#include "BurgutDrone.h"
#include "BurgutGreybox.h"
#include "BurgutMissionState.h"
#include "BurgutSettings.h"
#include "BurgutSound.h"
#include "Components/SpotLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"

ABurgutGuard::ABurgutGuard()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(35.f, 92.f);
	// O'yinchining o'qi soqchiga tegishi uchun.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	BaseEyeHeight = 70.f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	// Vaqtinchalik tana: silindr + bosh + "ko'zoynak" (qaysi tomonga qarayotganini ko'rsatadi).
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetRelativeLocation(FVector(0.f, 0.f, -12.f));
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.6f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(GetCapsuleComponent());
	Head->SetRelativeLocation(FVector(0.f, 0.f, 78.f));
	Head->SetRelativeScale3D(FVector(0.28f));
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Visor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visor"));
	Visor->SetupAttachment(GetCapsuleComponent());
	Visor->SetRelativeLocation(FVector(13.f, 0.f, 80.f));
	Visor->SetRelativeScale3D(FVector(0.06f, 0.22f, 0.07f));
	Visor->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(GetCapsuleComponent());
	Flashlight->SetRelativeLocation(FVector(20.f, 15.f, 45.f));
	Flashlight->SetRelativeRotation(FRotator(-8.f, 0.f, 0.f));
	Flashlight->SetIntensityUnits(ELightUnits::Candelas);
	Flashlight->SetIntensity(300.f);
	Flashlight->SetAttenuationRadius(1500.f);
	Flashlight->SetInnerConeAngle(12.f);
	Flashlight->SetOuterConeAngle(22.f);
	Flashlight->SetCastShadows(false);
	Flashlight->SetVisibility(false);

	// Haqiqiy odam modeli (Manny), avtomatli yurish animatsiyalari va qo'lida AK-47.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DeathAnimFinder(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleFinder(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkFinder(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Fwd.MF_Rifle_Walk_Fwd"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> JogFinder(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Jog/MF_Rifle_Jog_Fwd.MF_Rifle_Jog_Fwd"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> HitFinder(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GuardRifleMesh(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/Ka47/SM_KA47_X.SM_KA47_X"));

	const bool bHasManny = MannyMesh.Succeeded();
	if (bHasManny)
	{
		GetMesh()->SetSkeletalMesh(MannyMesh.Object);
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -92.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// Uzoqlashganda soddalashtirilgan LOD umurtqa suyaklarini olib tashlab, tanani bukib qo'yadi - doim to'liq model.
		GetMesh()->SetForcedLOD(1);
		Body->SetVisibility(false);
		Head->SetVisibility(false);
		Visor->SetVisibility(false);
	}
	IdleAnim = IdleFinder.Succeeded() ? IdleFinder.Object : nullptr;
	WalkAnim = WalkFinder.Succeeded() ? WalkFinder.Object : nullptr;
	JogAnim = JogFinder.Succeeded() ? JogFinder.Object : nullptr;
	HitAnim = HitFinder.Succeeded() ? HitFinder.Object : nullptr;

	// Avtomat o'ng qo'lda; burchak va siljish animatsiya pozasidan hisoblangan (o'ng qo'ldan chap qo'lga qarab).
	Rifle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rifle"));
	Rifle->SetupAttachment(GetMesh(), TEXT("hand_r"));
	Rifle->SetRelativeLocation(FVector(-0.06f, 2.84f, -3.5f));
	Rifle->SetRelativeRotation(FRotator(-1.94f, 155.92f, 19.47f));
	Rifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (GuardRifleMesh.Succeeded() && bHasManny)
	{
		Rifle->SetStaticMesh(GuardRifleMesh.Object);
	}
	if (DeathAnimFinder.Succeeded())
	{
		DeathAnim = DeathAnimFinder.Object;
	}

	if (CylinderMesh.Succeeded())
	{
		Body->SetStaticMesh(CylinderMesh.Object);
	}
	if (SphereMesh.Succeeded())
	{
		Head->SetStaticMesh(SphereMesh.Object);
	}
	if (CubeMesh.Succeeded())
	{
		Visor->SetStaticMesh(CubeMesh.Object);
	}

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 240.f, 0.f);
	Move->MaxWalkSpeed = PatrolSpeed;
}

void ABurgutGuard::BeginPlay()
{
	Super::BeginPlay();

	if (Body)
	{
		BodyMaterial = Body->CreateAndSetMaterialInstanceDynamic(0);
	}

	// Animatsiyalar joyida o'ynaladi (aks holda tana kapsuladan oldinga yurib ketadi).
	for (UAnimSequence* Seq : { IdleAnim.Get(), WalkAnim.Get(), JogAnim.Get(), HitAnim.Get() })
	{
		if (Seq)
		{
			Seq->bForceRootLock = true;
		}
	}

	// Forma rangi: to'q zaytun (qorda ham, tunda ham ko'zga tashlanmaydigan).
	if (GetMesh()->GetSkeletalMeshAsset())
	{
		for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i)
		{
			if (UMaterialInstanceDynamic* Mat = GetMesh()->CreateAndSetMaterialInstanceDynamic(i))
			{
				Mat->SetVectorParameterValue(TEXT("Paint Tint"), FLinearColor(0.06f, 0.07f, 0.05f));
				// Yaltiroq plastik emas, xira mato kabi ko'rinsin.
				Mat->SetScalarParameterValue(TEXT("MetalPaintMetallic"), 0.f);
				Mat->SetScalarParameterValue(TEXT("MetalPaintRoughness"), 0.9f);
			}
		}
	}

	TActorIterator<ABurgutGreybox> FoundBase(GetWorld());
	if (FoundBase)
	{
		Base = *FoundBase;
	}
	if (Flashlight)
	{
		Flashlight->SetVisibility(Base.IsValid() && Base->IsNight());
	}

	// Soqchilar bir vaqtda o'q uzmasligi uchun.
	ShootCooldown = FMath::FRandRange(0.6f, 1.4f);
	AvoidSide = FMath::RandBool() ? 1.f : -1.f;
	UpdateColor();
}

void ABurgutGuard::SetPatrolPoints(const TArray<FVector>& Points)
{
	PatrolPoints = Points;
	PatrolIndex = 0;
	WaitTimer = FMath::FRandRange(0.f, WaitAtPoint);
}

void ABurgutGuard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (State == EBurgutGuardState::Dead)
	{
		SyncActorToRagdoll();
		return;
	}

	if (TaggedTime > 0.f)
	{
		TaggedTime -= DeltaSeconds;
	}

	UpdateAwareness(DeltaSeconds);
	UpdateBehavior(DeltaSeconds);
	UpdateLocomotionAnim(DeltaSeconds);
	UpdateColor();

	// Qadam tovushi: o'yinchi soqchini ko'rmasdan oldin eshitishi mumkin.
	const float Speed = GetVelocity().Size2D();
	if (Speed > 50.f && GetCharacterMovement()->IsMovingOnGround())
	{
		StepDistance += Speed * DeltaSeconds;
		if (StepDistance > 80.f)
		{
			StepDistance = 0.f;
			FBurgutSound::Play(this, EBurgutSfx::Footstep, GetActorLocation(), State == EBurgutGuardState::Alert ? 1.f : 0.7f);
		}
	}
}

// ---------------- Sezgilar ----------------

bool ABurgutGuard::CanSee(const AActor* Target, float& OutDistance) const
{
	if (!Target)
	{
		return false;
	}

	const FVector Eye = GetActorLocation() + FVector(0.f, 0.f, BaseEyeHeight);
	const FVector TargetPoint = Target->GetActorLocation();
	const FVector ToTarget = TargetPoint - Eye;
	OutDistance = ToTarget.Size();

	float Range = SightRange * FBurgutSettings::GuardSightMultiplier();
	const ABurgutCharacter* Hero = Cast<ABurgutCharacter>(Target);
	if (Hero && !Hero->IsLit())
	{
		Range = DarkSightRange * FBurgutSettings::GuardSightMultiplier();   // qorong'ida faqat yaqindan ko'radi
	}
	else if (!Hero && Base.IsValid() && Base->IsNight() && !Base->IsPointLit(TargetPoint, Target))
	{
		Range = DarkSightRange * 1.5f;   // qorong'ida yotgan jasad ham kam ko'rinadi
	}
	if (Hero && Hero->bIsCrouched)
	{
		Range *= 0.6f;   // cho'kkan odam kamroq ko'rinadi
	}
	if (State == EBurgutGuardState::Alert)
	{
		Range *= 1.5f;   // trevogada diqqat bilan qidiradi
	}
	if (OutDistance > Range)
	{
		return false;
	}

	// Juda yaqin bo'lsa, orqasida ham sezadi.
	if (OutDistance > 200.f)
	{
		const float CosAngle = FVector::DotProduct(GetActorForwardVector(), ToTarget.GetSafeNormal());
		if (CosAngle < FMath::Cos(FMath::DegreesToRadians(SightHalfAngle)))
		{
			return false;
		}
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardSight), false, this);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Eye, TargetPoint, ECC_Visibility, Params);
	return !bBlocked || Hit.GetActor() == Target;
}

void ABurgutGuard::UpdateAwareness(float DeltaSeconds)
{
	bSeesPlayer = false;

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const ABurgutCharacter* Hero = Cast<ABurgutCharacter>(Player);
	const bool bPlayerAlive = Player && !(Hero && Hero->IsDead());

	if (bPlayerAlive)
	{
		float Distance = 0.f;
		if (CanSee(Player, Distance))
		{
			bSeesPlayer = true;
			LastSeenDistance = Distance;
			LastKnownLocation = Player->GetActorLocation();
			TimeSinceSeen = 0.f;

			const float Closeness = 1.f - FMath::Clamp(Distance / SightRange, 0.f, 1.f);
			float Rate = FMath::Lerp(0.3f, 2.5f, Closeness);
			if (Hero && Hero->bIsCrouched)
			{
				Rate *= 0.5f;
			}
			if (Distance < 250.f)
			{
				Rate = 10.f;
			}
			Suspicion = FMath::Min(1.f, Suspicion + Rate * DeltaSeconds);
		}

		// Qadam tovushi.
		if (Hero)
		{
			const float NoiseRadius = Hero->GetFootstepNoiseRadius() * (Base.IsValid() ? Base->GetNoiseMultiplier() : 1.f);
			if (NoiseRadius > 0.f && FVector::Dist(Hero->GetActorLocation(), GetActorLocation()) < NoiseRadius)
			{
				HearNoise(Hero->GetActorLocation(), false);
			}
		}
	}

	// Dron: g'uvillashini 15 m dan eshitadi, ko'rsa - otib tushiradi.
	TActorIterator<ABurgutDrone> Drone(GetWorld());
	if (Drone)
	{
		const float DroneDistance = FVector::Dist(Drone->GetActorLocation(), GetActorLocation());
		if (DroneDistance < 1500.f)
		{
			HearNoise(Drone->GetActorLocation(), false);
		}

		float SeeDistance = 0.f;
		if (DroneDistance < 2500.f && CanSee(*Drone, SeeDistance))
		{
			FaceTowards(Drone->GetActorLocation(), 1.f);
			FBurgutSound::Play(this, EBurgutSfx::RifleShot, GetActorLocation(), 0.9f);
			LastKnownLocation = Drone->GetActorLocation();
			Suspicion = FMath::Max(Suspicion, 0.75f);
			if (State == EBurgutGuardState::Patrol)
			{
				State = EBurgutGuardState::Suspicious;
			}
			Drone->ShotDown();
		}
	}

	// Sherigining jasadini ko'rsa - trevoga.
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		ABurgutGuard* Other = *It;
		if (Other != this && Other->State == EBurgutGuardState::Dead && !Other->bBodyDiscovered)
		{
			float Distance = 0.f;
			if (CanSee(Other, Distance))
			{
				Other->bBodyDiscovered = true;
				LastKnownLocation = Other->GetActorLocation();
				BecomeAlert(true);
			}
		}
	}

	if (!bSeesPlayer)
	{
		TimeSinceSeen += DeltaSeconds;
		if (State != EBurgutGuardState::Alert)
		{
			Suspicion = FMath::Max(0.f, Suspicion - 0.1f * DeltaSeconds);
		}
	}

	// Holat o'zgarishlari.
	if (State != EBurgutGuardState::Alert && Suspicion >= 1.f)
	{
		BecomeAlert(true);
	}
	else if (State == EBurgutGuardState::Patrol && Suspicion >= 0.3f)
	{
		State = EBurgutGuardState::Suspicious;
	}
	else if (State == EBurgutGuardState::Suspicious && Suspicion < 0.05f)
	{
		State = EBurgutGuardState::Patrol;
	}
	else if (State == EBurgutGuardState::Alert && TimeSinceSeen > 20.f)
	{
		// Uzoq vaqt topolmasa, tinchlanadi, lekin shubhada qoladi.
		State = EBurgutGuardState::Suspicious;
		Suspicion = 0.6f;
	}
}

void ABurgutGuard::HearNoise(const FVector& Location, bool bGunshot)
{
	if (State == EBurgutGuardState::Dead)
	{
		return;
	}

	LastKnownLocation = Location;

	if (bGunshot)
	{
		if (State != EBurgutGuardState::Alert)
		{
			BecomeAlert(false);
		}
		TimeSinceSeen = FMath::Min(TimeSinceSeen, 5.f);
	}
	else if (State != EBurgutGuardState::Alert)
	{
		Suspicion = FMath::Max(Suspicion, 0.45f);
	}
}

void ABurgutGuard::ReportNoise(UWorld* World, const FVector& Location, float Radius, bool bGunshot, AActor* Instigator)
{
	if (!World)
	{
		return;
	}

	for (TActorIterator<ABurgutGuard> It(World); It; ++It)
	{
		ABurgutGuard* Guard = *It;
		if (Guard != Instigator && FVector::Dist(Guard->GetActorLocation(), Location) <= Radius)
		{
			Guard->HearNoise(Location, bGunshot);
		}
	}
}

void ABurgutGuard::SetStationary(float ScanYawDeg, float ScanHalfAngleDeg)
{
	bStationary = true;
	ScanYaw = ScanYawDeg;
	ScanHalfAngle = ScanHalfAngleDeg;
	ScanTime = FMath::FRandRange(0.f, 10.f);
	SetActorRotation(FRotator(0.f, ScanYawDeg, 0.f));
}

void ABurgutGuard::AlertTo(const FVector& Location)
{
	if (State == EBurgutGuardState::Dead)
	{
		return;
	}
	LastKnownLocation = Location;
	BecomeAlert(false);
	TimeSinceSeen = FMath::Min(TimeSinceSeen, 5.f);
}

void ABurgutGuard::Investigate(const FVector& Location)
{
	if (State == EBurgutGuardState::Dead || State == EBurgutGuardState::Alert)
	{
		return;
	}
	LastKnownLocation = Location;
	Suspicion = FMath::Max(Suspicion, 0.7f);
	State = EBurgutGuardState::Suspicious;
}

bool ABurgutGuard::IsPointInFlashlight(const FVector& WorldPos, const AActor* IgnoreActor) const
{
	if (State == EBurgutGuardState::Dead || !Flashlight || !Flashlight->IsVisible())
	{
		return false;
	}

	const FVector LightPos = Flashlight->GetComponentLocation();
	const FVector ToPoint = WorldPos - LightPos;
	const float Distance = ToPoint.Size();
	if (Distance < 1.f || Distance > Flashlight->AttenuationRadius)
	{
		return false;
	}
	if (FVector::DotProduct(Flashlight->GetForwardVector(), ToPoint / Distance) < FMath::Cos(FMath::DegreesToRadians(Flashlight->OuterConeAngle)))
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardFlashlight), false, this);
	if (IgnoreActor)
	{
		Params.AddIgnoredActor(IgnoreActor);
	}
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, LightPos, WorldPos, ECC_Visibility, Params);
}

void ABurgutGuard::BecomeAlert(bool bUseRadio)
{
	if (State == EBurgutGuardState::Dead)
	{
		return;
	}

	const bool bWasAlert = State == EBurgutGuardState::Alert;
	State = EBurgutGuardState::Alert;
	Suspicion = 1.f;
	if (!bSeesPlayer)
	{
		TimeSinceSeen = FMath::Min(TimeSinceSeen, 5.f);
	}

	// Ratsiya: yaqindagi sheriklar ham trevogaga o'tadi.
	if (bUseRadio && !bWasAlert)
	{
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			ABurgutGuard* Other = *It;
			if (Other != this && Other->State != EBurgutGuardState::Dead && Other->State != EBurgutGuardState::Alert
				&& FVector::Dist(Other->GetActorLocation(), GetActorLocation()) <= RadioRange)
			{
				Other->LastKnownLocation = LastKnownLocation;
				Other->BecomeAlert(false);
			}
		}
	}
}

// ---------------- Xatti-harakat ----------------

void ABurgutGuard::UpdateBehavior(float DeltaSeconds)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();

	switch (State)
	{
	case EBurgutGuardState::Patrol:
		Move->MaxWalkSpeed = PatrolSpeed;
		if (bStationary)
		{
			ScanArea(DeltaSeconds);
		}
		else
		{
			FollowPatrol(DeltaSeconds);
		}
		break;

	case EBurgutGuardState::Suspicious:
		Move->MaxWalkSpeed = PatrolSpeed * 0.8f;
		if (Suspicion > 0.6f && !bSeesPlayer && !bStationary)
		{
			// Nima bo'lganini tekshirgani boradi.
			if (MoveTowards(LastKnownLocation))
			{
				FaceTowards(GetActorLocation() + GetActorRightVector() * 100.f, DeltaSeconds * 0.3f);
			}
		}
		else
		{
			FaceTowards(LastKnownLocation, DeltaSeconds);
		}
		break;

	case EBurgutGuardState::Alert:
		Move->MaxWalkSpeed = AlertSpeed;
		if (bSeesPlayer)
		{
			FaceTowards(LastKnownLocation, DeltaSeconds);
			if (LastSeenDistance > 1500.f)
			{
				MoveTowards(LastKnownLocation);
			}

			ShootCooldown -= DeltaSeconds;
			if (ShootCooldown <= 0.f)
			{
				ShootAtPlayer();
				ShootCooldown = FMath::FRandRange(0.5f, 1.1f);
			}
		}
		else if (bStationary)
		{
			FaceTowards(LastKnownLocation, DeltaSeconds);
		}
		else if (MoveTowards(LastKnownLocation))
		{
			// Oxirgi ko'rgan joyiga yetdi - atrofga qaraydi.
			LookAroundYaw += 70.f * DeltaSeconds;
			FRotator Rot = GetActorRotation();
			Rot.Yaw += 70.f * DeltaSeconds;
			SetActorRotation(Rot);
		}
		break;

	default:
		break;
	}
}

bool ABurgutGuard::MoveTowards(const FVector& Target)
{
	FVector ToTarget = Target - GetActorLocation();
	ToTarget.Z = 0.f;
	if (bStationary || ToTarget.SizeSquared() < FMath::Square(120.f))
	{
		return true;
	}

	UWorld* World = GetWorld();
	const float Dt = World->GetDeltaSeconds();

	// Maqsad o'zgargan bo'lsa yoki 1 soniya o'tgan bo'lsa - yo'lni qayta quramiz.
	if (FVector::DistSquared2D(Target, PathTarget) > FMath::Square(200.f) || World->GetTimeSeconds() - LastPathTime > 1.0)
	{
		RebuildPath(Target);
	}

	// Yo'lning navbatdagi nuqtasi.
	FVector Next = Target;
	while (PathPoints.IsValidIndex(PathIndex))
	{
		if (FVector::Dist2D(GetActorLocation(), PathPoints[PathIndex]) < 90.f)
		{
			++PathIndex;
			continue;
		}
		Next = PathPoints[PathIndex];
		break;
	}

	FVector Dir = Next - GetActorLocation();
	Dir.Z = 0.f;
	Dir = Dir.GetSafeNormal();
	Dir = AvoidObstacles(Dir);

	// Tiqilib qolsa - biroz yon tomonga yuradi.
	if (GetVelocity().Size2D() < 20.f)
	{
		StuckTimer += Dt;
	}
	else
	{
		StuckTimer = 0.f;
	}
	if (StuckTimer > 1.f)
	{
		StuckTimer = 0.f;
		SidestepTimer = 0.8f;
		AvoidSide = -AvoidSide;
		PathTarget = FVector(1.0e9f);
	}
	if (SidestepTimer > 0.f)
	{
		SidestepTimer -= Dt;
		Dir = FVector::CrossProduct(FVector::UpVector, Dir) * AvoidSide;
	}

	AddMovementInput(Dir, 1.f);
	return false;
}

void ABurgutGuard::RebuildPath(const FVector& Target)
{
	UWorld* World = GetWorld();
	PathPoints.Reset();
	PathIndex = 0;
	PathTarget = Target;
	LastPathTime = World->GetTimeSeconds();

	// Darajada NavMesh bo'lsagina yo'l qidiramiz (bo'lmasa ogohlantirishlar bilan to'lib ketmasin).
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys || !NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))
	{
		return;
	}

	if (UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, GetActorLocation(), Target, this))
	{
		if (Path->IsValid() && Path->PathPoints.Num() > 1)
		{
			PathPoints = Path->PathPoints;
			PathIndex = 1;
		}
	}
}

FVector ABurgutGuard::AvoidObstacles(const FVector& Dir) const
{
	UWorld* World = GetWorld();
	const FVector Start = GetActorLocation() - FVector(0.f, 0.f, 40.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardAvoid), false, this);

	auto IsFree = [&](const FVector& D)
	{
		FHitResult Hit;
		return !World->LineTraceSingleByChannel(Hit, Start, Start + D * 130.f, ECC_Visibility, Params);
	};

	if (IsFree(Dir))
	{
		return Dir;
	}

	const float Angles[] = { 35.f, 70.f, 110.f };
	for (const float Angle : Angles)
	{
		const FVector First = Dir.RotateAngleAxis(Angle * AvoidSide, FVector::UpVector);
		if (IsFree(First))
		{
			return First;
		}
		const FVector Second = Dir.RotateAngleAxis(-Angle * AvoidSide, FVector::UpVector);
		if (IsFree(Second))
		{
			return Second;
		}
	}
	return Dir;
}

void ABurgutGuard::ScanArea(float DeltaSeconds)
{
	ScanTime += DeltaSeconds;
	const float Yaw = ScanYaw + ScanHalfAngle * FMath::Sin(ScanTime * 0.4f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Yaw, 0.f), DeltaSeconds, 3.f));
}

void ABurgutGuard::FaceTowards(const FVector& Target, float DeltaSeconds)
{
	FVector ToTarget = Target - GetActorLocation();
	ToTarget.Z = 0.f;
	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	const FRotator Desired(0.f, ToTarget.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Desired, DeltaSeconds, 6.f));
}

void ABurgutGuard::FollowPatrol(float DeltaSeconds)
{
	if (PatrolPoints.Num() == 0)
	{
		return;
	}

	if (WaitTimer > 0.f)
	{
		WaitTimer -= DeltaSeconds;
		return;
	}

	if (MoveTowards(PatrolPoints[PatrolIndex]))
	{
		PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();
		WaitTimer = WaitAtPoint;
	}
}

void ABurgutGuard::ShootAtPlayer()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}

	const FVector Eye = GetActorLocation() + FVector(0.f, 0.f, BaseEyeHeight - 10.f);
	const FVector Target = Player->GetActorLocation();

	// Tegish ehtimoli: masofa, o'yinchi cho'kkani va yugurayotgani hisobga olinadi.
	float HitChance = FMath::Clamp(0.75f - LastSeenDistance / 4000.f, 0.12f, 0.75f);
	if (const ABurgutCharacter* Hero = Cast<ABurgutCharacter>(Player))
	{
		if (Hero->bIsCrouched)
		{
			HitChance *= 0.7f;
		}
		if (Hero->IsSprinting())
		{
			HitChance *= 0.6f;
		}
	}

	const bool bHit = FMath::FRand() < HitChance;
	const FVector Aim = bHit ? Target : Target + FMath::VRand() * 160.f;
	DrawDebugLine(GetWorld(), Eye + GetActorForwardVector() * 50.f, Aim, FColor(255, 60, 40), false, 0.06f, 0, 0.6f);

	FBurgutSound::Play(this, EBurgutSfx::RifleShot, GetActorLocation(), 0.9f);

	if (bHit)
	{
		UGameplayStatics::ApplyDamage(Player, ShotDamage * FBurgutSettings::GuardDamageMultiplier(), GetController(), this, UDamageType::StaticClass());
	}

	// O'q ovozi boshqa soqchilarga ham eshitiladi.
	ReportNoise(GetWorld(), GetActorLocation(), 6000.f, true, this);
}

// ---------------- Jarohat va o'lim ----------------

float ABurgutGuard::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (State == EBurgutGuardState::Dead)
	{
		return 0.f;
	}

	float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	if (DamageCauser)
	{
		LastHitDirection = GetActorLocation() - DamageCauser->GetActorLocation();
		LastHitDirection.Z = 0.f;
	}

	// Boshga tekkan o'q - 4 barobar.
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointEvent = static_cast<const FPointDamageEvent&>(DamageEvent);
		const float HeadZ = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 30.f;
		if (PointEvent.HitInfo.ImpactPoint.Z > HeadZ)
		{
			Actual *= 4.f;
		}
	}

	Health -= Actual;

	if (Health <= 0.f)
	{
		Die();
	}
	else
	{
		if (DamageCauser)
		{
			LastKnownLocation = DamageCauser->GetActorLocation();
		}
		BecomeAlert(true);
		if (HitAnim && GetMesh()->GetSkeletalMeshAsset())
		{
			GetMesh()->PlayAnimation(HitAnim, false);
			LoopAnim = nullptr;
			HitReactTime = HitAnim->GetPlayLength();
		}
	}

	return Actual;
}

void ABurgutGuard::SilentTakedown()
{
	if (State != EBurgutGuardState::Dead)
	{
		if (UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
		{
			++Mission->Stats.SilentKills;
		}
		Health = 0.f;
		Die();
	}
}

void ABurgutGuard::RestoreAsDead(const FVector& Location, const FRotator& Rotation, bool bWasLooted)
{
	SetActorLocationAndRotation(Location, FRotator(0.f, Rotation.Yaw, 0.f));
	EnterDeadState(true);
	bLooted = bWasLooted;
}

void ABurgutGuard::Die()
{
	if (State == EBurgutGuardState::Dead)
	{
		return;
	}

	if (UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
	{
		++Mission->Stats.Kills;
	}

	EnterDeadState(false);

	// Manny bo'lmasa (vaqtinchalik silindr) - shunchaki yotqizamiz.
	if (!DeathAnim || !GetMesh()->GetSkeletalMeshAsset())
	{
		FRotator Rot = GetActorRotation();
		Rot.Pitch = -85.f;
		SetActorLocationAndRotation(GetActorLocation() - FVector(0.f, 0.f, 65.f), Rot);
	}
}

void ABurgutGuard::EnterDeadState(bool bInstant)
{
	State = EBurgutGuardState::Dead;
	Suspicion = 0.f;
	Health = 0.f;

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (Flashlight)
	{
		Flashlight->SetVisibility(false);
	}

	// Avval yiqilish animatsiyasi boshlanadi (tizzalari bukiladi), keyin tana fizikaga o'tib yerga yiqiladi.
	// Template'dagi o'lim animatsiyalari tanani yerga yotqizmaydi, shuning uchun oxirini fizika bajaradi.
	if (GetMesh()->GetSkeletalMeshAsset())
	{
		if (DeathAnim && !bInstant)
		{
			GetMesh()->PlayAnimation(DeathAnim, false);
			GetMesh()->SetPlayRate(1.f);
			GetWorldTimerManager().SetTimer(RagdollTimerHandle, this, &ABurgutGuard::StartRagdoll, 0.35f, false);
		}
		else
		{
			StartRagdoll();
		}
	}

	UpdateColor();
	DetachFromControllerPendingDestroy();
}

void ABurgutGuard::StartRagdoll()
{
	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (bRagdoll || !SkelMesh || !SkelMesh->GetSkeletalMeshAsset())
	{
		return;
	}
	if (!SkelMesh->GetPhysicsAsset())
	{
		if (UPhysicsAsset* PA = LoadObject<UPhysicsAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin")))
		{
			SkelMesh->SetPhysicsAsset(PA);
		}
	}
	if (!SkelMesh->GetPhysicsAsset())
	{
		return;   // fizika yo'q - animatsiyaning oxirgi holatida qoladi
	}

	bRagdoll = true;
	// Tana kapsuladan ajratiladi: aks holda aktyor tana orqasidan siljiganda tanani ham o'zi bilan
	// tepaga sudrab, har kadrda yuqoriga ko'tarib yuborardi (shar kabi uchib ketish).
	SkelMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	SkelMesh->SetCollisionProfileName(TEXT("Ragdoll"));
	SkelMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SkelMesh->SetAllBodiesSimulatePhysics(true);
	SkelMesh->SetSimulatePhysics(true);
	SkelMesh->WakeAllRigidBodies();
	SkelMesh->bBlendPhysics = true;

	// O'q kelgan tomondan yengil turtki - tana o'sha tomonga yiqiladi.
	if (!LastHitDirection.IsNearlyZero())
	{
		SkelMesh->AddImpulse(LastHitDirection.GetSafeNormal() * 1500.f, TEXT("spine_03"), false);
	}
}

void ABurgutGuard::SyncActorToRagdoll()
{
	if (!bRagdoll)
	{
		return;
	}
	// Aktyor (tintish, sudrash, boshqa soqchilar ko'rishi uchun) tana qayerda bo'lsa, o'sha yerda tursin.
	const FVector Pelvis = GetMesh()->GetBoneLocation(TEXT("pelvis"));
	FVector NewLoc(Pelvis.X, Pelvis.Y, Pelvis.Z + 70.f);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutBodyGround), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Pelvis + FVector(0.f, 0.f, 50.f), Pelvis - FVector(0.f, 0.f, 300.f), ECC_WorldStatic, Params))
	{
		NewLoc.Z = Hit.ImpactPoint.Z + 92.f;
	}
	SetActorLocation(NewLoc, false, nullptr, ETeleportType::TeleportPhysics);
}

void ABurgutGuard::DragTowards(const FVector& Target)
{
	if (!bRagdoll)
	{
		SetActorLocation(Target);
		return;
	}
	// Yelkasidan tortiladi, oyoqlari yerda sudraladi.
	const FVector Upper = GetMesh()->GetBoneLocation(TEXT("spine_05"));
	FVector Vel = (Target - Upper) * 6.f;
	Vel = Vel.GetClampedToMaxSize(450.f);
	GetMesh()->SetPhysicsLinearVelocity(Vel, false, TEXT("spine_05"));
	GetMesh()->WakeAllRigidBodies();
}

void ABurgutGuard::UpdateLocomotionAnim(float DeltaSeconds)
{
	if (!GetMesh()->GetSkeletalMeshAsset())
	{
		return;
	}
	if (HitReactTime > 0.f)
	{
		HitReactTime -= DeltaSeconds;
		return;
	}

	// Tezlikka qarab: turish (nishonga olgan holda), yurish yoki yugurish.
	// Oyoq sirpanmasligi uchun tezlik animatsiyadagi tabiiy tezlikka bo'linadi (yurish 304, yugurish 622 sm/s).
	const float Speed = GetVelocity().Size2D();
	UAnimSequence* Wanted = IdleAnim;
	float Rate = 1.f;
	if (Speed > 260.f && JogAnim)
	{
		Wanted = JogAnim;
		Rate = FMath::Clamp(Speed / 622.f, 0.55f, 1.3f);
	}
	else if (Speed > 15.f && WalkAnim)
	{
		Wanted = WalkAnim;
		Rate = FMath::Clamp(Speed / 304.f, 0.45f, 1.3f);
	}
	if (!Wanted)
	{
		return;
	}
	if (Wanted != LoopAnim)
	{
		LoopAnim = Wanted;
		GetMesh()->PlayAnimation(Wanted, true);
	}
	GetMesh()->SetPlayRate(Rate);

	// Tashxis: tana tik turibdimi (bosh tos suyagidan qancha baland) - har 5 soniyada log'ga.
	PoseLogTimer -= DeltaSeconds;
	if (PoseLogTimer <= 0.f)
	{
		PoseLogTimer = 5.f;
		const FVector Pelvis = GetMesh()->GetBoneLocation(TEXT("pelvis"));
		const FVector HeadLoc = GetMesh()->GetBoneLocation(TEXT("head"));
		UE_LOG(LogTemp, Display, TEXT("BURGUT_POSE %s state=%d anim=%s speed=%.0f headAbovePelvis=%.0f horiz=%.0f lod=%d"),
			*GetName(), (int32)State, *GetNameSafe(LoopAnim), Speed, HeadLoc.Z - Pelvis.Z, FVector::Dist2D(HeadLoc, Pelvis),
			GetMesh()->GetPredictedLODLevel());
	}
}

void ABurgutGuard::UpdateColor()
{
	if (!BodyMaterial || ShownState == State)
	{
		return;
	}
	ShownState = State;

	FLinearColor Color(0.25f, 0.35f, 0.25f);          // patrul: harbiy yashil
	if (State == EBurgutGuardState::Suspicious)
	{
		Color = FLinearColor(0.9f, 0.7f, 0.1f);        // shubha: sariq
	}
	else if (State == EBurgutGuardState::Alert)
	{
		Color = FLinearColor(0.8f, 0.1f, 0.1f);        // trevoga: qizil
	}
	else if (State == EBurgutGuardState::Dead)
	{
		Color = FLinearColor(0.15f, 0.15f, 0.15f);     // o'lik: kulrang
	}

	BodyMaterial->SetVectorParameterValue(TEXT("Color"), Color);
}
