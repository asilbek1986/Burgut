#include "BurgutRadar.h"

#include "BurgutGuard.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"

#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	template <typename T>
	T* FindRadarAsset(const TCHAR* Path)
	{
		ConstructorHelpers::FObjectFinder<T> Finder(Path);
		return Finder.Succeeded() ? Finder.Object : nullptr;
	}

	constexpr float MastSegmentCm = 951.f;   // SM_RadioTower_02 balandligi
}

ABurgutRadar::ABurgutRadar()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SphereMesh = FindRadarAsset<UStaticMesh>(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	CylinderMesh = FindRadarAsset<UStaticMesh>(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	CubeMesh = FindRadarAsset<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube.Cube"));
	MastMesh = FindRadarAsset<UStaticMesh>(TEXT("/Game/MOUT_Fabrication/Meshes/Communications/ATCandRadio/SM_RadioTower_02.SM_RadioTower_02"));
	TrailerMesh = FindRadarAsset<UStaticMesh>(TEXT("/Game/MOUT_Fabrication/Meshes/Communications/MobileRadar/SM_MobileRadar_01.SM_MobileRadar_01"));
	RadomeMat = FindRadarAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_Radome.M_Burgut_Radome"));
	ConcreteMat = FindRadarAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_Concrete.M_Burgut_Concrete"));
	MetalMat = FindRadarAsset<UMaterialInterface>(TEXT("/Game/Burgut/NorwayEnvironment/M_Norway_WeatheredZinc.M_Norway_WeatheredZinc"));
}

float ABurgutRadar::GroundZ(const FVector2D& LocalM) const
{
	// Natija aktorning mahalliy sm larida.
	const FVector World = GetActorTransform().TransformPosition(FVector(LocalM.X * 100.f, LocalM.Y * 100.f, 0.f));
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutRadarGround), false, this);
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, FVector(World.X, World.Y, 80000.f), FVector(World.X, World.Y, -20000.f), ECC_WorldStatic, Params))
	{
		return GetActorTransform().InverseTransformPosition(Hit.ImpactPoint).Z;
	}
	return 0.f;
}

UStaticMeshComponent* ABurgutRadar::AddMesh(UStaticMesh* Mesh, const FVector& LocCm, const FRotator& Rot, const FVector& Scale, UMaterialInterface* Mat, bool bCollide)
{
	if (!Mesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), TEXT("Radar_Part")));
	Comp->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Comp->SetStaticMesh(Mesh);
	Comp->SetupAttachment(RootComponent);
	Comp->SetRelativeLocation(LocCm);
	Comp->SetRelativeRotation(Rot);
	Comp->SetRelativeScale3D(Scale);
	if (Mat)
	{
		for (int32 i = 0; i < Comp->GetNumMaterials(); ++i)
		{
			Comp->SetMaterial(i, Mat);
		}
	}
	Comp->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Comp->RegisterComponent();
	return Comp;
}

UPointLightComponent* ABurgutRadar::AddLight(const FVector& LocCm, const FLinearColor& Color, float Candelas, float RadiusCm)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("Radar_Beacon")));
	Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(LocCm);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Candelas);
	Light->SetAttenuationRadius(RadiusCm);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	return Light;
}

void ABurgutRadar::AddFlood(const FVector& LocCm, const FRotator& Rot)
{
	USpotLightComponent* Spot = NewObject<USpotLightComponent>(this, MakeUniqueObjectName(this, USpotLightComponent::StaticClass(), TEXT("Radar_Flood")));
	Spot->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Spot->SetupAttachment(RootComponent);
	Spot->SetRelativeLocation(LocCm);
	Spot->SetRelativeRotation(Rot);
	Spot->SetIntensityUnits(ELightUnits::Candelas);
	Spot->SetIntensity(9000.f);
	Spot->SetAttenuationRadius(3500.f);
	Spot->SetInnerConeAngle(25.f);
	Spot->SetOuterConeAngle(40.f);
	Spot->SetLightColor(FLinearColor(1.f, 0.9f, 0.75f));
	Spot->SetCastShadows(false);
	Spot->RegisterComponent();
	FloodLights.Add(Spot);
}

FVector ABurgutRadar::GetPanelWorldLocation() const
{
	return GetActorTransform().TransformPosition(PanelLocalCm);
}

