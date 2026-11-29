#include "BurgutGreybox.h"
#include "BurgutText.h"

#include "BurgutCharacter.h"
#include "BurgutGuard.h"
#include "BurgutMissionState.h"
#include "BurgutSound.h"
#include "BurgutSnow.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "EngineUtils.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ABurgutGreybox::ABurgutGreybox()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		CubeMesh = Cube.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GridGray(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray.MI_PrototypeGrid_Gray"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GridGray2(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GridDark(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark"));
	GridGrayMat = GridGray.Succeeded() ? GridGray.Object : nullptr;
	GridGray2Mat = GridGray2.Succeeded() ? GridGray2.Object : nullptr;
	GridDarkMat = GridDark.Succeeded() ? GridDark.Object : nullptr;
}

FVector ABurgutGreybox::ToWorld(const FVector& PosM) const
{
	return GetActorTransform().TransformPosition(PosM * 100.f);
}

FVector ABurgutGreybox::ToLocalMeters(const FVector& WorldPos) const
{
	return GetActorTransform().InverseTransformPosition(WorldPos) / 100.f;
}

void ABurgutGreybox::AddMapLabel(const TCHAR* Label, const FVector2D& PosM)
{
	FBurgutMapRect Rect;
	Rect.CenterM = PosM;
	Rect.Label = Label;
	MapRects.Add(Rect);
}

UStaticMeshComponent* ABurgutGreybox::AddBox(const TCHAR* Name, const FVector& CenterM, const FVector& SizeM, float YawDeg, const TCHAR* MapLabel)
{
	// Xarita uchun yozib qo'yamiz (yer, tom va maydoncha belgilaridan tashqari).
	const FString NameStr(Name);
	if (NameStr != TEXT("Ground") && !NameStr.Contains(TEXT("Roof")) && !NameStr.StartsWith(TEXT("Helipad_H")) && !NameStr.StartsWith(TEXT("Cam_")))
	{
		FBurgutMapRect Rect;
		Rect.CenterM = FVector2D(CenterM.X, CenterM.Y);
		Rect.SizeM = FVector2D(SizeM.X, SizeM.Y);
		Rect.Label = MapLabel ? FString(MapLabel) : FString();

		if (NameStr.StartsWith(TEXT("Hill")))
		{
			Rect.Color = FLinearColor(0.40f, 0.32f, 0.20f);
		}
		else if (NameStr.StartsWith(TEXT("Fence")))
		{
			Rect.Color = FLinearColor(0.85f, 0.85f, 0.85f);
		}
		else if (NameStr.StartsWith(TEXT("Helipad")))
		{
			Rect.Color = FLinearColor(0.20f, 0.60f, 0.30f);
		}
		else if (NameStr.StartsWith(TEXT("Server")))
		{
			Rect.Color = FLinearColor(0.75f, 0.30f, 0.30f);
		}
		else if (NameStr.StartsWith(TEXT("Crate")) || NameStr.StartsWith(TEXT("Truck")))
		{
			Rect.Color = FLinearColor(0.50f, 0.45f, 0.32f);
		}
		else
		{
			Rect.Color = FLinearColor(0.55f, 0.57f, 0.62f);
		}
		MapRects.Add(Rect);
	}

	const FName UniqueName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(Name));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, UniqueName);
	Comp->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Comp->SetStaticMesh(CubeMesh);
	Comp->SetupAttachment(RootComponent);
	Comp->SetRelativeLocation(CenterM * 100.f);
	Comp->SetRelativeRotation(FRotator(0.f, YawDeg, 0.f));
	Comp->SetRelativeScale3D(SizeM);   // kub 1 m, shuning uchun o'lcham = masshtab
	Comp->RegisterComponent();
	ApplyMaterial(Comp, NameStr);
	return Comp;
}

void ABurgutGreybox::ApplyMaterial(UStaticMeshComponent* Comp, const FString& Name) const
{
	auto Tint = [Comp](const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* Mat = Comp->CreateAndSetMaterialInstanceDynamic(0))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
		}
	};

	if (Name == TEXT("Ground") || Name.StartsWith(TEXT("Hill")))
	{
		Tint(FLinearColor(0.82f, 0.86f, 0.92f));          // qor
	}
	else if (Name.StartsWith(TEXT("Helipad_H")))
	{
		Tint(FLinearColor(0.9f, 0.9f, 0.9f));
	}
	else if (Name.StartsWith(TEXT("Helipad")))
	{
		Tint(FLinearColor(0.08f, 0.12f, 0.08f));
	}
	else if ((Name.StartsWith(TEXT("Fence")) || Name.StartsWith(TEXT("Truck")) || Name.StartsWith(TEXT("Generator"))
		|| Name.StartsWith(TEXT("Cam_")) || Name.StartsWith(TEXT("Radar_Dish"))) && GridDarkMat)
	{
		Comp->SetMaterial(0, GridDarkMat);               // metall
	}
	else if ((Name.StartsWith(TEXT("Server")) || Name.StartsWith(TEXT("Crate"))) && GridGray2Mat)
	{
		Comp->SetMaterial(0, GridGray2Mat);
	}
	else if (GridGrayMat)
	{
		Comp->SetMaterial(0, GridGrayMat);               // beton binolar
	}
}

