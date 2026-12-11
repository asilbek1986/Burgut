#include "BurgutGuard.h"
#include "Components/BoxComponent.h"

#include "AIController.h"
#include "BurgutCharacter.h"
#include "BurgutDrone.h"
#include "BurgutGreybox.h"
#include "BurgutMissionState.h"
#include "BurgutSettings.h"
#include "BurgutSound.h"
#include "BurgutTeamSubsystem.h"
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
	Flashlight->SetRelativeLocation(FVector(40.f, 15.f, 45.f));   // tanadan oldinda - o'z qo'li soya tashlamasin
	Flashlight->SetRelativeRotation(FRotator(-8.f, 0.f, 0.f));
	Flashlight->SetIntensityUnits(ELightUnits::Candelas);
	Flashlight->SetIntensity(300.f);
	Flashlight->SetAttenuationRadius(1500.f);
	Flashlight->SetInnerConeAngle(12.f);
	Flashlight->SetOuterConeAngle(22.f);
	// Soya tashlaydi: aks holda nur devor va tomdan o'tib, bino ichida ko'rinib qoladi.
	Flashlight->SetCastShadows(true);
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
	// Swat Guy qiyofasi: Manny animatsiyasini IK Retargeter orqali takrorlaydi.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> SwatMesh(TEXT("/Game/Burgut_Assets/Characters/SwatGuy/SK_SwatGuy.SK_SwatGuy"));
	// Animatsiya klassi (IK Rig plaginiga bog'liq) BeginPlay'da yuklanadi: konstruktor plaginlardan oldin ishlaydi.
	Outfit = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Outfit"));
	Outfit->SetupAttachment(GetMesh());
	Outfit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Outfit->SetVisibility(false);
	if (bHasManny && SwatMesh.Succeeded())
	{
		Outfit->SetSkeletalMesh(SwatMesh.Object);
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

bool ABurgutGuard::IsTeamMemberAlive() const
{
	return State != EBurgutGuardState::Dead;
}

void ABurgutGuard::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

void ABurgutGuard::BeginPlay()
{
	Super::BeginPlay();

	if (UBurgutTeamSubsystem* TeamSys = GetWorld()->GetSubsystem<UBurgutTeamSubsystem>())
	{
		TeamSys->RegisterMember(this);
	}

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

	// Swat Guy qiyofasi: Manny yashirin holda animatsiyani boshqaradi, Swat Guy IK Retargeter orqali uni takrorlaydi.
	if (Outfit && Outfit->GetSkeletalMeshAsset())
	{
		UClass* SwatAnimClass = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Burgut_Assets/Characters/SwatGuy/Retarget/ABP_SwatGuy_Retarget.ABP_SwatGuy_Retarget_C"));
		if (SwatAnimClass)
		{
			OutfitAnimClass = SwatAnimClass;
			Outfit->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			Outfit->SetAnimInstanceClass(SwatAnimClass);
			Outfit->SetVisibility(true);
			// Manny yashirin, lekin suyaklari har kadrda yangilanadi (Swat Guy undan poza oladi).
			GetMesh()->SetVisibility(false, false);
			GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			// Unumdorlik (11-dek): uzoqdagi soqchilar animatsiyasi kamroq yangilanadi (URO),
			// Swat Guy pozasini ko'chirish (runtime retarget) faqat u ekranda ko'ringanda ishlaydi.
			GetMesh()->bEnableUpdateRateOptimizations = true;
			Outfit->bEnableUpdateRateOptimizations = true;
			Outfit->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("BURGUT: ABP_SwatGuy_Retarget topilmadi - soqchi Manny ko'rinishida qoladi"));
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
	UpdateDeskWeapon();
	UpdateSeated();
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

	// Ko'rish faqat oldinga (ko'rish burchagi ichida). Orqadagi odamni ko'z bilan ko'rmaydi -
	// uni qadam tovushi va juda yaqin turganda "sezish" orqali bilishi mumkin (UpdateAwareness).
	// Odam emas (dron, jasad) bo'lsa, 2 m ichida har tomonda payqaydi.
	if (Hero || OutDistance > 200.f)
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
	const bool bPlayerAlive = Player && !(Hero && Hero->IsDead()) && !UBurgutTeamSubsystem::bTestIgnoreHeroes;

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

		// Orqada juda yaqin tik turgan odamni sekin sezadi (nafas, kiyim shitirlashi) - taxminan 1 soniyada shubhalanib o'giriladi.
		// Cho'kib yaqinlashgan agentni sezmaydi: orqadan sezdirmay zararsizlantirish shu.
		if (!bSeesPlayer && Hero && !Hero->bIsCrouched && !UBurgutTeamSubsystem::bTestIgnoreHeroes && FVector::Dist(Hero->GetActorLocation(), GetActorLocation()) < 130.f)
		{
			LastKnownLocation = Hero->GetActorLocation();
			Suspicion = FMath::Min(0.9f, Suspicion + 0.5f * DeltaSeconds);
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

	// Sherigining jasadini ko'rsa - trevoga (sinov rejimida - yo'q).
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It && !UBurgutTeamSubsystem::bTestIgnoreHeroes; ++It)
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

	// Juft patrul: sherigi jim yo'qolsa (pichoq, ovozsiz o'q), ~6 soniyada sezadi va oxirgi joyiga borib tekshiradi.
	// Jasadni ko'rsa - yuqoridagi tekshiruv trevoga ko'taradi. 30 soniya qidirib topolmasa, qidirishni to'xtatadi.
	if (const ABurgutGuard* P = Partner.Get())
	{
		if (P->State == EBurgutGuardState::Dead && !P->bBodyDiscovered && State != EBurgutGuardState::Alert)
		{
			PartnerMissingTime += DeltaSeconds;
			if (PartnerMissingTime > 6.f && PartnerMissingTime < 36.f)
			{
				if (!bPartnerLossHandled)
				{
					bPartnerLossHandled = true;
					Investigate(P->GetActorLocation());
				}
				if (State == EBurgutGuardState::Suspicious)
				{
					LastKnownLocation = P->GetActorLocation();
					Suspicion = FMath::Max(Suspicion, 0.8f);
				}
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
	if (UBurgutTeamSubsystem::bTestIgnoreHeroes && State != EBurgutGuardState::Alert)
	{
		Suspicion = 0.f;   // sinov rejimi: shubha yig'ilmaydi
	}
	if (State != EBurgutGuardState::Alert && Suspicion >= 1.f)
	{
		BecomeAlert(true);
	}
	// Agentni o'z ko'zi bilan ko'rdi: ratsiyada xabar berishni boshlaydi (ReportDelay dan keyin baza biladi).
	if (bSeesPlayer && State == EBurgutGuardState::Alert && IntruderSpottedTime < 0.0)
	{
		IntruderSpottedTime = GetWorld()->GetTimeSeconds();
		UE_LOG(LogTemp, Display, TEXT("BURGUT_ALERT %s agentni KO'RDI - %.0f s da ratsiyada xabar beradi"), *GetName(), ReportDelay);
	}
	else if (State == EBurgutGuardState::Patrol && Suspicion >= 0.3f)
	{
		State = EBurgutGuardState::Suspicious;
	}
	else if (State == EBurgutGuardState::Suspicious && Suspicion < 0.05f)
	{
		State = EBurgutGuardState::Patrol;
	}
	else if (State == EBurgutGuardState::Alert && TimeSinceSeen > SearchDuration)
	{
		// Uzoq vaqt topolmasa, tinchlanadi, lekin shubhada qoladi.
		State = EBurgutGuardState::Suspicious;
		Suspicion = 0.6f;
	}
}

void ABurgutGuard::HearNoise(const FVector& Location, bool bGunshot)
{
	if (State == EBurgutGuardState::Dead || UBurgutTeamSubsystem::bTestIgnoreHeroes)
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

	// Yangi BurgutAI dushmanlari ham eshitsin. Soqchi otayotgan bo'lsa - u nishonga olgan joyni bildiradi.
	{
		FVector AILocation = Location;
		if (const ABurgutGuard* Shooter = Cast<ABurgutGuard>(Instigator))
		{
			if (!Shooter->GetLastKnownLocation().IsZero())
			{
				AILocation = Shooter->GetLastKnownLocation();
			}
		}
		UBurgutTeamSubsystem::ReportNoiseInWorld(World, AILocation, bGunshot ? EBurgutNoiseType::Gunshot : EBurgutNoiseType::Footstep, Instigator);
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
	if (!bWasAlert)
	{
		UE_LOG(LogTemp, Display, TEXT("BURGUT_ALERT %s trevogada (ko'ryapti=%d, ratsiya=%d)"), *GetName(), bSeesPlayer ? 1 : 0, bUseRadio ? 1 : 0);

	}
	State = EBurgutGuardState::Alert;
	BreakPhase = 0;   // dam olayotgan bo'lsa ham darhol chiqadi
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

	// O'yinchini yana ko'rsa yoki trevoga tugasa - qidiruv to'xtaydi.
	if (State != EBurgutGuardState::Alert || bSeesPlayer)
	{
		bSearching = false;
	}

	switch (State)
	{
	case EBurgutGuardState::Patrol:
		Move->MaxWalkSpeed = PatrolSpeed;
		if (bStationary)
		{
			ScanArea(DeltaSeconds);
		}
		else if (BreakPhase != 0)
		{
			UpdateBreak(DeltaSeconds);
		}
		else if (bFollower && Partner.IsValid() && Partner->State != EBurgutGuardState::Dead)
		{
			FollowPartner(DeltaSeconds);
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
		else
		{
			// Ko'zdan yo'qotdi - qidiradi.
			UpdateSearch(DeltaSeconds);
		}
		break;

	default:
		break;
	}
}

// ---------------- Qidiruv ----------------

void ABurgutGuard::UpdateSearch(float DeltaSeconds)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();

	// Yangi ma'lumot (birinchi marta yoki yangi shovqin/ratsiya xabari) - avval o'sha joyga yuguradi.
	if (!bSearching || FVector::Dist2D(SearchCenter, LastKnownLocation) > 300.f)
	{
		bSearching = true;
		SearchCenter = LastKnownLocation;
		SearchTarget = LastKnownLocation;
		SearchVisited.Reset();
		SearchPointsDone = 0;
		SearchPointTimer = 0.f;
		SearchLookTimer = 0.f;
	}

	// Oxirgi joygacha yuguradi, keyin ehtiyotkorlik bilan yurib qidiradi.
	Move->MaxWalkSpeed = SearchPointsDone == 0 ? AlertSpeed : AlertSpeed * 0.55f;

	// Nuqtaga yetib kelgan - to'xtab, chapga-o'ngga qaraydi.
	if (SearchLookTimer > 0.f)
	{
		SearchLookTimer -= DeltaSeconds;
		const float T = SearchLookTotal - SearchLookTimer;
		const float Yaw = SearchBaseYaw + 75.f * FMath::Sin(T * 1.8f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Yaw, 0.f), DeltaSeconds, 4.f));
		return;
	}

	SearchPointTimer += DeltaSeconds;
	if (MoveTowards(SearchTarget) || SearchPointTimer > 8.f)
	{
		SearchVisited.Add(SearchTarget);
		++SearchPointsDone;
		SearchLookTotal = FMath::FRandRange(2.f, 3.5f);
		SearchLookTimer = SearchLookTotal;
		SearchBaseYaw = GetActorRotation().Yaw;
		SearchPointTimer = 0.f;
		// Keyingi nuqtani hozir tanlaymiz - boshqa soqchilar uni "band" deb ko'radi.
		PickSearchPoint();
	}
}

void ABurgutGuard::PickSearchPoint()
{
	UWorld* World = GetWorld();
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const bool bHasNav = NavSys && NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);

	// Har tekshirilgan nuqtadan keyin qidiruv doirasi kengayadi.
	const float Radius = FMath::Min(600.f + SearchPointsDone * 300.f, SearchMaxRadius);
	const FVector EyeOffset(0.f, 0.f, 60.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardSearch), false, this);
	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Params.AddIgnoredActor(Player);
	}

	float BestScore = -1.0e9f;
	FVector Best = SearchCenter;

	for (int32 Try = 0; Try < 12; ++Try)
	{
		FVector Candidate;
		FNavLocation NavPoint;
		if (bHasNav && NavSys->GetRandomReachablePointInRadius(SearchCenter, Radius, NavPoint))
		{
			Candidate = NavPoint.Location;
		}
		else
		{
			const float Angle = FMath::FRandRange(0.f, 2.f * PI);
			const float Dist = FMath::FRandRange(300.f, Radius);
			Candidate = SearchCenter + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Dist;
			Candidate.Z = GetActorLocation().Z;
		}

		float Score = FMath::FRandRange(0.f, 0.5f);

		// Oxirgi joydan ko'rinmaydigan nuqta (burchak orqasi, bino ichi) - o'yinchi aynan shu yerga yashiringan bo'lishi mumkin.
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, SearchCenter + EyeOffset, Candidate + EyeOffset, ECC_Visibility, Params))
		{
			Score += 2.f;
		}

		// Boshqa soqchilar tekshirayotgan joydan uzoqroq - tarqalib qidirishadi.
		for (TActorIterator<ABurgutGuard> It(World); It; ++It)
		{
			const ABurgutGuard* Other = *It;
			if (Other == this || !Other->bSearching || Other->State != EBurgutGuardState::Alert)
			{
				continue;
			}
			const float D = FMath::Min(FVector::Dist2D(Other->SearchTarget, Candidate), FVector::Dist2D(Other->GetActorLocation(), Candidate));
			Score += D < 500.f ? -3.f : FMath::Min(D, 1500.f) / 1500.f;
		}

		// O'zi tekshirgan joyga qaytmaydi.
		for (const FVector& Seen : SearchVisited)
		{
			if (FVector::Dist2D(Seen, Candidate) < 400.f)
			{
				Score -= 2.f;
			}
		}

		// Juda uzoqqa ketmaydi.
		Score -= FVector::Dist2D(GetActorLocation(), Candidate) / 3000.f;

		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}

	SearchTarget = Best;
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

