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
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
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

	// Haqiqiy modellar (BurgutGreyboxDress.cpp).
	LoadDressAssets();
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
	if (!NameStr.StartsWith(TEXT("Ground")) && !NameStr.Contains(TEXT("Roof")) && !NameStr.StartsWith(TEXT("Helipad_H")) && !NameStr.StartsWith(TEXT("Cam_")))
	{
		FBurgutMapRect Rect;
		Rect.CenterM = FVector2D(CenterM.X, CenterM.Y);
		// 90 gradusga burilgan narsalarda xaritada eni va bo'yi almashadi.
		const bool bSideways = FMath::IsNearlyEqual(FMath::Abs(FRotator::NormalizeAxis(YawDeg)), 90.f, 1.f);
		Rect.SizeM = bSideways ? FVector2D(SizeM.Y, SizeM.X) : FVector2D(SizeM.X, SizeM.Y);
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

	FGreyPiece Piece;
	Piece.Name = NameStr;
	Piece.CenterM = CenterM;
	Piece.SizeM = SizeM;
	Piece.Comp = Comp;
	GreyPieces.Add(Piece);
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

	if (Name.StartsWith(TEXT("Ground")) || Name.StartsWith(TEXT("Hill")))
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

UStaticMeshComponent* ABurgutGreybox::AddRamp(const TCHAR* Name, const FVector& CenterM, const FVector& SizeM, float YawDeg, float PitchDeg)
{
	// Qiyalik: oddiy kub, yuqori-pastga egilgan (Pitch manfiy bo'lsa, kubning +X uchi pastga tushadi).
	UStaticMeshComponent* Ramp = AddBox(Name, CenterM, SizeM, YawDeg);
	Ramp->SetRelativeRotation(FRotator(PitchDeg, YawDeg, 0.f));
	return Ramp;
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
	GreyPieces.Reset();
	DressInstances.Reset();
	AreaLights.Reset();
	StealthLights.Reset();
	GlowInstances.Reset();

	if (!CubeMesh)
	{
		return;
	}

	// --- Yer ---
	if (!bUseLevelEnvironment)
	{
		AddBox(TEXT("Ground"), FVector(0.f, 0.f, -0.48f), FVector(400.f, 400.f, 1.f));   // o'rmon bilan birga 400 x 400 m
	}
	// Baza hovlisining yeri (1 sm balandroq): unga boshqa qor materiali qo'yiladi.
	AddBox(TEXT("Ground_Yard"), FVector((PerimeterNorthM - PerimeterSouthM) * 0.5f, 0.f, -0.47f), FVector(PerimeterNorthM + PerimeterSouthM - 0.4f, PerimeterHalfWidthM * 2.f - 0.4f, 1.f));

	// Joylashuv Docs\Mission1_Map.png xaritasiga mos: shimol = +X, sharq = +Y.

	// O'z tepaligimiz faqat darajada tayyor tog'-manzara bo'lmasa quriladi.
	if (!bUseLevelEnvironment)
	{
		// --- 1. Start tepaligi (janubda, bazadan ~60 m): 6 m baland maydoncha va uch tomonga qiyalik ---
		// Qiyalik ~17 gradus: bemalol yurib tushiladi va chiqiladi.
		AddBox(TEXT("Hill_Top"), FVector(-98.f, 0.f, 3.f), FVector(12.f, 16.f, 6.f));
		AddRamp(TEXT("Hill_Ramp_North"), FVector(-82.14f, 0.f, 2.52f), FVector(20.88f, 16.f, 1.f), 0.f, -16.7f);   // bazaga (B darvoza)
		AddRamp(TEXT("Hill_Ramp_West"), FVector(-98.f, -17.86f, 2.52f), FVector(20.88f, 12.f, 1.f), -90.f, -16.7f); // A teshik tomonga
		AddRamp(TEXT("Hill_Ramp_East"), FVector(-98.f, 17.86f, 2.52f), FVector(20.88f, 12.f, 1.f), 90.f, -16.7f);   // C quvur tomonga
		AddMapLabel(TEXT("Start"), FVector2D(-106.f, 0.f));   // "Siz" belgisi bilan ustma-ust tushmasin
	}

	// --- 2. Perimetr: balandligi 4 m (ustida 1,2 m sim to'r), 4 ta o'tish joyi.
	// O'lchamlari PerimeterNorthM / PerimeterSouthM / PerimeterHalfWidthM (standart 80 x 80 m).
	const float PN = PerimeterNorthM;
	const float PS = PerimeterSouthM;
	const float PW = PerimeterHalfWidthM;
	const float NG = NorthGateWidthM * 0.5f;

	// Shimoliy darvoza (y = -NG..NG), vertolyotga chiqish.
	AddBox(TEXT("Fence_North_A"), FVector(PN, -(PW + NG) * 0.5f, 2.f), FVector(0.3f, PW - NG, 4.f));
	AddBox(TEXT("Fence_North_B"), FVector(PN, (PW + NG) * 0.5f, 2.f), FVector(0.3f, PW - NG, 4.f));
	AddBox(TEXT("NorthGate_Booth"), FVector(PN + 3.f, NG + 3.f, 1.25f), FVector(2.5f, 2.5f, 2.5f), 0.f, TEXT("Shimoliy darvoza"));

	// A: g'arbiy devordagi 1 m lik yashirin teshik (x = -11..-10).
	AddBox(TEXT("Fence_West_A"), FVector((-PS - 11.f) * 0.5f, -PW, 2.f), FVector(PS - 11.f, 0.3f, 4.f));
	AddBox(TEXT("Fence_West_B"), FVector((PN - 10.f) * 0.5f, -PW, 2.f), FVector(PN + 10.f, 0.3f, 4.f));
	AddMapLabel(TEXT("A teshik"), FVector2D(-10.5f, -PW - 4.f));

	// B: janubiy devordagi 8 m lik asosiy darvoza.
	AddBox(TEXT("Fence_South_A"), FVector(-PS, -(PW + 4.f) * 0.5f, 2.f), FVector(0.3f, PW - 4.f, 4.f));
	AddBox(TEXT("Fence_South_B"), FVector(-PS, (PW + 4.f) * 0.5f, 2.f), FVector(0.3f, PW - 4.f, 4.f));
	AddBox(TEXT("GateBooth"), FVector(-PS - 4.f, 7.f, 1.25f), FVector(3.f, 3.f, 2.5f), 0.f, TEXT("B darvoza"));

	// C: sharqiy devor ostidagi qor bosgan drenaj quvuri (x = -28.8..-27.2).
	// Balandligi 1,2 m - faqat cho'kib (C tugmasi) o'tiladi.
	AddBox(TEXT("Fence_East_A"), FVector((-PS - 28.8f) * 0.5f, PW, 2.f), FVector(PS - 28.8f, 0.3f, 4.f));
	AddBox(TEXT("Fence_East_B"), FVector((PN - 27.2f) * 0.5f, PW, 2.f), FVector(PN + 27.2f, 0.3f, 4.f));
	AddBox(TEXT("Culvert_Top"), FVector(-28.f, PW, 2.6f), FVector(1.6f, 0.2f, 2.8f));
	AddBox(TEXT("Culvert_Pipe_L"), FVector(-28.95f, PW + 3.f, 0.6f), FVector(0.3f, 6.f, 1.2f));
	AddBox(TEXT("Culvert_Pipe_R"), FVector(-27.05f, PW + 3.f, 0.6f), FVector(0.3f, 6.f, 1.2f));
	AddBox(TEXT("Culvert_Pipe_Roof"), FVector(-28.f, PW + 3.f, 1.35f), FVector(2.2f, 6.f, 0.3f));
	AddMapLabel(TEXT("C quvur"), FVector2D(-28.f, PW + 7.f));

	// --- Qo'riqchi minoralari: shimoli-g'arb va shimoli-sharq burchaklarida ---
	// Kuzatuv maydonchasi 5,4 m balandlikda (MOUT minorasi modeliga mos).
	AddBox(TEXT("WatchTower_NW"), FVector(PN - 4.f, -(PW - 4.f), 2.7f), FVector(3.f, 3.f, 5.4f), 0.f, TEXT("Minora"));
	AddBox(TEXT("WatchTower_NE"), FVector(PN - 4.f, PW - 4.f, 2.7f), FVector(3.f, 3.f, 5.4f), 0.f, TEXT("Minora"));

	// --- 4. Bosh bino: shimolda, markazda. 14 x 24 m, balandligi 6 m.
	// Janubiy eshik hovliga, shimoliy orqa eshik shimoliy darvozaga qaragan.
	AddBox(TEXT("Main_NorthWall_A"), FVector(32.f, -6.5f, 3.f), FVector(0.4f, 11.f, 6.f));
	AddBox(TEXT("Main_NorthWall_B"), FVector(32.f, 6.5f, 3.f), FVector(0.4f, 11.f, 6.f));
	AddBox(TEXT("Main_NorthDoorTop"), FVector(32.f, 0.f, 5.f), FVector(0.4f, 2.f, 2.f));
	AddBox(TEXT("Main_SouthWall_A"), FVector(18.f, -6.5f, 3.f), FVector(0.4f, 11.f, 6.f));
	AddBox(TEXT("Main_SouthWall_B"), FVector(18.f, 6.5f, 3.f), FVector(0.4f, 11.f, 6.f));
	AddBox(TEXT("Main_DoorTop"), FVector(18.f, 0.f, 5.f), FVector(0.4f, 2.f, 2.f));
	AddBox(TEXT("Main_WestWall"), FVector(25.f, -12.f, 3.f), FVector(14.f, 0.4f, 6.f));
	AddBox(TEXT("Main_EastWall"), FVector(25.f, 12.f, 3.f), FVector(14.f, 0.4f, 6.f));
	AddBox(TEXT("Main_Roof"), FVector(25.f, 0.f, 6.1f), FVector(14.f, 24.f, 0.2f));
	AddMapLabel(TEXT("Bosh bino"), FVector2D(31.f, -6.f));   // "1. Kodlar" belgisidan chetroqda

	// Tomdagi radar antennasi (trevoga sirenasi ham shu yerda).
	AddBox(TEXT("Radar_Tower"), FVector(28.f, -8.f, 9.f), FVector(2.f, 2.f, 6.f));
	AddBox(TEXT("Radar_Dish"), FVector(28.f, -8.f, 13.f), FVector(5.f, 0.6f, 3.5f), 30.f);

	// Server xonasi: binoning sharqiy qismi (y = 4..12), devorida 1 m lik eshik (x = 24..25).
	AddBox(TEXT("Server_Wall_A"), FVector(21.f, 4.f, 3.f), FVector(6.f, 0.3f, 6.f));
	AddBox(TEXT("Server_Wall_B"), FVector(28.5f, 4.f, 3.f), FVector(7.f, 0.3f, 6.f));
	AddBox(TEXT("Server_DoorTop"), FVector(24.5f, 4.f, 4.f), FVector(1.f, 0.3f, 4.f));

	// Server shkaflari va terminal (missiya maqsadi).
	AddBox(TEXT("Server_Rack_1"), FVector(27.f, 11.2f, 1.f), FVector(1.f, 0.7f, 2.f));
	AddBox(TEXT("Server_Rack_2"), FVector(28.6f, 11.2f, 1.f), FVector(1.f, 0.7f, 2.f));
	AddBox(TEXT("Server_Rack_3"), FVector(30.2f, 11.2f, 1.f), FVector(1.f, 0.7f, 2.f));
	AddBox(TEXT("Server_Terminal"), FVector(22.f, 9.f, 0.6f), FVector(1.f, 1.5f, 1.2f));

	// Bino ichidagi chiroqlar.
	AddLight(TEXT("Light_Hall"), FVector(25.f, -6.f, 5.2f), 60.f);
	AddLight(TEXT("Light_Server"), FVector(25.f, 8.f, 5.2f), 60.f);

	// --- 3. Hovli, o'rta qator: kazarma (g'arb), generator (markaz), kamera xonasi (sharq) ---
	// Kazarma: 8 x 14 m, ichi bo'sh, eshigi janubda (y = -21.8..-19.8), hovliga qaragan.
	AddBox(TEXT("Barracks_North"), FVector(6.f, -22.f, 2.f), FVector(0.3f, 14.f, 4.f));
	AddBox(TEXT("Barracks_South_A"), FVector(-2.f, -25.4f, 2.f), FVector(0.3f, 7.2f, 4.f));
	AddBox(TEXT("Barracks_South_B"), FVector(-2.f, -17.4f, 2.f), FVector(0.3f, 4.8f, 4.f));
	AddBox(TEXT("Barracks_DoorTop"), FVector(-2.f, -20.8f, 3.25f), FVector(0.3f, 2.f, 1.5f));
	AddBox(TEXT("Barracks_West"), FVector(2.f, -29.f, 2.f), FVector(8.f, 0.3f, 4.f));
	AddBox(TEXT("Barracks_East"), FVector(2.f, -15.f, 2.f), FVector(8.f, 0.3f, 4.f));
	AddBox(TEXT("Barracks_Roof"), FVector(2.f, -22.f, 4.1f), FVector(8.f, 14.f, 0.2f));
	AddMapLabel(TEXT("Kazarma"), FVector2D(2.f, -22.f));
	AddLight(TEXT("Light_Barracks"), FVector(2.f, -22.f, 3.8f), 40.f);

	// Generator shiyponi: janub tomoni ochiq, generator ichida (o'chirilsa projektorlar so'nadi).
	AddBox(TEXT("GenShed_North"), FVector(6.f, 0.f, 2.f), FVector(0.3f, 10.f, 4.f));
	AddBox(TEXT("GenShed_West"), FVector(2.f, -5.f, 2.f), FVector(8.f, 0.3f, 4.f));
	AddBox(TEXT("GenShed_East"), FVector(2.f, 5.f, 2.f), FVector(8.f, 0.3f, 4.f));
	AddBox(TEXT("GenShed_Roof"), FVector(2.f, 0.f, 4.1f), FVector(8.f, 10.f, 0.2f));
	AddBox(TEXT("Generator"), FVector(GetGeneratorPosM().X, GetGeneratorPosM().Y, 0.75f), FVector(2.f, 1.5f, 1.5f));
	AddMapLabel(TEXT("Generator"), FVector2D(9.f, 0.f));   // shiypon tepasida, kamera xonasi yozuviga tegmasin

	// Kamera xonasi: 8 x 12 m, eshigi janubda (y = 20..22), ichida navbatchi va monitorlar.
	AddBox(TEXT("CamRoom_North"), FVector(6.f, 22.f, 2.f), FVector(0.3f, 12.f, 4.f));
	AddBox(TEXT("CamRoom_South_A"), FVector(-2.f, 18.f, 2.f), FVector(0.3f, 4.f, 4.f));
	AddBox(TEXT("CamRoom_South_B"), FVector(-2.f, 25.f, 2.f), FVector(0.3f, 6.f, 4.f));
	AddBox(TEXT("CamRoom_DoorTop"), FVector(-2.f, 21.f, 3.25f), FVector(0.3f, 2.f, 1.5f));
	AddBox(TEXT("CamRoom_West"), FVector(2.f, 16.f, 2.f), FVector(8.f, 0.3f, 4.f));
	AddBox(TEXT("CamRoom_East"), FVector(2.f, 28.f, 2.f), FVector(8.f, 0.3f, 4.f));
	AddBox(TEXT("CamRoom_Roof"), FVector(2.f, 22.f, 4.1f), FVector(8.f, 12.f, 0.2f));
	AddBox(TEXT("CamRoom_Desk"), FVector(5.f, 22.f, 0.5f), FVector(1.f, 3.f, 1.f));
	AddMapLabel(TEXT("Kamera xonasi"), FVector2D(2.f, 22.f));
	AddLight(TEXT("Light_CamRoom"), FVector(2.f, 22.f, 3.8f), 40.f);

	// --- Hovli, janubiy qator: garaj (g'arb), yashiklar ombori (sharq) ---
	AddBox(TEXT("Garage"), FVector(-20.f, -22.f, 2.5f), FVector(10.f, 12.f, 5.f), 0.f, TEXT("Garaj"));
	AddBox(TEXT("Truck"), FVector(-22.f, -12.f, 2.45f), FVector(6.5f, 4.1f, 4.9f));   // radarli harbiy yuk mashinasi o'lchami

	AddBox(TEXT("Crate_Depot_1"), FVector(-22.f, 18.f, 1.f), FVector(3.f, 2.f, 2.f));
	AddBox(TEXT("Crate_Depot_2"), FVector(-19.f, 21.5f, 1.f), FVector(2.f, 3.f, 2.f), 10.f);
	AddBox(TEXT("Crate_Depot_3"), FVector(-23.f, 24.f, 0.75f), FVector(2.f, 2.f, 1.5f));
	AddBox(TEXT("Crate_Depot_4"), FVector(-18.f, 26.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddMapLabel(TEXT("Yashiklar"), FVector2D(-21.f, 22.f));

	// Hovlida yashirinish uchun alohida yashiklar.
	AddBox(TEXT("Crate_1"), FVector(-30.f, -12.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddBox(TEXT("Crate_2"), FVector(-29.f, 12.f, 0.75f), FVector(2.f, 1.5f, 1.5f), 15.f);
	AddBox(TEXT("Crate_3"), FVector(-12.f, -4.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddBox(TEXT("Crate_4"), FVector(-4.f, 10.f, 0.75f), FVector(2.f, 1.5f, 1.5f));
	AddBox(TEXT("Crate_5"), FVector(13.f, -20.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddBox(TEXT("Crate_6"), FVector(13.f, 19.f, 0.75f), FVector(2.f, 1.5f, 1.5f));

	// --- Projektorlar: minoralarda aylanib turadi, bino oldi va darvozada qo'zg'almas.
	// Garaj va yashiklar orqasidagi burchaklar qasddan qorong'i qoldirilgan. ---
	if (bNight)
	{
		AddProjector(TEXT("Projector_TowerNW"), FVector(PerimeterNorthM - 4.f, -(PerimeterHalfWidthM - 4.f), 6.2f), 135.f, -14.f, true);
		AddProjector(TEXT("Projector_TowerNE"), FVector(PerimeterNorthM - 4.f, PerimeterHalfWidthM - 4.f, 6.2f), 225.f, -14.f, true);
		AddProjector(TEXT("Projector_MainFront"), FVector(17.5f, 0.f, 5.5f), 180.f, -25.f, false);
		AddProjector(TEXT("Projector_Gate"), FVector(-PerimeterSouthM - 1.f, 0.f, 4.f), 0.f, -20.f, false);
	}

	// --- Kuzatuv kameralari (sekin aylanadi; generator o'chsa yoki navbatchi o'lsa ishlamaydi) ---
	AddCamera(TEXT("Cam_GateB"), FVector(-PerimeterSouthM + 0.5f, 4.5f, 4.f), 180.f, -20.f);       // B darvoza, tashqariga qaragan
	AddCamera(TEXT("Cam_MainEntrance"), FVector(17.6f, -1.6f, 5.f), 180.f, -25.f); // bosh bino eshigi
	AddCamera(TEXT("Cam_Yard"), FVector(-2.3f, 0.f, 4.f), 180.f, -20.f);          // hovli markazi, generator oldi
	AddCamera(TEXT("Cam_NorthGate"), FVector(PerimeterNorthM - 0.5f, -(NorthGateWidthM * 0.5f + 0.5f), 4.f), 180.f, -20.f);   // shimoliy darvoza, ichkariga qaragan

	// --- 5. Vertolyot maydonchasi (shimolda, to'siq tashqarisida, shimoliy darvoza ro'parasida) ---
	AddBox(TEXT("Helipad"), FVector(GetHelipadPosM().X, GetHelipadPosM().Y, 0.07f), FVector(12.f, 12.f, 0.1f), 0.f, TEXT("Vertolyot"));
	AddBox(TEXT("Helipad_H_Left"), FVector(GetHelipadPosM().X, GetHelipadPosM().Y - 1.5f, 0.13f), FVector(4.f, 0.4f, 0.02f));
	AddBox(TEXT("Helipad_H_Right"), FVector(GetHelipadPosM().X, GetHelipadPosM().Y + 1.5f, 0.13f), FVector(4.f, 0.4f, 0.02f));
	AddBox(TEXT("Helipad_H_Mid"), FVector(GetHelipadPosM().X, GetHelipadPosM().Y, 0.13f), FVector(0.4f, 3.f, 0.02f));

	// Kublar ustidan haqiqiy modellar (bRealModels = false bo'lsa, oddiy maket qoladi).
	DressBase();

	// Darajadagi tayyor binolar bilan: faqat perimetr ko'rinadi.
	if (bShowOnlyPerimeter)
	{
		TInlineComponentArray<USceneComponent*> Comps(this);
		for (USceneComponent* Comp : Comps)
		{
			if (!Comp || Comp == RootComponent)
			{
				continue;
			}
			const FString CompName = Comp->GetName();
			const bool bPerimeter = CompName.StartsWith(TEXT("Fence_")) || CompName.StartsWith(TEXT("Culvert_"))
				|| CompName.StartsWith(TEXT("WireNet")) || CompName.Contains(TEXT("zjtmfhciy"));
			if (!bPerimeter)
			{
				Comp->SetVisibility(false);
				Comp->SetHiddenInGame(true);
			}
		}
	}
}

FTransform ABurgutGreybox::GetPlayerSpawnTransform() const
{
	const FRotator Facing(0.f, GetActorRotation().Yaw, 0.f);   // shimolga, bazaga qarab
	if (!bUseLevelEnvironment)
	{
		return FTransform(Facing, ToWorld(FVector(-98.f, 0.f, 7.1f)));
	}

	// Tayyor tog'-manzarada: bazaning janubidagi yo'l ustida, yer balandligini nur bilan topamiz.
	const FVector Above = ToWorld(FVector(StartDistanceM * -1.f, 0.f, 200.f));
	const FVector Below = Above - FVector(0.f, 0.f, 50000.f);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutStartTrace), true, this);
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility, Params))
	{
		return FTransform(Facing, Hit.ImpactPoint + FVector(0.f, 0.f, 110.f));
	}
	return FTransform(Facing, ToWorld(FVector(StartDistanceM * -1.f, 0.f, 5.f)));
}

void ABurgutGreybox::BeginPlay()
{
	Super::BeginPlay();

	ApplyEnvironment();
	StartSelfShots();

	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutShot")))
	{
		// Sinov rejimi: baza qanday qurilganini jurnalga yozamiz.
		int32 Fences = 0;
		for (const FGreyPiece& Piece : GreyPieces)
		{
			Fences += Piece.Name.StartsWith(TEXT("Fence_")) ? 1 : 0;
		}
		UE_LOG(LogTemp, Display, TEXT("BURGUT_BASE %s loc=%s rot=%s greyPieces=%d fences=%d dress=%d"), *GetName(),
			*GetActorLocation().ToString(), *GetActorRotation().ToString(), GreyPieces.Num(), Fences, DressInstances.Num());
		for (const auto& Pair : DressInstances)
		{
			if (Pair.Value)
			{
				UE_LOG(LogTemp, Display, TEXT("BURGUT_DRESS %s inst=%d visible=%d"), *Pair.Key.ToString(), Pair.Value->GetInstanceCount(), Pair.Value->IsVisible() ? 1 : 0);
			}
		}
	}

	if (!HasAuthority())
	{
		return;
	}

	// Yog'ayotgan qor (soqchilarga bog'liq emas).
	if (bSnowStorm)
	{
		FActorSpawnParameters SnowParams;
		SnowParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<ABurgutSnow>(ABurgutSnow::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, SnowParams);
	}

	if (bSpawnGuards)
	{
		bSpawningInitialGuards = true;

		// Tartib saqlash uchun muhim: yangi soqchini faqat oxiriga qo'shing.

		// 1. B darvoza soqchisi.
		const float PN = PerimeterNorthM;
		const float PS = PerimeterSouthM;
		const float PW = PerimeterHalfWidthM;
		SpawnGuard({ FVector(-PS + 5.f, -8.f, 1.f), FVector(-PS + 5.f, 8.f, 1.f) });

		// 2. Ichki perimetr bo'ylab aylanadi (C quvur va A teshik yonidan o'tadi).
		SpawnGuard({ FVector(-PS + 8.f, -(PW - 6.f), 1.f), FVector(PN - 9.f, -(PW - 6.f), 1.f), FVector(PN - 3.f, -(PW - 10.f), 1.f), FVector(PN - 3.f, PW - 10.f, 1.f), FVector(PN - 9.f, PW - 6.f, 1.f), FVector(-PS + 8.f, PW - 6.f, 1.f) });

		// 3. Bosh bino atrofida.
		SpawnGuard({ FVector(16.f, -15.f, 1.f), FVector(16.f, 15.f, 1.f), FVector(35.f, 15.f, 1.f), FVector(35.f, -15.f, 1.f) });

		// 4. Bosh bino ichida, server xonasi eshigi yonidan o'tadi.
		SpawnGuard({ FVector(20.f, -10.f, 1.f), FVector(30.f, -10.f, 1.f), FVector(30.f, 2.f, 1.f), FVector(20.f, 2.f, 1.f) });

		// 5. Hovli bo'ylab: o'rta qator bilan janubiy qator orasida.
		SpawnGuard({ FVector(-8.f, -31.f, 1.f), FVector(-8.f, 31.f, 1.f), FVector(10.f, 31.f, 1.f), FVector(10.f, -31.f, 1.f) });

		// 6-7. Minoralardagi qo'riqchilar: uzoqni ko'radi, joyidan qimirlamaydi.
		SpawnPostGuard(FVector(PN - 4.f, -(PW - 4.f), 6.4f), 135.f, 60.f, 40.f, 12.f);
		SpawnPostGuard(FVector(PN - 4.f, PW - 4.f, 6.4f), 225.f, 60.f, 40.f, 12.f);

		// 8. Kamera navbatchisi (kamera xonasida, eshikka qarab o'tiradi). U o'lsa, kameralar hech kimga ko'rinmaydi.
		CameraOperator = SpawnPostGuard(FVector(3.5f, 22.f, 1.f), 180.f, 30.f, 15.f, 6.f);

		bSpawningInitialGuards = false;
	}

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

	UpdateObjectives(DeltaSeconds, Hero);
}

void ABurgutGreybox::UpdateObjectives(float DeltaSeconds, ABurgutCharacter* Hero)
{
	if (bMissionComplete)
	{
		return;
	}
	UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (Mission && Mission->Phase != EBurgutMissionPhase::Playing)
	{
		return;
	}

	// O'q uzildimi (yuklash shovqindan uziladi).
	const int32 Shots = Mission ? Mission->Stats.ShotsFired : 0;
	const bool bFired = LastShotsFired >= 0 && Shots != LastShotsFired;
	LastShotsFired = Shots;

	const FVector LocalM = ToLocalMeters(Hero->GetActorLocation());
	const FVector2D Pos2D(LocalM.X, LocalM.Y);

	// --- 1. Kodlarni yuklash: terminal yonida E bosib turiladi ---
	if (!bHasCodes)
	{
		const bool bNear = FVector2D::Distance(Pos2D, GetTerminalPosM()) < 2.f && LocalM.Z < 3.f;
		if (UploadProgress > 0.f && (!bNear || bFired))
		{
			UploadProgress = 0.f;
			Hero->ShowStatus(bFired ? BT(TEXT("O'q ovozi - yuklash uzildi, qaytadan boshlang")) : BT(TEXT("Terminaldan uzoqlashdingiz - yuklash uzildi")), 3.f);
			return;
		}

		const APlayerController* PC = Cast<APlayerController>(Hero->GetController());
		if (bNear && PC && PC->IsInputKeyDown(EKeys::E))
		{
			UploadProgress += DeltaSeconds / FMath::Max(1.f, UploadSeconds);
			if (UploadProgress >= 1.f)
			{
				UploadProgress = 1.f;
				bHasCodes = true;
				Hero->ShowStatus(BT(TEXT("Kodlar nusxalandi! Shimoliy darvozadan chiqing - vertolyot chaqiriladi")), 6.f);
			}
		}
		return;
	}

	// --- 2. Evakuatsiya: shimoliy devordan tashqariga chiqqach vertolyot chaqiriladi ---
	if (!bEvacCalled)
	{
		if (LocalM.X > PerimeterNorthM + 0.5f)
		{
			bEvacCalled = true;
			EvacTimer = EvacSeconds;
			Hero->ShowStatus(BTF(TEXT("Vertolyot chaqirildi - %d soniyada keladi. Yashirinib turing!"), FMath::RoundToInt(EvacSeconds)), 5.f);
		}
		return;
	}

	if (EvacTimer > 0.f)
	{
		EvacTimer -= DeltaSeconds;
		if (EvacTimer <= 0.f)
		{
			EvacTimer = 0.f;
			Hero->ShowStatus(BT(TEXT("Vertolyot qo'ndi - maydonchaga boring!")), 4.f);
		}
		return;
	}

	// --- 3. Vertolyot qo'ngan: maydonchaga yetish ---
	if (FVector2D::Distance(Pos2D, GetHelipadPosM()) < 7.f)
	{
		bMissionComplete = true;
		if (Mission)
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

	if (bUseLevelEnvironment)
	{
		// Osmon, tun, tuman va ekspozitsiya darajaning o'zida sozlangan - tegmaymiz.
		for (USpotLightComponent* Spot : Projectors)
		{
			if (Spot)
			{
				Spot->SetVolumetricScatteringIntensity(3.f);
			}
		}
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

		// Tungi bulutlar qop-qora bo'lib ko'rinadi va kartani og'irlashtiradi - yashiramiz.
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->GetClass()->GetName().Contains(TEXT("VolumetricCloud")))
			{
				It->SetActorHiddenInGame(true);
			}
		}

		// Oy nuri: zaif, sovuq ko'kish. Osmon ham shu nurdan to'q ko'k tusga kiradi.
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ADirectionalLight* Moon = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector::ZeroVector, FRotator(-35.f, 120.f, 0.f), Params))
		{
			if (ULightComponent* MoonLight = Moon->GetLightComponent())
			{
				MoonLight->SetMobility(EComponentMobility::Movable);
				MoonLight->SetIntensity(MoonLux);
				MoonLight->SetLightColor(FLinearColor(0.55f, 0.65f, 1.f));
				if (UDirectionalLightComponent* MoonDir = Cast<UDirectionalLightComponent>(MoonLight))
				{
					MoonDir->SetAtmosphereSunLight(true);
					// Osmondagi disk oq oy bo'lib ko'rinsin (aks holda zaif nurda qora nuqta bo'lib qoladi).
					MoonDir->SetAtmosphereSunDiskColorScale(FLinearColor(250.f, 250.f, 260.f));
				}
			}
		}

		// Osmon yorug'ligi (atrofga tarqaladigan nur) - kuchsiz.
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			if (USkyLightComponent* Sky = It->GetLightComponent())
			{
				Sky->SetMobility(EComponentMobility::Movable);
				Sky->SetIntensity(SkyLightIntensity);
			}
		}

		// Ekspozitsiyani qotiramiz: aks holda Unreal qorong'i sahnani o'zi yoritib yuboradi
		// (xuddi telefon kamerasi tunda qilgandek) va tun kunduzga o'xshab qoladi.
		if (APostProcessVolume* Post = World->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			Post->bUnbound = true;
			Post->Priority = 10.f;
			FPostProcessSettings& S = Post->Settings;
			S.bOverride_AutoExposureMethod = true;
			S.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
			S.bOverride_AutoExposureBias = true;
			S.AutoExposureBias = NightExposureEV;
			S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
			S.AutoExposureApplyPhysicalCameraExposure = false;
			// Sovuq, ko'kish tun.
			S.bOverride_WhiteTemp = true;
			S.WhiteTemp = 7800.f;
			S.bOverride_VignetteIntensity = true;
			S.VignetteIntensity = 0.5f;
			// Kuchli harakat xiralashuvi tunda tasvirni loyqalatadi.
			S.bOverride_MotionBlurAmount = true;
			S.MotionBlurAmount = 0.15f;
		}
	}

	// Qor bo'roni: to'q ko'k tuman. Hajmli tuman projektor nurlarini havoda ko'rsatadi.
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
			if (bNight)
			{
				FogComp->SetFogDensity(bSnowStorm ? 0.035f : 0.01f);
				FogComp->SetFogHeightFalloff(0.08f);
				FogComp->SetFogInscatteringColor(FLinearColor(0.012f, 0.018f, 0.032f));
				FogComp->SetVolumetricFog(true);
				FogComp->SetVolumetricFogScatteringDistribution(0.75f);
				FogComp->SetVolumetricFogAlbedo(FColor(220, 230, 255));
				FogComp->SetVolumetricFogExtinctionScale(1.5f);
			}
			else if (bSnowStorm)
			{
				FogComp->SetFogDensity(0.08f);
				FogComp->SetFogHeightFalloff(0.05f);
				FogComp->SetFogInscatteringColor(FLinearColor(0.35f, 0.38f, 0.45f));
			}
		}
	}

	// Projektorlar hajmli tumanda nur ustuni bo'lib ko'rinsin.
	for (USpotLightComponent* Spot : Projectors)
	{
		if (Spot)
		{
			Spot->SetVolumetricScatteringIntensity(bNight ? 3.f : 1.f);
		}
	}
}