void ABurgutGreybox::AddLight(const TCHAR* Name, const FVector& PosM, float Candelas)
{
	const FName UniqueName = MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), FName(Name));
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, UniqueName);
	Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(PosM * 100.f);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Candelas);
	Light->SetAttenuationRadius(1500.f);
	Light->SetLightColor(FLinearColor(1.f, 0.85f, 0.65f));
	Light->RegisterComponent();
}

void ABurgutGreybox::AddProjector(const TCHAR* Name, const FVector& PosM, float YawDeg, float PitchDeg, bool bSweep)
{
	const FName UniqueName = MakeUniqueObjectName(this, USpotLightComponent::StaticClass(), FName(Name));
	USpotLightComponent* Spot = NewObject<USpotLightComponent>(this, UniqueName);
	Spot->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Spot->SetupAttachment(RootComponent);
	Spot->SetRelativeLocation(PosM * 100.f);
	Spot->SetRelativeRotation(FRotator(PitchDeg, YawDeg, 0.f));
	Spot->SetIntensityUnits(ELightUnits::Candelas);
	Spot->SetIntensity(4000.f);
	Spot->SetAttenuationRadius(4000.f);
	Spot->SetInnerConeAngle(14.f);
	Spot->SetOuterConeAngle(20.f);
	Spot->SetLightColor(FLinearColor(1.f, 0.95f, 0.85f));
	Spot->RegisterComponent();

	Projectors.Add(Spot);
	ProjectorBaseYaw.Add(YawDeg);
	ProjectorSweeps.Add(bSweep);
}

void ABurgutGreybox::AddCamera(const TCHAR* Name, const FVector& PosM, float YawDeg, float PitchDeg)
{
	UStaticMeshComponent* Cam = AddBox(Name, PosM, FVector(0.5f, 0.25f, 0.25f), YawDeg);
	Cam->SetRelativeRotation(FRotator(PitchDeg, YawDeg, 0.f));
	Cam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cameras.Add(Cam);
	CameraBaseYaw.Add(YawDeg);
}