void ABurgutGuard::SetPartner(ABurgutGuard* Other, bool bAsFollower)
{
	Partner = Other;
	bFollower = bAsFollower && Other != nullptr;
	bPartnerLossHandled = false;
	PartnerMissingTime = 0.f;
}

void ABurgutGuard::FollowPartner(float DeltaSeconds)
{
	const ABurgutGuard* Leader = Partner.Get();
	if (!Leader)
	{
		return;
	}

	// Sherigidan 2.6 m orqada, 0.9 m o'ngda yuradi (juda yaqin bo'lsa, bittasini o'ldirish imkonsiz bo'lardi).
	const FVector Fwd = Leader->GetActorForwardVector();
	const FVector Slot = Leader->GetActorLocation() - Fwd * 260.f + Leader->GetActorRightVector() * 90.f;
	const float Dist = FVector::Dist2D(GetActorLocation(), Slot);

	// Orqada qolsa, yetib olish uchun tezlashadi.
	GetCharacterMovement()->MaxWalkSpeed = Dist > 400.f ? PatrolSpeed * 1.4f : PatrolSpeed;
	if (Dist > 150.f)
	{
		MoveTowards(Slot);
	}
	else
	{
		FaceTowards(GetActorLocation() + Fwd * 300.f, DeltaSeconds);
	}
}