TArray<FVector> ABurgutRadar::GetPatrolRouteWorld() const
{
	// Gumbaz atrofida, machta, likopcha va tirkama orasidan o'tadigan yo'l (mahalliy metrlarda).
	// Eshik -X tomonda: patrul ham eshik chirog'i ostidan o'tadi.
	const FVector2D RouteM[] = {
		FVector2D(-15.f, -8.f), FVector2D(-15.f, 10.f), FVector2D(-4.f, 17.f), FVector2D(12.f, 14.f),
		FVector2D(14.f, 2.f), FVector2D(8.f, -15.f), FVector2D(-6.f, -15.f)
	};
	TArray<FVector> Out;
	for (const FVector2D& P : RouteM)
	{
		Out.Add(GetActorTransform().TransformPosition(FVector(P.X * 100.f, P.Y * 100.f, 0.f)));
	}
	return Out;
}

bool ABurgutRadar::IsPointLit(const FVector& WorldPos, const AActor* IgnoreActor) const
{
	if (bDisabled || bDoorLightBroken || !DoorLight || !GetWorld())
	{
		return false;
	}
	const FVector LightPos = DoorLight->GetComponentLocation();
	if (FVector::Dist(LightPos, WorldPos) > DoorLight->AttenuationRadius * 0.55f)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutRadarLight), false, this);
	if (IgnoreActor)
	{
		Params.AddIgnoredActor(IgnoreActor);
	}
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, LightPos, WorldPos, ECC_Visibility, Params);
}

float ABurgutRadar::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (!bDoorLightBroken && DoorBulb && DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointEvent = static_cast<const FPointDamageEvent&>(DamageEvent);
		if (PointEvent.HitInfo.GetComponent() == DoorBulb)
		{
			BreakDoorLight();
		}
	}
	return Actual;
}

void ABurgutRadar::BreakDoorLight()
{
	bDoorLightBroken = true;
	if (DoorLight)
	{
		DoorLight->SetVisibility(false);
	}
	if (DoorBulb)
	{
		DoorBulb->SetVisibility(false);
		DoorBulb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Chiroq birdan o'chdi - 30 m ichidagi tirik soqchilar shubhalanadi:
	// patrul borib tekshiradi, postdagi qo'riqchi esa o'sha tomonga o'giriladi.
	const FVector BulbPos = DoorBulb ? DoorBulb->GetComponentLocation() : GetActorLocation();
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (It->GetGuardState() != EBurgutGuardState::Dead && FVector::Dist(It->GetActorLocation(), BulbPos) < 3000.f)
		{
			It->Investigate(BulbPos - FVector(0.f, 0.f, 250.f));
		}
	}
}

FVector ABurgutRadar::GetGuardPostWorldLocation() const
{
	return GetActorTransform().TransformPosition(PanelLocalCm + FVector(-350.f, 250.f, 0.f));
}