void ABurgutGreybox::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	MapRects.Reset();
	Projectors.Reset();
	ProjectorBaseYaw.Reset();
	ProjectorSweeps.Reset();
	Cameras.Reset();
	CameraBaseYaw.Reset();

	if (!CubeMesh)
	{
		return;
	}

	// --- Yer ---
	AddBox(TEXT("Ground"), FVector(0.f, 0.f, -0.48f), FVector(260.f, 260.f, 1.f));

	// --- Start tepaligi (janubda, bazadan ~60 m) ---
	AddBox(TEXT("Hill_1"), FVector(-95.f, 0.f, 1.f), FVector(36.f, 44.f, 2.f));
	AddBox(TEXT("Hill_2"), FVector(-97.f, 0.f, 3.f), FVector(24.f, 30.f, 2.f));
	AddBox(TEXT("Hill_3"), FVector(-98.f, 0.f, 5.f), FVector(12.f, 16.f, 2.f), 0.f, TEXT("Start"));

	// --- Sim to'siq: 80 x 80 m, balandligi 3 m ---
	AddBox(TEXT("Fence_North"), FVector(40.f, 0.f, 1.5f), FVector(0.2f, 80.f, 3.f));
	AddBox(TEXT("Fence_East"), FVector(0.f, 40.f, 1.5f), FVector(80.f, 0.2f, 3.f));
	// G'arbiy devorda 1 m lik yashirin teshik (x = 15..16).
	AddBox(TEXT("Fence_West_A"), FVector(-12.5f, -40.f, 1.5f), FVector(55.f, 0.2f, 3.f));
	AddBox(TEXT("Fence_West_B"), FVector(28.f, -40.f, 1.5f), FVector(24.f, 0.2f, 3.f));
	// Janubiy devorda 8 m lik darvoza.
	AddBox(TEXT("Fence_South_A"), FVector(-40.f, -22.f, 1.5f), FVector(0.2f, 36.f, 3.f));
	AddBox(TEXT("Fence_South_B"), FVector(-40.f, 22.f, 1.5f), FVector(0.2f, 36.f, 3.f));
	AddBox(TEXT("GateBooth"), FVector(-44.f, 7.f, 1.25f), FVector(3.f, 3.f, 2.5f), 0.f, TEXT("Darvoza"));

	// --- Qo'riqchi minoralari ---
	AddBox(TEXT("WatchTower_SW"), FVector(-36.f, -36.f, 3.f), FVector(3.f, 3.f, 6.f), 0.f, TEXT("Minora"));
	AddBox(TEXT("WatchTower_NE"), FVector(36.f, 36.f, 3.f), FVector(3.f, 3.f, 6.f), 0.f, TEXT("Minora"));

	// --- Radar minorasi ---
	AddBox(TEXT("Radar_Tower"), FVector(25.f, 25.f, 10.f), FVector(4.f, 4.f, 20.f), 0.f, TEXT("Radar"));
	AddBox(TEXT("Radar_Dish"), FVector(25.f, 25.f, 21.5f), FVector(8.f, 1.f, 5.f), 30.f);

	// --- Kazarma va garaj ---
	AddBox(TEXT("Barracks"), FVector(-15.f, 22.f, 2.f), FVector(20.f, 8.f, 4.f), 0.f, TEXT("Kazarma"));
	AddBox(TEXT("Garage"), FVector(-15.f, -22.f, 2.5f), FVector(12.f, 10.f, 5.f), 0.f, TEXT("Garaj"));
	AddBox(TEXT("Truck"), FVector(-3.f, -30.f, 1.5f), FVector(6.f, 2.5f, 3.f));

	// --- Yashirinish uchun yashiklar ---
	AddBox(TEXT("Crate_1"), FVector(-30.f, -4.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddBox(TEXT("Crate_2"), FVector(-25.f, 6.f, 0.75f), FVector(2.f, 1.5f, 1.5f), 15.f);
	AddBox(TEXT("Crate_3"), FVector(-5.f, 2.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddBox(TEXT("Crate_4"), FVector(0.f, -14.f, 0.75f), FVector(2.f, 1.5f, 1.5f));
	AddBox(TEXT("Crate_5"), FVector(30.f, -30.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));

	// --- Bosh bino: 20 x 14 m, balandligi 6 m, eshik janubda ---
	AddBox(TEXT("Main_NorthWall"), FVector(24.8f, -15.f, 3.f), FVector(0.4f, 14.f, 6.f));
	AddBox(TEXT("Main_SouthWall_A"), FVector(5.2f, -19.f, 3.f), FVector(0.4f, 6.f, 6.f));
	AddBox(TEXT("Main_SouthWall_B"), FVector(5.2f, -11.f, 3.f), FVector(0.4f, 6.f, 6.f));
	AddBox(TEXT("Main_DoorTop"), FVector(5.2f, -15.f, 5.f), FVector(0.4f, 2.f, 2.f));
	AddBox(TEXT("Main_WestWall"), FVector(15.f, -21.8f, 3.f), FVector(20.f, 0.4f, 6.f));
	AddBox(TEXT("Main_EastWall"), FVector(15.f, -8.2f, 3.f), FVector(20.f, 0.4f, 6.f));
	AddBox(TEXT("Main_Roof"), FVector(15.f, -15.f, 6.1f), FVector(20.f, 14.f, 0.2f));
	AddMapLabel(TEXT("Bosh bino"), FVector2D(11.f, -15.f));
	AddMapLabel(TEXT("Teshik"), FVector2D(15.5f, -43.f));

	// Server xonasi devori (x = 19), 1 m lik eshik bilan.
	AddBox(TEXT("Server_Wall_A"), FVector(19.f, -17.3f, 3.f), FVector(0.3f, 8.6f, 6.f));
	AddBox(TEXT("Server_Wall_B"), FVector(19.f, -10.2f, 3.f), FVector(0.3f, 3.6f, 6.f));
	AddBox(TEXT("Server_DoorTop"), FVector(19.f, -12.5f, 4.f), FVector(0.3f, 1.f, 4.f));

	// Server shkaflari va terminal (missiya maqsadi).
	AddBox(TEXT("Server_Rack_1"), FVector(23.8f, -20.5f, 1.f), FVector(1.f, 0.7f, 2.f));
	AddBox(TEXT("Server_Rack_2"), FVector(23.8f, -18.5f, 1.f), FVector(1.f, 0.7f, 2.f));
	AddBox(TEXT("Server_Rack_3"), FVector(23.8f, -16.5f, 1.f), FVector(1.f, 0.7f, 2.f));
	AddBox(TEXT("Server_Terminal"), FVector(22.f, -10.f, 0.6f), FVector(1.f, 1.5f, 1.2f));

	// Bino ichidagi chiroqlar.
	AddLight(TEXT("Light_Hall"), FVector(11.f, -15.f, 5.2f), 60.f);
	AddLight(TEXT("Light_Server"), FVector(22.f, -15.f, 5.2f), 60.f);

	// --- Generator (o'chirilsa projektorlar so'nadi) ---
	AddBox(TEXT("Generator"), FVector(-22.f, -31.f, 0.75f), FVector(2.f, 1.5f, 1.5f), 0.f, TEXT("Generator"));

	// --- Projektorlar: minoralarda aylanib turadi, bino oldi va darvozada qo'zg'almas ---
	if (bNight)
	{
		AddProjector(TEXT("Projector_TowerSW"), FVector(-36.f, -36.f, 6.6f), 45.f, -14.f, true);
		AddProjector(TEXT("Projector_TowerNE"), FVector(36.f, 36.f, 6.6f), 225.f, -14.f, true);
		AddProjector(TEXT("Projector_MainFront"), FVector(4.5f, -15.f, 5.5f), 180.f, -25.f, false);
		AddProjector(TEXT("Projector_Gate"), FVector(-41.f, 0.f, 4.f), 0.f, -20.f, false);
	}

	// --- Kuzatuv kameralari (sekin aylanadi; generator o'chsa yoki navbatchi o'lsa ishlamaydi) ---
	AddCamera(TEXT("Cam_Gate"), FVector(5.f, -8.f, 5.5f), 170.f, -15.f);           // darvozaga qaragan
	AddCamera(TEXT("Cam_Generator"), FVector(-21.5f, -27.5f, 4.5f), 262.f, -35.f);  // generatorga qaragan
	AddCamera(TEXT("Cam_North"), FVector(23.f, 23.f, 8.f), 181.f, -12.f);           // kazarma tomonga

	// --- Vertolyot maydonchasi (shimolda, to'siq tashqarisida) ---
	AddBox(TEXT("Helipad"), FVector(55.f, -20.f, 0.07f), FVector(12.f, 12.f, 0.1f), 0.f, TEXT("Vertolyot"));
	AddBox(TEXT("Helipad_H_Left"), FVector(55.f, -21.5f, 0.13f), FVector(4.f, 0.4f, 0.02f));
	AddBox(TEXT("Helipad_H_Right"), FVector(55.f, -18.5f, 0.13f), FVector(4.f, 0.4f, 0.02f));
	AddBox(TEXT("Helipad_H_Mid"), FVector(55.f, -20.f, 0.13f), FVector(0.4f, 3.f, 0.02f));
}

FTransform ABurgutGreybox::GetPlayerSpawnTransform() const
{
	const FRotator Facing(0.f, GetActorRotation().Yaw, 0.f);   // shimolga, bazaga qarab
	return FTransform(Facing, ToWorld(FVector(-98.f, 0.f, 7.1f)));
}

void ABurgutGreybox::BeginPlay()
{
	Super::BeginPlay();

	ApplyEnvironment();

	if (!bSpawnGuards || !HasAuthority())
	{
		return;
	}

	// Yog'ayotgan qor.
	if (bSnowStorm)
	{
		FActorSpawnParameters SnowParams;
		SnowParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<ABurgutSnow>(ABurgutSnow::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, SnowParams);
	}

	bSpawningInitialGuards = true;

	// 1. Darvoza soqchisi.
	SpawnGuard({ FVector(-35.f, -10.f, 1.f), FVector(-35.f, 10.f, 1.f) });

	// 2. Ichki perimetr bo'ylab aylanadi.
	SpawnGuard({ FVector(-32.f, -33.f, 1.f), FVector(32.f, -33.f, 1.f), FVector(32.f, 33.f, 1.f), FVector(-32.f, 33.f, 1.f) });

	// 3. Bosh bino atrofida.
	SpawnGuard({ FVector(2.f, -26.f, 1.f), FVector(2.f, -4.f, 1.f), FVector(28.f, -4.f, 1.f), FVector(28.f, -26.f, 1.f) });

	// 4. Bosh bino ichida.
	SpawnGuard({ FVector(8.f, -12.f, 1.f), FVector(17.f, -12.f, 1.f), FVector(17.f, -19.f, 1.f), FVector(8.f, -19.f, 1.f) });

	// 5. Kazarma va radar oralig'ida.
	SpawnGuard({ FVector(0.f, 15.f, 1.f), FVector(20.f, 15.f, 1.f), FVector(20.f, 10.f, 1.f), FVector(0.f, 10.f, 1.f) });

	// 6-7. Minoralardagi qo'riqchilar: uzoqni ko'radi, joyidan qimirlamaydi.
	SpawnPostGuard(FVector(-36.f, -36.f, 7.f), 45.f, 60.f, 40.f, 12.f);
	SpawnPostGuard(FVector(36.f, 36.f, 7.f), 225.f, 60.f, 40.f, 12.f);

	// 8. Kamera navbatchisi (bosh bino ichida). U o'lsa, kameralar hech kimga ko'rinmaydi.
	CameraOperator = SpawnPostGuard(FVector(6.f, -21.f, 1.f), 0.f, 20.f, 25.f, 9.f);

	bSpawningInitialGuards = false;

	// Saqlangan joydan davom etilsa - baza holatini tiklaymiz.
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (Mission && Mission->bRestorePending && Mission->Checkpoint.bValid)
	{
		ApplyCheckpoint(Mission->Checkpoint);
	}
}

ABurgutGuard* ABurgutGreybox::SpawnGuard(const TArray<FVector>& PointsM)
{
	if (PointsM.Num() == 0)
	{
		return nullptr;
	}

	TArray<FVector> WorldPoints;
	for (const FVector& P : PointsM)
	{
		WorldPoints.Add(ToWorld(P));
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	FVector Facing = WorldPoints.Num() > 1 ? (WorldPoints[1] - WorldPoints[0]) : GetActorForwardVector();
	Facing.Z = 0.f;

	ABurgutGuard* Guard = GetWorld()->SpawnActor<ABurgutGuard>(ABurgutGuard::StaticClass(), WorldPoints[0], Facing.Rotation(), Params);
	if (Guard)
	{
		Guard->SetPatrolPoints(WorldPoints);
		if (bSpawningInitialGuards)
		{
			SpawnedGuards.Add(Guard);
		}
	}
	return Guard;
}

ABurgutGuard* ABurgutGreybox::SpawnPostGuard(const FVector& PosM, float ScanYawDeg, float ScanHalfAngleDeg, float SightRangeM, float DarkSightRangeM)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const float WorldYaw = GetActorRotation().Yaw + ScanYawDeg;
	ABurgutGuard* Guard = GetWorld()->SpawnActor<ABurgutGuard>(ABurgutGuard::StaticClass(), ToWorld(PosM), FRotator(0.f, WorldYaw, 0.f), Params);
	if (Guard)
	{
		Guard->SightRange = SightRangeM * 100.f;
		Guard->DarkSightRange = DarkSightRangeM * 100.f;
		Guard->SetStationary(WorldYaw, ScanHalfAngleDeg);
		if (bSpawningInitialGuards)
		{
			SpawnedGuards.Add(Guard);
		}
	}
	return Guard;
}

void ABurgutGreybox::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Minoradagi projektorlar sekin u yoqdan-bu yoqqa aylanadi (+-35 gradus).
	SweepTime += DeltaSeconds;
	for (int32 i = 0; i < Projectors.Num(); ++i)
	{
		if (Projectors[i] && ProjectorSweeps.IsValidIndex(i) && ProjectorSweeps[i])
		{
			const FRotator Rel = Projectors[i]->GetRelativeRotation();
			const float Yaw = ProjectorBaseYaw[i] + 35.f * FMath::Sin(SweepTime * 0.35f + i * 1.7f);
			Projectors[i]->SetRelativeRotation(FRotator(Rel.Pitch, Yaw, 0.f));
		}
	}

	ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Hero || Hero->IsDead())
	{
		return;
	}

	// Qahramon yorug'likdami - soqchilar ko'rish masofasi shunga bog'liq.
	Hero->SetLit(IsPointLit(Hero->GetActorLocation(), Hero));

	UpdateCameras(DeltaSeconds, Hero);
	UpdateRadioCheck(DeltaSeconds, Hero);
	UpdateReinforcements(DeltaSeconds, Hero);
	UpdateMissionFlow(DeltaSeconds, Hero);

	if (bMissionComplete)
	{
		return;
	}

	const FVector LocalM = ToLocalMeters(Hero->GetActorLocation());

	if (!bHasCodes)
	{
		// Terminal yonida (2 m ichida).
		if (FVector2D::Distance(FVector2D(LocalM.X, LocalM.Y), GetTerminalPosM()) < 2.f)
		{
			bHasCodes = true;
			Hero->ShowStatus(BT(TEXT("Kodlar nusxalandi! Endi shimoldagi vertolyot maydonchasiga boring")), 6.f);
		}
	}
	else if (FVector2D::Distance(FVector2D(LocalM.X, LocalM.Y), GetHelipadPosM()) < 6.f)
	{
		bMissionComplete = true;
		if (UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
		{
			Mission->Phase = EBurgutMissionPhase::Complete;
		}
		Hero->OnMissionEnded();
	}
}

// ---------------- Tun, yorug'lik va generator ----------------

void ABurgutGreybox::ApplyEnvironment()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (bNight)
	{
		// Quyoshni o'chiramiz.
		for (TActorIterator<ADirectionalLight> It(World); It; ++It)
		{
			if (ULightComponent* Sun = It->GetLightComponent())
			{
				Sun->SetMobility(EComponentMobility::Movable);
				Sun->SetIntensity(0.f);
			}
		}

		// Oy nuri: zaif, sovuq ko'kish.
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ADirectionalLight* Moon = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector::ZeroVector, FRotator(-50.f, 120.f, 0.f), Params))
		{
			if (ULightComponent* MoonLight = Moon->GetLightComponent())
			{
				MoonLight->SetMobility(EComponentMobility::Movable);
				MoonLight->SetIntensity(1.f);
				MoonLight->SetLightColor(FLinearColor(0.55f, 0.65f, 1.f));
			}
		}
	}

	if (bSnowStorm)
	{
		// Qor bo'roni: quyuq oqish tuman. Darajada tuman bo'lsa o'shani, bo'lmasa yangisini ishlatamiz.
		AExponentialHeightFog* Fog = nullptr;
		TActorIterator<AExponentialHeightFog> ExistingFog(World);
		if (ExistingFog)
		{
			Fog = *ExistingFog;
		}
		else
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Fog = World->SpawnActor<AExponentialHeightFog>(AExponentialHeightFog::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Params);
		}

		if (Fog)
		{
			if (UExponentialHeightFogComponent* FogComp = Fog->GetComponent())
			{
				FogComp->SetFogDensity(0.08f);
				FogComp->SetFogHeightFalloff(0.05f);
				FogComp->SetFogInscatteringColor(FLinearColor(0.35f, 0.38f, 0.45f));
			}
		}
	}
}