void ABurgutGuard::GoOnBreak(const FVector& DoorPoint, const FVector& RestPoint, float RestSeconds)
{
	if (State != EBurgutGuardState::Patrol || bStationary || bFollower)
	{
		return;
	}
	BreakDoor = DoorPoint;
	BreakRest = RestPoint;
	BreakTimer = RestSeconds;
	BreakPhase = 1;
}

void ABurgutGuard::UpdateBreak(float DeltaSeconds)
{
	switch (BreakPhase)
	{
	case 1:   // kazarma eshigiga boradi
		if (MoveTowards(BreakDoor))
		{
			BreakPhase = 2;
		}
		break;
	case 2:   // ichkariga kiradi
		if (MoveTowards(BreakRest))
		{
			BreakPhase = 3;
		}
		break;
	case 3:   // dam oladi (bu paytda uning yo'li qo'riqlanmaydi)
		FaceTowards(BreakDoor, DeltaSeconds);
		BreakTimer -= DeltaSeconds;
		if (BreakTimer <= 0.f)
		{
			BreakPhase = 4;
		}
		break;
	case 4:   // eshikdan chiqib, patrulga qaytadi
		if (MoveTowards(BreakDoor))
		{
			BreakPhase = 0;
			WaitTimer = 0.f;
		}
		break;
	default:
		BreakPhase = 0;
		break;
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
		if (!UBurgutTeamSubsystem::bTestIgnoreHeroes)
		{
			BecomeAlert(true);
		}
		if (HitAnim && GetMesh()->GetSkeletalMeshAsset())
		{
			GetMesh()->PlayAnimation(HitAnim, false);
			LoopAnim = nullptr;
			HitReactTime = HitAnim->GetPlayLength();
		}
	}

	return Actual;
}