void ABurgutRadar::SetDisabled(bool bNewDisabled)
{
	bDisabled = bNewDisabled;
	for (USpotLightComponent* Flood : FloodLights)
	{
		if (Flood)
		{
			Flood->SetVisibility(!bDisabled);
		}
	}
	for (UPointLightComponent* Light : BeaconLights)
	{
		if (Light)
		{
			Light->SetVisibility(!bDisabled);
		}
	}
	if (DoorLight)
	{
		DoorLight->SetVisibility(!bDisabled && !bDoorLightBroken);
	}
	if (SparkLight)
	{
		SparkLight->SetVisibility(bDisabled);
	}

	// Ovoz: o'chirilganda panel uchqun bilan chirsillaydi, g'uvillash to'xtaydi.
	if (bDisabled && HasActorBegunPlay())
	{
		if (USoundBase* Spark = LoadObject<USoundBase>(nullptr, TEXT("/Game/SecurityCameras/Sounds/Wav_Electricity.Wav_Electricity"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			UGameplayStatics::PlaySoundAtLocation(this, Spark, GetPanelWorldLocation(), 1.f);
		}
	}
	UpdateHumAudio();
}

void ABurgutRadar::UpdateHumAudio()
{
	if (!HasActorBegunPlay())
	{
		return;
	}
	if (!HumAudio)
	{
		USoundBase* Hum = LoadObject<USoundBase>(nullptr, TEXT("/Game/Radar/Audio/Cue_LowHum.Cue_LowHum"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Hum)
		{
			bHumMissing = true;   // Radar to'plami yo'q kompyuterda - jim
			return;
		}
		HumAudio = NewObject<UAudioComponent>(this, TEXT("RadarHum"));
		HumAudio->SetupAttachment(RootComponent);
		HumAudio->SetSound(Hum);
		HumAudio->bAutoActivate = false;
		HumAudio->SetRelativeLocation(FVector(0.f, 0.f, 600.f));
		if (USoundAttenuation* Att = LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/Radar/Audio/ATT_Radar.ATT_Radar"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			HumAudio->AttenuationSettings = Att;
		}
		HumAudio->RegisterComponent();
	}
	if (bDisabled && HumAudio->IsPlaying())
	{
		HumAudio->FadeOut(1.5f, 0.f);
	}
	else if (!bDisabled && !HumAudio->IsPlaying())
	{
		HumAudio->Play();
	}
}

void ABurgutRadar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BeaconLights.Reset();
	FloodLights.Reset();
	DoorLight = nullptr;
	DoorBulb = nullptr;
	SparkLight = nullptr;
	SpinAntenna = nullptr;
	if (!GetWorld() || !SphereMesh || !CylinderMesh)
	{
		return;
	}

	const FLinearColor Red(1.f, 0.05f, 0.02f);

	// --- 1. Radar gumbazi beton baraban ustida ---
	const float G = GroundZ(FVector2D::ZeroVector) - 50.f;   // yarim metr yerga botgan
	const float DrumH = DrumHeightM * 100.f;
	const float DrumD = DrumDiameterM;
	AddMesh(CylinderMesh, FVector(0.f, 0.f, G + DrumH * 0.5f), FRotator::ZeroRotator, FVector(DrumD, DrumD, DrumHeightM), ConcreteMat, true);
	const float DrumTop = G + DrumH;
	// Baraban tepasidagi aylana yo'lak (qora metall halqa).
	AddMesh(CylinderMesh, FVector(0.f, 0.f, DrumTop - 15.f), FRotator::ZeroRotator, FVector(DrumD + 1.6f, DrumD + 1.6f, 0.3f), MetalMat, true);
	// Gumbaz: pastki qismi baraban ichida, ko'rinadigani sharning ~3/4 qismi.
	const float R = DomeDiameterM * 50.f;
	const FVector DomeCenter(0.f, 0.f, DrumTop + R * 0.5f);
	AddMesh(SphereMesh, DomeCenter, FRotator::ZeroRotator, FVector(DomeDiameterM), RadomeMat, true);
	// Barabandagi temir eshik va ustidagi chiroq.
	AddMesh(CubeMesh, FVector(-(DrumD * 50.f + 4.f), 0.f, G + 160.f), FRotator::ZeroRotator, FVector(0.12f, 1.4f, 2.3f), MetalMat, true);
	DoorLight = AddLight(FVector(-(DrumD * 50.f + 40.f), 0.f, G + 320.f), FLinearColor(1.f, 0.78f, 0.5f), 60.f, 900.f);
	// Lampa (o'q bilan sindirish mumkin): chiroqning ostida, devorga yopishgan kichik shar.
	DoorBulb = AddMesh(SphereMesh, FVector(-(DrumD * 50.f + 30.f), 0.f, G + 310.f), FRotator::ZeroRotator, FVector(0.3f), RadomeMat, true);
	if (bDoorLightBroken)
	{
		DoorLight->SetVisibility(false);
		DoorBulb->SetVisibility(false);
		DoorBulb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	// Eshik yonidagi boshqaruv paneli (shkaf): shu yerda radar ishdan chiqariladi.
	PanelLocalCm = FVector(-(DrumD * 50.f + 30.f), 190.f, G + 50.f + 100.f);
	AddMesh(CubeMesh, FVector(-(DrumD * 50.f + 20.f), 190.f, G + 50.f + 80.f), FRotator::ZeroRotator, FVector(0.5f, 0.9f, 1.6f), MetalMat, true);
	AddMesh(CubeMesh, FVector(-(DrumD * 50.f + 46.f), 190.f, G + 50.f + 115.f), FRotator::ZeroRotator, FVector(0.03f, 0.6f, 0.4f), ConcreteMat, false);   // panel yuzi
	SparkLight = AddLight(PanelLocalCm + FVector(-30.f, 0.f, 0.f), FLinearColor(1.f, 0.55f, 0.15f), 0.f, 600.f);
	SparkLight->SetVisibility(false);
	// Gumbazni pastdan yorituvchi uchta projektor.
	for (int32 i = 0; i < 3; ++i)
	{
		const float A = FMath::DegreesToRadians(30.f + i * 120.f);
		const FVector P(FMath::Cos(A) * (DrumD * 50.f + 60.f), FMath::Sin(A) * (DrumD * 50.f + 60.f), DrumTop + 20.f);
		AddFlood(P, (DomeCenter + FVector(0.f, 0.f, R * 0.4f) - P).Rotation());
	}
	// Gumbaz tepasidagi qizil to'siq chirog'i.
	AddMesh(CylinderMesh, DomeCenter + FVector(0.f, 0.f, R + 25.f), FRotator::ZeroRotator, FVector(0.25f, 0.25f, 0.5f), MetalMat, false);
	BeaconLights.Add(AddLight(DomeCenter + FVector(0.f, 0.f, R + 60.f), Red, 400.f, 2500.f));

	// --- 2. Panjarali antenna machtasi va tepasida aylanuvchi kuzatuv antennasi ---
	if (MastMesh)
	{
		const float MG = GroundZ(MastOffsetM) - 10.f;
		const FVector Base(MastOffsetM.X * 100.f, MastOffsetM.Y * 100.f, MG);
		for (int32 i = 0; i < MastSegments; ++i)
		{
			AddMesh(MastMesh, Base + FVector(0.f, 0.f, i * MastSegmentCm), FRotator(0.f, i * 90.f, 0.f), FVector(1.f), nullptr, true);
		}
		const FVector Top = Base + FVector(0.f, 0.f, MastSegments * MastSegmentCm);
		AddMesh(CylinderMesh, Top + FVector(0.f, 0.f, 60.f), FRotator::ZeroRotator, FVector(0.6f, 0.6f, 1.2f), MetalMat, false);
		SpinAntenna = AddMesh(CubeMesh, Top + FVector(0.f, 0.f, 180.f), FRotator::ZeroRotator, FVector(7.f, 0.35f, 1.4f), MetalMat, false);
		BeaconLights.Add(AddLight(Top + FVector(0.f, 0.f, 290.f), Red, 400.f, 2500.f));
		if (MastSegments > 1)
		{
			BeaconLights.Add(AddLight(Base + FVector(0.f, 0.f, MastSegments * MastSegmentCm * 0.5f), Red, 250.f, 1800.f));
		}
	}

	// --- 3. Katta likopcha antenna (sun'iy yo'ldosh aloqasi), osmonga 35 gradus qaragan ---
	{
		const float DG = GroundZ(DishOffsetM) - 30.f;
		const FVector Base(DishOffsetM.X * 100.f, DishOffsetM.Y * 100.f, DG);
		AddMesh(CubeMesh, Base + FVector(0.f, 0.f, 30.f), FRotator::ZeroRotator, FVector(4.f, 4.f, 0.6f), ConcreteMat, true);   // beton poydevor
		AddMesh(CylinderMesh, Base + FVector(0.f, 0.f, 260.f), FRotator::ZeroRotator, FVector(1.3f, 1.3f, 4.4f), MetalMat, true);
		const FRotator Aim(35.f, 200.f, 0.f);   // X o'qi - likopcha qaragan tomon
		const FVector Center = Base + FVector(0.f, 0.f, 560.f);
		AddMesh(SphereMesh, Center, Aim, FVector(1.4f, 9.f, 9.f), RadomeMat, true);   // yassilangan shar - likopcha
		// Likopcha markazidan oldinga chiqqan nurlatgich (feed) tayog'i.
		const FVector AimDir = Aim.Vector();
		AddMesh(CylinderMesh, Center + AimDir * 230.f, (AimDir.Rotation() + FRotator(-90.f, 0.f, 0.f)), FVector(0.15f, 0.15f, 3.8f), MetalMat, false);
		AddMesh(CylinderMesh, Center + AimDir * 420.f, (AimDir.Rotation() + FRotator(-90.f, 0.f, 0.f)), FVector(0.5f, 0.5f, 0.5f), MetalMat, false);
	}

	// --- 4. Ko'chma radar tirkamasi ---
	if (TrailerMesh)
	{
		const float TG = GroundZ(TrailerOffsetM) - 10.f;
		AddMesh(TrailerMesh, FVector(TrailerOffsetM.X * 100.f, TrailerOffsetM.Y * 100.f, TG), FRotator(0.f, 35.f, 0.f), FVector(1.f), nullptr, true);
	}
}

void ABurgutRadar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HumAudio && !bHumMissing)
	{
		UpdateHumAudio();
	}

	if (bDisabled)
	{
		// Buzilgan panel: notekis uchqunlar.
		SparkTime += DeltaSeconds;
		if (SparkLight)
		{
			const float Burst = FMath::Max(0.f, FMath::Sin(SparkTime * 17.f) * FMath::Sin(SparkTime * 5.3f + 0.7f));
			SparkLight->SetIntensity(Burst > 0.6f ? 120.f * Burst : 0.f);
		}
		return;
	}

	if (SpinAntenna)
	{
		SpinAntenna->AddRelativeRotation(FRotator(0.f, AntennaSpinDegPerSec * DeltaSeconds, 0.f));
	}

	// To'siq chiroqlari: har 1,5 soniyada 0,4 soniya yonadi.
	BlinkTime = FMath::Fmod(BlinkTime + DeltaSeconds, 1.5f);
	const bool bOn = BlinkTime < 0.4f;
	for (UPointLightComponent* Light : BeaconLights)
	{
		if (Light)
		{
			Light->SetVisibility(bOn);
		}
	}
}