bool ABurgutGreybox::IsPointLit(const FVector& WorldPos, const AActor* IgnoreActor) const
{
	if (!bNight)
	{
		return true;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutLightCheck), false, this);
	if (IgnoreActor)
	{
		Params.AddIgnoredActor(IgnoreActor);
	}

	// Projektorlar (generator ishlayotgan bo'lsa).
	if (bGeneratorOn)
	{
		for (const USpotLightComponent* Spot : Projectors)
		{
			if (!Spot)
			{
				continue;
			}
			const FVector LightPos = Spot->GetComponentLocation();
			const FVector ToPoint = WorldPos - LightPos;
			const float Distance = ToPoint.Size();
			if (Distance < 1.f || Distance > Spot->AttenuationRadius)
			{
				continue;
			}
			const float CosAngle = FVector::DotProduct(Spot->GetForwardVector(), ToPoint / Distance);
			if (CosAngle < FMath::Cos(FMath::DegreesToRadians(Spot->OuterConeAngle)))
			{
				continue;
			}
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, LightPos, WorldPos, ECC_Visibility, Params))
			{
				return true;
			}
		}
	}

	// Soqchilarning qo'l fonarlari (batareyada, generatorga bog'liq emas).
	for (TActorIterator<ABurgutGuard> It(World); It; ++It)
	{
		if (It->IsPointInFlashlight(WorldPos, IgnoreActor))
		{
			return true;
		}
	}

	return false;
}