bool ABurgutGuard::HasReportedIntruder() const
{
	return State != EBurgutGuardState::Dead && IntruderSpottedTime >= 0.0
		&& GetWorld() && GetWorld()->GetTimeSeconds() - IntruderSpottedTime >= ReportDelay;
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

	// Saqlangan o'yinda sherigi allaqachon o'lgan - tirik sherik uni qidirib yurmasin.
	if (ABurgutGuard* P = Partner.Get())
	{
		P->bPartnerLossHandled = true;
		P->PartnerMissingTime = 100.f;
	}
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

	// Norvegiya binolarining poli "murakkab" to'qnashuvli: u qahramonni ushlaydi, lekin fizika tanalarini ushlamaydi -
	// jasad poldan o'tib, yerga tushib ketardi (faqat qo'lqop, miltiq kabi mayda narsalar qolardi).
	// Shuning uchun tana ostiga ko'rinmas oddiy pol qo'yamiz (nur bilan haqiqiy pol sathi topiladi).
	{
		FHitResult FloorHit;
		FCollisionQueryParams FloorParams(SCENE_QUERY_STAT(RagdollFloor), true, this);
		const FVector From = GetActorLocation();
		if (GetWorld()->LineTraceSingleByChannel(FloorHit, From, From - FVector(0.f, 0.f, 400.f), ECC_Visibility, FloorParams))
		{
			UBoxComponent* Floor = NewObject<UBoxComponent>(this, TEXT("RagdollFloor"));
			Floor->SetBoxExtent(FVector(160.f, 160.f, 4.f));
			Floor->SetWorldLocation(FloorHit.ImpactPoint - FVector(0.f, 0.f, 4.f));
			Floor->SetCollisionProfileName(TEXT("BlockAll"));
			Floor->SetHiddenInGame(true);
			Floor->RegisterComponent();
		}
	}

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

void ABurgutGuard::SetDeskWeapon(const FVector& WorldLocation, const FRotator& WorldRotation)
{
	if (!Rifle || !Rifle->GetStaticMesh())
	{
		return;
	}
	if (!DeskRifle)
	{
		DeskRifle = NewObject<UStaticMeshComponent>(this, TEXT("DeskRifle"));
		DeskRifle->SetStaticMesh(Rifle->GetStaticMesh());
		DeskRifle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DeskRifle->SetUsingAbsoluteLocation(true);
		DeskRifle->SetUsingAbsoluteRotation(true);
		DeskRifle->SetupAttachment(GetRootComponent());
		DeskRifle->RegisterComponent();
	}
	DeskRifle->SetWorldLocationAndRotation(WorldLocation, WorldRotation);
	UpdateDeskWeapon();
}

void ABurgutGuard::UpdateDeskWeapon()
{
	if (!DeskRifle)
	{
		return;
	}
	// Trevogada (yoki o'lganda - jasad yonida miltiq bo'lmaydi) miltiq qo'lda, aks holda stolda.
	const bool bArmed = State == EBurgutGuardState::Alert;
	if (Rifle && Rifle->IsVisible() != bArmed)
	{
		Rifle->SetVisibility(bArmed);
	}
	if (DeskRifle->IsVisible() == bArmed)
	{
		DeskRifle->SetVisibility(!bArmed);
	}
}

void ABurgutGuard::SetSeated(bool bInSeated)
{
	bSeatedOperator = bInSeated;
	if (bInSeated && !SeatedAnim)
	{
		SeatedAnim = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Burgut_Assets/Characters/SwatGuy/Animations/A_typing.A_typing"));
		UE_LOG(LogTemp, Display, TEXT("BURGUT_SEATED %s animatsiya=%s"), *GetName(), *GetNameSafe(SeatedAnim));
	}
	UpdateSeated();
}

void ABurgutGuard::UpdateSeated()
{
	// O'tiradi: tinch yoki shubhalangan paytda (kreslo aylanib, tovush tomonga qaraydi). Trevoga yoki o'lim - turadi.
	const bool bWant = bSeatedOperator && SeatedAnim && Outfit && Outfit->GetSkeletalMeshAsset()
		&& State != EBurgutGuardState::Alert && State != EBurgutGuardState::Dead;
	if (bWant == bSeatedNow)
	{
		return;
	}
	bSeatedNow = bWant;
	if (bWant)
	{
		Outfit->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Outfit->PlayAnimation(SeatedAnim, true);
		Outfit->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	}
	else if (OutfitAnimClass)
	{
		// Turib, Manny pozasini yana takrorlaydi (yurish, nishonga olish).
		Outfit->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Outfit->SetAnimInstanceClass(OutfitAnimClass);
		Outfit->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}
}