// ---------------- O'z-o'zini tekshirish (-BurgutShot) ----------------

void ABurgutGreybox::StartSelfShots()
{
	// O'yin "-BurgutShot" bilan ishga tushirilsa: tepalikdan va hovlidan skrinshot olib, o'zi yopiladi.
	if (!FParse::Param(FCommandLine::Get(), TEXT("BurgutShot")))
	{
		return;
	}

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, [this]()
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("BurgutShot_1_Tepalik.png"), false, false);
	}, 25.f, false);

	FTimerHandle MoveHandle;
	GetWorldTimerManager().SetTimer(MoveHandle, [this]()
	{
		if (APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			// Hovli o'rtasi (garaj va yashiklar orasi), shimoldagi bosh binoga qarab.
			// -BurgutShotPos=X,Y,Z,Yaw (bazaning mahalliy metrlari) bilan boshqa joyni tanlash mumkin.
			FVector ShotPos(-16.f, 2.f, 1.2f);
			float ShotYaw = 0.f;
			FString PosStr;
			if (FParse::Value(FCommandLine::Get(), TEXT("BurgutShotPos="), PosStr, false))
			{
				TArray<FString> Parts;
				PosStr.ParseIntoArray(Parts, TEXT(","));
				if (Parts.Num() >= 3)
				{
					ShotPos = FVector(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]));
				}
				if (Parts.Num() >= 4)
				{
					ShotYaw = FCString::Atof(*Parts[3]);
				}
			}
			Hero->SetActorLocation(ToWorld(ShotPos), false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogTemp, Display, TEXT("BURGUT_SHOTPOS %s local=%s world=%s"), *GetName(), *ShotPos.ToString(), *Hero->GetActorLocation().ToString());
			if (AController* Controller = Hero->GetController())
			{
				Controller->SetControlRotation(FRotator(2.f, GetActorRotation().Yaw + ShotYaw, 0.f));
			}
		}
	}, 28.f, false);

	FTimerHandle Shot2;
	GetWorldTimerManager().SetTimer(Shot2, [this]()
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("BurgutShot_2_Hovli.png"), false, false);
	}, 36.f, false);

	FTimerHandle Quit;
	GetWorldTimerManager().SetTimer(Quit, []()
	{
		FPlatformMisc::RequestExit(false);
	}, 40.f, false);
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

	// Eshik va ustun chiroqlari: yorug'lik doirasining ichki qismida (generator ishlasa).
	if (bGeneratorOn)
	{
		for (const UPointLightComponent* Lamp : StealthLights)
		{
			if (!Lamp)
			{
				continue;
			}
			const FVector LightPos = Lamp->GetComponentLocation();
			if (FVector::Dist(LightPos, WorldPos) > Lamp->AttenuationRadius * 0.55f)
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
	if (!bHasCodes && IsHeroNear(Hero, GetTerminalPosM(), 2.f))
	{
		return UploadProgress > 0.f ? BT(TEXT("[E] bosib turing - kodlar yuklanmoqda")) : BT(TEXT("[E] bosib turing - kodlarni yuklash"));
	}
	if (IsHeroNear(Hero, GetGeneratorPosM(), 2.5f))
	{
		return bGeneratorOn ? BT(TEXT("[E] Generatorni o'chirish")) : BT(TEXT("[E] Generatorni yoqish"));
	}
	return FString();
}

bool ABurgutGreybox::TryInteract(ABurgutCharacter* Hero)
{
	// Terminal: yuklash Tick'da, E bosib turilganda boradi. Bu yerda faqat tugmani "egallaymiz".
	if (!bHasCodes && IsHeroNear(Hero, GetTerminalPosM(), 2.f))
	{
		return true;
	}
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
	// Bezak chiroqlar va yonib turgan derazalar ham shu generatordan quvvat oladi.
	for (UPointLightComponent* Light : AreaLights)
	{
		if (Light)
		{
			Light->SetVisibility(bOn);
		}
	}
	for (UInstancedStaticMeshComponent* Glow : GlowInstances)
	{
		if (Glow)
		{
			Glow->SetVisibility(bOn);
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

	// Kazarmaning janubiy eshigidan chiqadi.
	const FVector Starts[3] = { FVector(-3.f, -26.f, 1.f), FVector(-3.f, -22.f, 1.f), FVector(-3.f, -18.f, 1.f) };
	for (const FVector& Start : Starts)
	{
		if (ABurgutGuard* Guard = SpawnGuard({ Start, FVector(-8.f, 0.f, 1.f), FVector(-30.f, 0.f, 1.f) }))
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
			FBurgutSound::Play(this, EBurgutSfx::Alarm, ToWorld(FVector(28.f, -8.f, 12.f)), 1.f);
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
	OutCheckpoint.WipeTimer = WipeTimer;
	OutCheckpoint.RadioTimer = RadioTimer;
	OutCheckpoint.bEvacCalled = bEvacCalled;
	OutCheckpoint.EvacTimer = EvacTimer;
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
	WipeTimer = Checkpoint.WipeTimer;
	RadioTimer = Checkpoint.RadioTimer;
	bEvacCalled = Checkpoint.bEvacCalled;
	EvacTimer = Checkpoint.EvacTimer;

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