bool ABurgutGreybox::IsHeroNear(const ABurgutCharacter* Hero, const FVector2D& PosM, float RadiusM) const
{
	if (!Hero)
	{
		return false;
	}
	const FVector LocalM = ToLocalMeters(Hero->GetActorLocation());
	return FVector2D::Distance(FVector2D(LocalM.X, LocalM.Y), PosM) < RadiusM;
}

FString ABurgutGreybox::GetInteractPrompt(const ABurgutCharacter* Hero) const
{
	if (IsHeroNear(Hero, GetGeneratorPosM(), 2.5f))
	{
		return bGeneratorOn ? BT(TEXT("[E] Generatorni o'chirish")) : BT(TEXT("[E] Generatorni yoqish"));
	}
	return FString();
}

bool ABurgutGreybox::TryInteract(ABurgutCharacter* Hero)
{
	if (IsHeroNear(Hero, GetGeneratorPosM(), 2.5f))
	{
		SetGeneratorOn(!bGeneratorOn);
		Hero->ShowStatus(bGeneratorOn ? BT(TEXT("Generator yoqildi - projektorlar ishlayapti")) : BT(TEXT("Generator o'chirildi - projektorlar so'ndi. Soqchilar tekshirgani keladi!")), 3.f);
		return true;
	}
	return false;
}

void ABurgutGreybox::SetGeneratorOn(bool bOn, bool bNotifyGuards)
{
	bGeneratorOn = bOn;

	for (USpotLightComponent* Spot : Projectors)
	{
		if (Spot)
		{
			Spot->SetVisibility(bOn);
		}
	}

	// Chiroqlar o'chsa, eng yaqin soqchi nima bo'lganini tekshirgani boradi.
	if (!bOn && bNotifyGuards)
	{
		const FVector GenWorld = ToWorld(FVector(GetGeneratorPosM().X, GetGeneratorPosM().Y, 1.f));
		ABurgutGuard* Nearest = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			if (It->GetGuardState() == EBurgutGuardState::Dead)
			{
				continue;
			}
			const float Dist = FVector::Dist(It->GetActorLocation(), GenWorld);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Nearest = *It;
			}
		}
		if (Nearest)
		{
			Nearest->Investigate(GenWorld);
		}
	}
}

// ---------------- Kameralar, ratsiya, qo'shimcha kuch ----------------

bool ABurgutGreybox::AreCamerasActive() const
{
	const ABurgutGuard* Operator = CameraOperator.Get();
	return bGeneratorOn && Operator && Operator->GetGuardState() != EBurgutGuardState::Dead;
}

void ABurgutGreybox::UpdateCameras(float DeltaSeconds, ABurgutCharacter* Hero)
{
	if (!AreCamerasActive())
	{
		CameraDetect = 0.f;
		Hero->SetCameraDetect(0.f);
		return;
	}

	// Kameralar sekin u yoqdan-bu yoqqa buriladi (+-40 gradus).
	CameraSweepTime += DeltaSeconds;
	for (int32 i = 0; i < Cameras.Num(); ++i)
	{
		if (Cameras[i] && CameraBaseYaw.IsValidIndex(i))
		{
			const FRotator Rel = Cameras[i]->GetRelativeRotation();
			Cameras[i]->SetRelativeRotation(FRotator(Rel.Pitch, CameraBaseYaw[i] + 40.f * FMath::Sin(CameraSweepTime * 0.3f + i * 2.1f), 0.f));
		}
	}

	// Biror kamera qahramonni ko'ryaptimi?
	const FVector Target = Hero->GetActorLocation();
	const float Range = Hero->IsLit() ? 2000.f : 700.f;   // qorong'ida kamera yomon ko'radi
	bool bSeen = false;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutCamera), false, this);
	Params.AddIgnoredActor(Hero);

	for (const UStaticMeshComponent* Cam : Cameras)
	{
		if (!Cam)
		{
			continue;
		}
		const FVector CamPos = Cam->GetComponentLocation();
		const FVector ToHero = Target - CamPos;
		const float Distance = ToHero.Size();
		if (Distance < 1.f || Distance > Range)
		{
			continue;
		}
		if (FVector::DotProduct(Cam->GetForwardVector(), ToHero / Distance) < FMath::Cos(FMath::DegreesToRadians(30.f)))
		{
			continue;
		}
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, CamPos + Cam->GetForwardVector() * 40.f, Target, ECC_Visibility, Params))
		{
			bSeen = true;
			break;
		}
	}

	// 1,5 soniya ko'rsa - trevoga.
	CameraDetect = bSeen ? CameraDetect + DeltaSeconds / 1.5f : FMath::Max(0.f, CameraDetect - DeltaSeconds * 0.5f);
	if (CameraDetect >= 1.f)
	{
		CameraDetect = 0.f;
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			It->AlertTo(Target);
		}
		Hero->ShowStatus(BT(TEXT("Kamera sizni qayd etdi - TREVOGA!")), 3.f);
	}
	Hero->SetCameraDetect(CameraDetect);
}

void ABurgutGreybox::UpdateRadioCheck(float DeltaSeconds, ABurgutCharacter* Hero)
{
	RadioTimer += DeltaSeconds;
	if (RadioTimer < 120.f)
	{
		return;
	}
	RadioTimer = 0.f;

	// Javob bermagan (o'lgan, lekin jasadi hali topilmagan) soqchilarni qidirishga yuboriladi.
	bool bSomeoneMissing = false;
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		ABurgutGuard* Missing = *It;
		if (Missing->GetGuardState() != EBurgutGuardState::Dead || ReportedDead.Contains(TWeakObjectPtr<ABurgutGuard>(Missing)))
		{
			continue;
		}
		ReportedDead.Add(Missing);
		bSomeoneMissing = true;

		// Eng yaqin tirik, harakatlana oladigan soqchi tekshirgani boradi.
		ABurgutGuard* Nearest = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (TActorIterator<ABurgutGuard> Other(GetWorld()); Other; ++Other)
		{
			if (Other->GetGuardState() == EBurgutGuardState::Dead || Other->IsStationary())
			{
				continue;
			}
			const float Dist = FVector::Dist(Other->GetActorLocation(), Missing->GetActorLocation());
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Nearest = *Other;
			}
		}
		if (Nearest)
		{
			Nearest->Investigate(Missing->GetActorLocation());
		}
	}

	if (bSomeoneMissing)
	{
		Hero->ShowStatus(BT(TEXT("Ratsiya: \"Post, javob bering!\" - jimlik. Soqchilar sherigini qidirmoqda")), 4.f);
	}
}

void ABurgutGreybox::UpdateReinforcements(float DeltaSeconds, ABurgutCharacter* Hero)
{
	if (bReinforcementsSent)
	{
		return;
	}

	// Birinchi trevogadan 10 soniya keyin kazarmadan 3 ta soqchi chiqadi.
	const ABurgutGuard* Alerted = nullptr;
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (It->GetGuardState() == EBurgutGuardState::Alert)
		{
			Alerted = *It;
			break;
		}
	}

	if (AlarmTimer < 0.f)
	{
		if (Alerted)
		{
			AlarmTimer = 10.f;
		}
		return;
	}

	AlarmTimer -= DeltaSeconds;
	if (AlarmTimer > 0.f)
	{
		return;
	}

	bReinforcementsSent = true;
	const FVector Target = Alerted ? Alerted->GetLastKnownLocation() : Hero->GetActorLocation();

	const FVector Starts[3] = { FVector(-18.f, 16.5f, 1.f), FVector(-15.f, 16.5f, 1.f), FVector(-12.f, 16.5f, 1.f) };
	for (const FVector& Start : Starts)
	{
		if (ABurgutGuard* Guard = SpawnGuard({ Start, FVector(0.f, 0.f, 1.f), FVector(-30.f, 0.f, 1.f) }))
		{
			Guard->AlertTo(Target);
		}
	}
	Hero->ShowStatus(BT(TEXT("Kazarmadan qo'shimcha kuch chiqdi!")), 3.f);
}

// ---------------- Missiya oqimi va saqlash ----------------

void ABurgutGreybox::UpdateMissionFlow(float DeltaSeconds, ABurgutCharacter* Hero)
{
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (!Mission)
	{
		return;
	}

	// Tiklash faqat bir marta: qahramon va baza BeginPlay'da qo'lladi.
	if (!bRestoreChecked)
	{
		bRestoreChecked = true;
		Mission->bRestorePending = false;
	}

	if (Mission->Phase != EBurgutMissionPhase::Playing || bMissionComplete)
	{
		return;
	}

	Mission->Stats.Time += DeltaSeconds;

	// Trevoga boshlanishi: statistika va kodlarni o'chirish hisobi.
	bool bAlarm = false;
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (It->GetGuardState() == EBurgutGuardState::Alert)
		{
			bAlarm = true;
			break;
		}
	}
	if (bAlarm && !bWasAlarm)
	{
		++Mission->Stats.Alarms;
		if (!bHasCodes && WipeTimer < 0.f)
		{
			WipeTimer = 90.f;
			Hero->ShowStatus(BT(TEXT("Dushman kodlarni o'chirishni boshladi - 90 soniya qoldi!")), 4.f);
		}
	}
	bWasAlarm = bAlarm;

	// Trevoga paytida radar minorasidagi sirena chalinadi.
	if (bAlarm)
	{
		SirenTimer -= DeltaSeconds;
		if (SirenTimer <= 0.f)
		{
			SirenTimer = 1.25f;
			FBurgutSound::Play(this, EBurgutSfx::Alarm, ToWorld(FVector(25.f, 25.f, 15.f)), 1.f);
		}
	}

	if (WipeTimer > 0.f && !bHasCodes)
	{
		WipeTimer -= DeltaSeconds;
		if (WipeTimer <= 0.f)
		{
			FailMission(Hero, BT(TEXT("Kodlar serverdan o'chirib yuborildi.")));
		}
	}
}

void ABurgutGreybox::FailMission(ABurgutCharacter* Hero, const FString& Reason)
{
	if (UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
	{
		Mission->Phase = EBurgutMissionPhase::Failed;
		Mission->FailReason = Reason;
	}
	Hero->OnMissionEnded();
}

void ABurgutGreybox::CaptureCheckpoint(FBurgutCheckpoint& OutCheckpoint) const
{
	OutCheckpoint.bGeneratorOn = bGeneratorOn;
	OutCheckpoint.bHasCodes = bHasCodes;
	OutCheckpoint.bReinforcementsSent = bReinforcementsSent;
	OutCheckpoint.DeadGuards.Reset();

	for (int32 i = 0; i < SpawnedGuards.Num(); ++i)
	{
		const ABurgutGuard* Guard = SpawnedGuards[i].Get();
		if (Guard && Guard->GetGuardState() == EBurgutGuardState::Dead)
		{
			FBurgutDeadGuard Dead;
			Dead.Index = i;
			Dead.Location = Guard->GetActorLocation();
			Dead.Rotation = Guard->GetActorRotation();
			Dead.bLooted = Guard->IsLooted();
			OutCheckpoint.DeadGuards.Add(Dead);
		}
	}
}

void ABurgutGreybox::ApplyCheckpoint(const FBurgutCheckpoint& Checkpoint)
{
	SetGeneratorOn(Checkpoint.bGeneratorOn, false);
	bHasCodes = Checkpoint.bHasCodes;
	bReinforcementsSent = Checkpoint.bReinforcementsSent;

	for (const FBurgutDeadGuard& Dead : Checkpoint.DeadGuards)
	{
		if (SpawnedGuards.IsValidIndex(Dead.Index))
		{
			if (ABurgutGuard* Guard = SpawnedGuards[Dead.Index].Get())
			{
				Guard->RestoreAsDead(Dead.Location, Dead.Rotation, Dead.bLooted);
			}
		}
	}
}
