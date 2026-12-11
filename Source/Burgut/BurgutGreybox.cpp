#include "BurgutGreybox.h"
#include "BurgutDrone.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BurgutText.h"

#include "BurgutCharacter.h"
#include "BurgutGuard.h"
#include "BurgutEnemyBase.h"
#include "BurgutMissionState.h"
#include "BurgutSound.h"
#include "BurgutSnow.h"
#include "BurgutRadar.h"
#include "BurgutForest.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "BurgutAgentRoles.h"
#include "BurgutAgentMind.h"
#include "BurgutTeamSubsystem.h"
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
#include "Misc/App.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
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

	// B: janubiy devordagi 10 m lik asosiy darvoza (Norvegiya yo'li va chiroqlari bo'yicha, y = -27..-17).
	AddBox(TEXT("Fence_South_A"), FVector(-PS, -(PW + 27.f) * 0.5f, 2.f), FVector(0.3f, PW - 27.f, 4.f));
	AddBox(TEXT("Fence_South_B"), FVector(-PS, (PW - 17.f) * 0.5f, 2.f), FVector(0.3f, PW + 17.f, 4.f));
	AddBox(TEXT("GateBooth"), FVector(-PS - 4.f, -31.f, 1.25f), FVector(3.f, 3.f, 2.5f), 0.f, TEXT("B darvoza"));

	// C: sharqiy devor ostidagi qor bosgan drenaj quvuri (x = -28.8..-27.2).
	// Balandligi 1,2 m - faqat cho'kib (C tugmasi) o'tiladi.
	AddBox(TEXT("Fence_East_A"), FVector((-PS - 28.8f) * 0.5f, PW, 2.f), FVector(PS - 28.8f, 0.3f, 4.f));
	AddBox(TEXT("Fence_East_B"), FVector((PN - 27.2f) * 0.5f, PW, 2.f), FVector(PN + 27.2f, 0.3f, 4.f));
	// Panjara bo'shlig'ining tepasi (tunnel tomidan yuqorida). Tunnelning o'zi BeginPlay'da, yer sathiga qarab quriladi.
	AddBox(TEXT("Culvert_Top"), FVector(-28.f, PW, 2.75f), FVector(1.6f, 0.2f, 2.5f));

	// --- Qo'riqchi minoralari: shimoli-g'arb va shimoli-sharq burchaklarida ---
	// Kuzatuv maydonchasi 5,4 m balandlikda (MOUT minorasi modeliga mos).
	AddBox(TEXT("WatchTower_NW"), FVector(36.3f, -67.5f, 4.7f), FVector(3.f, 3.f, 9.4f), 0.f, TEXT("Minora"));
	AddBox(TEXT("WatchTower_NE"), FVector(36.3f, 67.5f, 4.7f), FVector(3.f, 3.f, 9.4f), 0.f, TEXT("Minora"));

	// --- 4. Bosh bino: shimolda, markazda. 14 x 24 m, balandligi 6 m.
	// Janubiy eshik hovliga, shimoliy orqa eshik shimoliy darvozaga qaragan.
	AddBox(TEXT("Main_NorthWall_A"), FVector(41.3f, -16.25f, 3.f), FVector(0.4f, 30.5f, 6.f));
	AddBox(TEXT("Main_NorthWall_B"), FVector(41.3f, 16.25f, 3.f), FVector(0.4f, 30.5f, 6.f));
	AddBox(TEXT("Main_NorthDoorTop"), FVector(41.3f, 0.f, 5.f), FVector(0.4f, 2.f, 2.f));
	AddBox(TEXT("Main_SouthWall_A"), FVector(22.3f, -16.25f, 3.f), FVector(0.4f, 30.5f, 6.f));
	AddBox(TEXT("Main_SouthWall_B"), FVector(22.3f, 16.25f, 3.f), FVector(0.4f, 30.5f, 6.f));
	AddBox(TEXT("Main_DoorTop"), FVector(22.3f, 0.f, 5.f), FVector(0.4f, 2.f, 2.f));
	AddBox(TEXT("Main_WestWall"), FVector(31.8f, -31.5f, 3.f), FVector(19.f, 0.4f, 6.f));
	AddBox(TEXT("Main_EastWall"), FVector(31.8f, 31.5f, 3.f), FVector(19.f, 0.4f, 6.f));
	AddBox(TEXT("Main_Roof"), FVector(31.8f, 0.f, 6.1f), FVector(19.f, 63.f, 0.2f));
	AddMapLabel(TEXT("Bosh bino"), FVector2D(31.f, -6.f));   // "1. Kodlar" belgisidan chetroqda

	// Tomdagi radar antennasi (trevoga sirenasi ham shu yerda).
	AddBox(TEXT("Radar_Tower"), FVector(28.f, -8.f, 9.f), FVector(2.f, 2.f, 6.f));
	AddBox(TEXT("Radar_Dish"), FVector(28.f, -8.f, 13.f), FVector(5.f, 0.6f, 3.5f), 30.f);

	// Server xonasi: binoning sharqiy qismi (y = 4..12), devorida 1 m lik eshik (x = 24..25).
	AddBox(TEXT("Server_Wall_A"), FVector(25.65f, 15.f, 3.f), FVector(6.7f, 0.3f, 6.f));
	AddBox(TEXT("Server_Wall_B"), FVector(31.f, 15.f, 3.f), FVector(2.f, 0.3f, 6.f));
	AddBox(TEXT("Server_DoorTop"), FVector(29.5f, 15.f, 4.f), FVector(1.f, 0.3f, 4.f));
	AddBox(TEXT("Server_Wall_C"), FVector(32.f, 23.25f, 3.f), FVector(0.3f, 16.5f, 6.f));

	// Server shkaflari va terminal (missiya maqsadi).
	AddBox(TEXT("Server_Rack_1"), FVector(31.3f, 18.5f, 1.f), FVector(0.7f, 1.f, 2.f));
	AddBox(TEXT("Server_Rack_2"), FVector(31.3f, 20.1f, 1.f), FVector(0.7f, 1.f, 2.f));
	AddBox(TEXT("Server_Rack_3"), FVector(31.3f, 21.7f, 1.f), FVector(0.7f, 1.f, 2.f));
	AddBox(TEXT("Server_Terminal"), FVector(24.f, 28.f, 0.6f), FVector(1.f, 1.5f, 1.2f));

	// Bino ichidagi chiroqlar.
	AddLight(TEXT("Light_Hall"), FVector(25.f, -6.f, 5.2f), 60.f);
	AddLight(TEXT("Light_Server"), FVector(27.f, 23.f, 5.2f), 60.f);

	// --- 3. Hovli, o'rta qator: kazarma (g'arb), generator (markaz), kamera xonasi (sharq) ---
	// Kazarma: 8 x 14 m, ichi bo'sh, eshigi janubda (y = -21.8..-19.8), hovliga qaragan.
	AddBox(TEXT("Barracks_North"), FVector(8.15f, -43.5f, 2.f), FVector(0.3f, 30.f, 4.f));
	AddBox(TEXT("Barracks_South_A"), FVector(-6.15f, -51.5f, 2.f), FVector(0.3f, 14.f, 4.f));
	AddBox(TEXT("Barracks_South_B"), FVector(-6.15f, -35.5f, 2.f), FVector(0.3f, 14.f, 4.f));
	AddBox(TEXT("Barracks_DoorTop"), FVector(-6.15f, -43.5f, 3.25f), FVector(0.3f, 2.f, 1.5f));
	AddBox(TEXT("Barracks_West"), FVector(1.f, -58.5f, 2.f), FVector(14.3f, 0.3f, 4.f));
	AddBox(TEXT("Barracks_East"), FVector(1.f, -28.5f, 2.f), FVector(14.3f, 0.3f, 4.f));
	AddBox(TEXT("Barracks_Roof"), FVector(1.f, -43.5f, 4.1f), FVector(14.3f, 30.f, 0.2f));
	AddMapLabel(TEXT("Kazarma"), FVector2D(1.f, -43.5f));
	AddLight(TEXT("Light_Barracks"), FVector(1.f, -43.5f, 3.8f), 40.f);
	// Ofitser stoli: server paroli shu yerda ([E] bilan olinadi).
	AddBox(TEXT("OfficerDesk"), FVector(6.5f, -56.5f, 0.4f), FVector(0.8f, 1.4f, 0.8f));

	// Generator shiyponi: janub tomoni ochiq, generator ichida (o'chirilsa projektorlar so'nadi).
	AddBox(TEXT("GenShed_North"), FVector(8.15f, 0.f, 2.f), FVector(0.3f, 25.5f, 4.f));
	AddBox(TEXT("GenShed_West"), FVector(1.f, -12.75f, 2.f), FVector(14.3f, 0.3f, 4.f));
	AddBox(TEXT("GenShed_East"), FVector(1.f, 12.75f, 2.f), FVector(14.3f, 0.3f, 4.f));
	AddBox(TEXT("GenShed_Roof"), FVector(1.f, 0.f, 4.1f), FVector(14.3f, 25.5f, 0.2f));
	AddBox(TEXT("Generator"), FVector(GetGeneratorPosM().X, GetGeneratorPosM().Y, 0.75f), FVector(2.f, 1.5f, 1.5f));
	AddMapLabel(TEXT("Generator"), FVector2D(4.f, 6.f));   // shiypon tepasida, kamera xonasi yozuviga tegmasin

	// Kamera xonasi: 8 x 12 m, eshigi janubda (y = 20..22), ichida navbatchi va monitorlar.
	AddBox(TEXT("CamRoom_North"), FVector(8.15f, 43.5f, 2.f), FVector(0.3f, 30.f, 4.f));
	AddBox(TEXT("CamRoom_South_A"), FVector(-6.3f, 35.5f, 2.f), FVector(0.3f, 14.f, 4.f));
	AddBox(TEXT("CamRoom_South_B"), FVector(-6.3f, 51.5f, 2.f), FVector(0.3f, 14.f, 4.f));
	AddBox(TEXT("CamRoom_DoorTop"), FVector(-6.3f, 43.5f, 3.25f), FVector(0.3f, 2.f, 1.5f));
	AddBox(TEXT("CamRoom_West"), FVector(1.f, 28.5f, 2.f), FVector(14.5f, 0.3f, 4.f));
	AddBox(TEXT("CamRoom_East"), FVector(1.f, 58.5f, 2.f), FVector(14.5f, 0.3f, 4.f));
	AddBox(TEXT("CamRoom_Roof"), FVector(1.f, 43.5f, 4.1f), FVector(14.5f, 30.f, 0.2f));
	AddBox(TEXT("CamRoom_Desk"), FVector(4.8f, 48.1f, 0.5f), FVector(1.35f, 6.2f, 1.f));
	AddMapLabel(TEXT("Kamera xonasi"), FVector2D(1.f, 43.5f));
	AddLight(TEXT("Light_CamRoom"), FVector(1.f, 43.5f, 3.8f), 40.f);

	// --- Hovli, janubiy qator: garaj (g'arb), yashiklar ombori (sharq) ---
	AddBox(TEXT("Garage"), FVector(-29.f, -43.5f, 2.5f), FVector(13.7f, 30.f, 5.f), 0.f, TEXT("Garaj"));
	AddBox(TEXT("Truck"), FVector(-29.f, -51.f, 2.45f), FVector(6.5f, 4.1f, 4.9f));   // radarli harbiy yuk mashinasi, garaj ichida

	AddBox(TEXT("Crate_Depot_1"), FVector(-32.f, 39.f, 1.f), FVector(3.f, 2.f, 2.f));
	AddBox(TEXT("Crate_Depot_2"), FVector(-29.f, 42.5f, 1.f), FVector(2.f, 3.f, 2.f), 10.f);
	AddBox(TEXT("Crate_Depot_3"), FVector(-33.f, 45.f, 0.75f), FVector(2.f, 2.f, 1.5f));
	AddBox(TEXT("Crate_Depot_4"), FVector(-28.f, 47.f, 0.6f), FVector(1.2f, 1.2f, 1.2f));
	AddMapLabel(TEXT("Yashiklar"), FVector2D(-31.f, 43.f));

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
		AddProjector(TEXT("Projector_TowerNW"), FVector(36.3f, -67.5f, 10.2f), 118.f, -14.f, true);
		AddProjector(TEXT("Projector_TowerNE"), FVector(36.3f, 67.5f, 10.2f), 242.f, -14.f, true);
		AddProjector(TEXT("Projector_MainFront"), FVector(21.f, 0.f, 7.f), 180.f, -25.f, false);
		AddProjector(TEXT("Projector_Gate"), FVector(-PerimeterSouthM - 1.f, -22.f, 4.f), 0.f, -20.f, false);
	}

	// --- Kuzatuv kameralari (sekin aylanadi; generator o'chsa yoki navbatchi o'lsa ishlamaydi) ---
	AddCamera(TEXT("Cam_GateB"), FVector(-53.f, -14.2f, 3.6f), 180.f, -20.f);       // B darvoza, tashqariga qaragan
	AddCamera(TEXT("Cam_MainEntrance"), FVector(21.5f, -3.8f, 4.8f), 180.f, -25.f); // bosh bino eshigi
	AddCamera(TEXT("Cam_Yard"), FVector(-6.7f, -9.2f, 4.4f), 180.f, -20.f);          // hovli markazi, generator oldi
	AddCamera(TEXT("Cam_NorthGate"), FVector(53.9f, -12.8f, 4.f), 180.f, -20.f);   // shimoliy darvoza, ichkariga qaragan
	AddCamera(TEXT("Cam_ServerRoom"), FVector(31.4f, 24.5f, 3.5f), 158.f, -20.f);   // server xonasi, terminalga qaragan

	// --- 5. Vertolyot maydonchasi (shimolda, to'siq tashqarisida, shimoliy darvoza ro'parasida) ---
	AddBox(TEXT("Helipad"), FVector(GetHelipadPosM().X, GetHelipadPosM().Y, 0.07f), FVector(12.f, 12.f, 0.1f), 0.f, TEXT("Dushman vertolyoti"));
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
			// O'yin obyektlari ko'rinib turadi (hozircha kulrang kub, keyin modellar bilan almashadi).
			const bool bProp = CompName.StartsWith(TEXT("Generator")) || CompName.StartsWith(TEXT("Server_Terminal"))
				|| CompName.StartsWith(TEXT("Server_Rack")) || CompName.StartsWith(TEXT("OfficerDesk"));
			// Ko'rinmas, lekin oyoq osti kerak: hovli yeri va minora kabinasining poli.
			const bool bKeepCollision = CompName.StartsWith(TEXT("Ground_Yard")) || CompName.StartsWith(TEXT("WatchTower"));
			if (!bPerimeter && !bProp)
			{
				Comp->SetVisibility(false);
				Comp->SetHiddenInGame(true);
				if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Comp))
				{
					// Ko'rinadigan Norvegiya binolarining o'z to'qnashuvi bor - yashirin kublar "ko'rinmas devor" bo'lmasin.
					Prim->SetCollisionEnabled(bKeepCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
				}
			}
		}
	}

	// Evakuatsiya nuqtasi belgilari (perimetr filtridan keyin - yashirilib qolmasin).
	BuildEvacMarker();
}

// ---------------- Evakuatsiya nuqtasi ----------------

FVector ABurgutGreybox::GroundLocalM(float WorldXM, float WorldYM, float UpM) const
{
	const UWorld* World = GetWorld();
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutGroundTrace), false, this);
	const FVector Start(WorldXM * 100.f, WorldYM * 100.f, 80000.f);
	const FVector End(WorldXM * 100.f, WorldYM * 100.f, -20000.f);
	FVector Local = ToLocalMeters(FVector(WorldXM * 100.f, WorldYM * 100.f, GetActorLocation().Z));
	Local.Z = UpM;
	if (World && World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params))
	{
		Local.Z = ToLocalMeters(Hit.ImpactPoint).Z + UpM;
	}
	return Local;
}

FVector ABurgutGreybox::GetEvacWorldLocation() const
{
	FVector World = ToWorld(FVector(EvacPosM.X, EvacPosM.Y, 0.f));
	if (bEvacGroundFound)
	{
		World.Z = EvacGroundZ;
	}
	return World;
}

float ABurgutGreybox::GetEvacDistanceM(const FVector& WorldPos) const
{
	const FVector Evac = GetEvacWorldLocation();
	return FVector2D::Distance(FVector2D(WorldPos.X, WorldPos.Y), FVector2D(Evac.X, Evac.Y)) / 100.f;
}

void ABurgutGreybox::BuildEvacMarker()
{
	// Qizil signal mash'alasi: kodlar olingach yonadi va milt-milt qiladi.
	EvacFlare = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("Evac_Flare")));
	EvacFlare->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	EvacFlare->SetupAttachment(RootComponent);
	EvacFlare->SetRelativeLocation(FVector(EvacPosM.X, EvacPosM.Y, 0.6f) * 100.f);
	EvacFlare->SetIntensityUnits(ELightUnits::Candelas);
	EvacFlare->SetIntensity(0.f);
	EvacFlare->SetAttenuationRadius(2500.f);
	EvacFlare->SetLightColor(FLinearColor(1.f, 0.12f, 0.05f));
	EvacFlare->SetCastShadows(false);
	EvacFlare->SetVisibility(false);
	EvacFlare->RegisterComponent();

	// Qo'nayotgan vertolyotning pastga qaragan projektori.
	EvacHeliLight = NewObject<USpotLightComponent>(this, MakeUniqueObjectName(this, USpotLightComponent::StaticClass(), TEXT("Evac_HeliLight")));
	EvacHeliLight->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	EvacHeliLight->SetupAttachment(RootComponent);
	EvacHeliLight->SetRelativeLocation(FVector(EvacPosM.X, EvacPosM.Y, 30.f) * 100.f);
	EvacHeliLight->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	EvacHeliLight->SetIntensityUnits(ELightUnits::Candelas);
	EvacHeliLight->SetIntensity(20000.f);
	EvacHeliLight->SetAttenuationRadius(6000.f);
	EvacHeliLight->SetInnerConeAngle(10.f);
	EvacHeliLight->SetOuterConeAngle(18.f);
	EvacHeliLight->SetVolumetricScatteringIntensity(4.f);
	EvacHeliLight->SetLightColor(FLinearColor(0.85f, 0.92f, 1.f));
	EvacHeliLight->SetVisibility(false);
	EvacHeliLight->RegisterComponent();
}

void ABurgutGreybox::UpdateEvacMarker(float DeltaSeconds)
{
	if (!EvacFlare || !EvacHeliLight)
	{
		return;
	}
	const bool bFlare = bHasCodes && !bMissionComplete;
	EvacFlare->SetVisibility(bFlare);
	if (bFlare)
	{
		// Mash'ala: notekis milt-milt.
		FlareTime += DeltaSeconds;
		const float Flicker = 0.75f + 0.15f * FMath::Sin(FlareTime * 23.f) + 0.10f * FMath::Sin(FlareTime * 61.f + 1.3f);
		EvacFlare->SetIntensity(1500.f * Flicker);
	}

	// Vertolyot kelayotganda projektor tepada aylanib yaqinlashadi, qo'ngach - maydonchani yoritadi.
	const bool bHeli = bEvacCalled && !bMissionComplete && EvacTimer < 15.f;
	EvacHeliLight->SetVisibility(bHeli);
	if (bHeli)
	{
		const float Arrive = FMath::Clamp(EvacTimer / 15.f, 0.f, 1.f);   // 1 = uzoqda, 0 = qo'ndi
		const float Angle = FlareTime * 0.6f;
		const FVector Offset(FMath::Cos(Angle) * 60.f * Arrive, FMath::Sin(Angle) * 60.f * Arrive, 12.f + 40.f * Arrive);
		FVector Base = ToLocalMeters(GetEvacWorldLocation());
		EvacHeliLight->SetRelativeLocation((Base + Offset) * 100.f);
		EvacHeliLight->SetRelativeRotation((-Offset).Rotation());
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

	// Evakuatsiya nuqtasining yer sathini topamiz (tog'-manzarada yer notekis).
	{
		const FVector EvacXY = ToWorld(FVector(EvacPosM.X, EvacPosM.Y, 0.f));
		const FVector GroundM = GroundLocalM(EvacXY.X / 100.f, EvacXY.Y / 100.f, 0.f);
		EvacGroundZ = ToWorld(GroundM).Z;
		bEvacGroundFound = true;
		if (EvacFlare)
		{
			EvacFlare->SetRelativeLocation((GroundM + FVector(0.f, 0.f, 0.6f)) * 100.f);
		}
	}

	// -BurgutPassive: o'yin sinov rejimida boshlanadi (F9 bilan ham yoqiladi/o'chiriladi).
	UBurgutTeamSubsystem::bTestIgnoreHeroes = FParse::Param(FCommandLine::Get(), TEXT("BurgutPassive"));
	UE_LOG(LogTemp, Display, TEXT("BURGUT_TESTMODE boshlanishda=%d"), UBurgutTeamSubsystem::bTestIgnoreHeroes ? 1 : 0);

	// C yo'l: drenaj tunneli (yer sathi notekis - shuning uchun o'yin boshida quriladi).
	BuildDrainTunnel();
	// Binolar ichi: jihozlar (bino pollari va stollar sathi nur bilan topiladi).
	DressCameraRoom();

	// Radar posti (bo'lsa): uni o'chirmaguncha vertolyot chaqirib bo'lmaydi.
	for (TActorIterator<ABurgutRadar> It(GetWorld()); It; ++It)
	{
		Radar = *It;
		break;
	}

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
		for (TActorIterator<APawn> PIt(GetWorld()); PIt; ++PIt)
		{
			const FVector L = ToLocalMeters(PIt->GetActorLocation());
			UE_LOG(LogTemp, Display, TEXT("BURGUT_PAWN %s class=%s x %.1f y %.1f"), *PIt->GetName(), *PIt->GetClass()->GetName(), L.X, L.Y);
		}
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

	// Sinov rejimi: -BurgutNoGuards - soqchisiz (mexanikani alohida tekshirish uchun).
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutNoGuards")))
	{
		bSpawnGuards = false;
	}

	if (bSpawnGuards)
	{
		bSpawningInitialGuards = true;

		// Tartib saqlash uchun muhim: yangi soqchini faqat oxiriga qo'shing.

		// 1. B darvoza soqchisi.
		const float PN = PerimeterNorthM;
		const float PS = PerimeterSouthM;
		const float PW = PerimeterHalfWidthM;
		SpawnGuard({ FVector(-PS + 5.f, -29.f, 1.f), FVector(-PS + 5.f, -15.f, 1.f) });

		// 2. Ichki perimetr bo'ylab aylanadi (C quvur va A teshik yonidan o'tadi).
		const TArray<FVector> PerimeterRoute = { FVector(-PS + 8.f, -(PW - 6.f), 1.f), FVector(PN - 9.f, -(PW - 6.f), 1.f), FVector(PN - 3.f, -(PW - 10.f), 1.f), FVector(PN - 3.f, PW - 10.f, 1.f), FVector(PN - 9.f, PW - 6.f, 1.f), FVector(-PS + 8.f, PW - 6.f, 1.f) };
		ABurgutGuard* PerimeterLeader = SpawnGuard(PerimeterRoute);

		// 3. Bosh bino atrofida.
		SpawnGuard({ FVector(19.f, -34.f, 1.f), FVector(19.f, 34.f, 1.f), FVector(44.f, 34.f, 1.f), FVector(44.f, -34.f, 1.f) });

		// 4. Bosh bino ichida, server xonasi eshigi yonidan o'tadi.
		SpawnGuard({ FVector(24.f, 0.f, 1.f), FVector(29.f, 0.f, 1.f), FVector(29.f, 13.f, 1.f), FVector(29.f, -28.f, 1.f) });

		// 5. Hovli bo'ylab: o'rta qator bilan janubiy qator orasida.
		SpawnGuard({ FVector(-10.f, -26.f, 1.f), FVector(-10.f, 26.f, 1.f), FVector(-18.f, 26.f, 1.f), FVector(-18.f, -26.f, 1.f) });

		// 6-7. Minoralardagi qo'riqchilar: uzoqni ko'radi, joyidan qimirlamaydi.
		SpawnPostGuard(FVector(36.3f, -67.5f, 10.4f), 118.f, 60.f, 40.f, 12.f);
		SpawnPostGuard(FVector(36.3f, 67.5f, 10.4f), 242.f, 60.f, 40.f, 12.f);

		// 8. Kamera navbatchisi (kamera xonasida, eshikka qarab o'tiradi). U o'lsa, kameralar hech kimga ko'rinmaydi.
		CameraOperator = SpawnPostGuard(FVector(3.4f, 47.6f, 1.f), 0.f, 30.f, 15.f, 6.f);   // kreslo oldida, monitorlarga qarab
		if (ABurgutGuard* Op = CameraOperator.Get())
		{
			// Tinch paytda qurolsiz: miltiq pult stolining chap chetida yotadi (trevogada oladi).
			const float DeskZ = InteriorFloorZ(4.95f, 46.2f, 2.6f);
			Op->SetDeskWeapon(ToWorld(FVector(4.95f, 46.2f, DeskZ + 0.04f)), GetActorRotation() + FRotator(0.f, 80.f, 90.f));
			Op->SetSeated(true);
		}

		// 9-10. Evakuatsiya yo'lidagi patrullar (faqat tog'-manzarada; nuqtalar dunyo metrlarida,
		// yo'laklari ABurgutForest::ClearLanesM da daraxtsiz qoldirilgan).
		if (bUseLevelEnvironment)
		{
			// 9. O'rmon ichidagi ochiq joyda, bazadan 300 m shimolda.
			SpawnGuard({ GroundLocalM(-30.f, 250.f, 1.f), GroundLocalM(90.f, 360.f, 1.f) });
			// 10. Fyord qirg'og'ida, evakuatsiya nuqtasidan ~110 m narida.
			SpawnGuard({ GroundLocalM(190.f, 460.f, 1.f), GroundLocalM(250.f, 430.f, 1.f) });
		}

		// 11. Radar posti qo'riqchisi: boshqaruv paneli yonida, baza tomonga qarab turadi.
		if (ABurgutRadar* R = Radar.Get())
		{
			const FVector Post = R->GetGuardPostWorldLocation();
			const float WorldYaw = 180.f;   // -X: baza tomon
			SpawnPostGuard(GroundLocalM(Post.X / 100.f, Post.Y / 100.f, 1.f), WorldYaw - GetActorRotation().Yaw, 70.f, 30.f, 10.f);
		}

		// 12. Perimetr patrulining sherigi (juft patrul): 2-soqchining ortidan yuradi.
		// Bittasini jim yo'q qilsangiz, ikkinchisi ~6 soniyada sezib, qidira boshlaydi.
		if (PerimeterLeader)
		{
			if (ABurgutGuard* PerimeterFollower = SpawnGuard(PerimeterRoute))
			{
				PerimeterFollower->SetActorLocation(PerimeterLeader->GetActorLocation() - PerimeterLeader->GetActorForwardVector() * 260.f);
				PerimeterFollower->SetPartner(PerimeterLeader, true);
				PerimeterLeader->SetPartner(PerimeterFollower, false);
			}
		}

		// 13. Radar atrofini aylanuvchi patrul: postdagi qo'riqchi bilan birga radarni qo'riqlaydi.
		if (ABurgutRadar* R = Radar.Get())
		{
			TArray<FVector> RadarRouteM;
			for (const FVector& P : R->GetPatrolRouteWorld())
			{
				RadarRouteM.Add(GroundLocalM(P.X / 100.f, P.Y / 100.f, 1.f));
			}
			SpawnGuard(RadarRouteM);
		}

		bSpawningInitialGuards = false;

		// BurgutAI sinovi: umumiy AI'dan meros olgan yangi dushman hovlida 5-soqchi yo'lagida, teskari tomondan patrul qiladi.
		// (SpawnedGuards ga qo'shilmaydi: saqlash tizimi faqat eski soqchilarni sanaydi.)
		// Faqat -BurgutAITest bilan: aks holda bu sinov dushmani (Swat kiyimisiz oq Manny) missiyada ko'rinib qoladi.
		if (bSpawnBurgutAITest && FParse::Param(FCommandLine::Get(), TEXT("BurgutAITest")))
		{
			if (UClass* EnemyClass = LoadClass<ABurgutEnemyBase>(nullptr, TEXT("/BurgutAI/Agents/Dushmanlar/BP_Dushman_Soqchi.BP_Dushman_Soqchi_C")))
			{
				const TArray<FVector> RouteM = { FVector(-18.f, 26.f, 1.f), FVector(-18.f, -26.f, 1.f), FVector(-10.f, -26.f, 1.f), FVector(-10.f, 26.f, 1.f) };
				TArray<FVector> Route;
				for (const FVector& PM : RouteM)
				{
					Route.Add(ToWorld(PM));
				}
				FActorSpawnParameters AIParams;
				AIParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
				const FVector Facing = (Route[1] - Route[0]).GetSafeNormal2D();
				if (ABurgutEnemyBase* Enemy = GetWorld()->SpawnActor<ABurgutEnemyBase>(EnemyClass, Route[0], Facing.Rotation(), AIParams))
				{
					Enemy->SetPatrolPoints(Route);
				}
			}
		}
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

	// Sinov rejimi: kadr vaqtlarini yig'ish.
	if (bFpsSampling)
	{
		FpsAccum += FApp::GetDeltaTime();
		FpsWorst = FMath::Max(FpsWorst, FApp::GetDeltaTime());
		++FpsFrames;
	}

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

	UpdateEvacMarker(DeltaSeconds);

	ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Hero || Hero->IsDead())
	{
		return;
	}

	// Sinov rejimi: qahramonni berilgan yo'nalishda yurgizish.
	if (!TestMoveDir.IsNearlyZero())
	{
		Hero->AddMovementInput(TestMoveDir, 1.f);
	}

	// Qahramon yorug'likdami - soqchilar ko'rish masofasi shunga bog'liq.
	Hero->SetLit(IsPointLit(Hero->GetActorLocation(), Hero));

	UpdateCameras(DeltaSeconds, Hero);
	UpdateRadioCheck(DeltaSeconds, Hero);
	UpdateReinforcements(DeltaSeconds, Hero);
	UpdateShiftChange(DeltaSeconds);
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

	// --- C yo'l: tunnel og'zidagi panjarani kesish (E bosib turiladi, 5 s) ---
	if (!bGrateCut && GrateComp)
	{
		const bool bNearGrate = FVector2D::Distance(Pos2D, GratePosM) < 2.f;
		if (GrateProgress > 0.f && !bNearGrate)
		{
			GrateProgress = 0.f;
			Hero->ShowStatus(BT(TEXT("Panjaradan uzoqlashdingiz - kesish uzildi")), 2.f);
		}
		const APlayerController* GratePC = Cast<APlayerController>(Hero->GetController());
		if (bNearGrate && GratePC && (GratePC->IsInputKeyDown(EKeys::E) || bTestHoldE))
		{
			GrateProgress += DeltaSeconds / 5.f;
			GrateSoundTimer -= DeltaSeconds;
			if (GrateSoundTimer <= 0.f)
			{
				GrateSoundTimer = 0.7f;
				FBurgutSound::Play(this, EBurgutSfx::Knife, ToWorld(FVector(GratePosM.X, GratePosM.Y, 0.6f)), 0.35f, true);   // arra ovozi (sekin)
			}
			if (GrateProgress >= 1.f)
			{
				GrateProgress = 0.f;
				SetGrateCut(true);
				Hero->ShowStatus(BT(TEXT("Panjara kesildi. Cho'kib (C) tunnel orqali bazaga kiring")), 4.f);
			}
			return;
		}
	}

	// --- Radar posti: boshqaruv panelida E bosib turiladi (istalgan paytda qilish mumkin) ---
	RadarNagTimer = FMath::Max(0.f, RadarNagTimer - DeltaSeconds);
	PasswordNagTimer = FMath::Max(0.f, PasswordNagTimer - DeltaSeconds);
	if (ABurgutRadar* R = Radar.Get())
	{
		if (!R->IsDisabled())
		{
			const bool bNearPanel = IsHeroNearRadarPanel(Hero);
			if (RadarProgress > 0.f && (!bNearPanel || bFired))
			{
				RadarProgress = 0.f;
				Hero->ShowStatus(bFired ? BT(TEXT("O'q ovozi - radarni o'chirish uzildi")) : BT(TEXT("Paneldan uzoqlashdingiz - radarni o'chirish uzildi")), 3.f);
			}
			const APlayerController* RadarPC = Cast<APlayerController>(Hero->GetController());
			if (bNearPanel && RadarPC && (RadarPC->IsInputKeyDown(EKeys::E) || bTestHoldE))
			{
				RadarProgress += DeltaSeconds / FMath::Max(1.f, RadarSabotageSeconds);
				if (RadarProgress >= 1.f)
				{
					RadarProgress = 0.f;
					R->SetDisabled(true);
					Hero->ShowStatus(bHasCodes ? BT(TEXT("Radar o'chirildi! Endi evakuatsiya nuqtasiga boring"))
						: BT(TEXT("Radar o'chirildi! Endi server xonasidan kodlarni oling")), 5.f);
				}
				return;
			}
		}
	}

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
			if (!bHasPassword)
			{
				if (PasswordNagTimer <= 0.f)
				{
					PasswordNagTimer = 4.f;
					Hero->ShowStatus(BT(TEXT("Terminal parol so'rayapti. Parol ofitserda - kazarmani tekshiring")), 4.f);
				}
				return;
			}
			UploadProgress += DeltaSeconds / FMath::Max(1.f, UploadSeconds);
			if (UploadProgress >= 1.f)
			{
				UploadProgress = 1.f;
				bHasCodes = true;
				Hero->ShowStatus(IsRadarDisabled() ? BT(TEXT("Kodlar nusxalandi! Shimoliy darvozadan chiqib, fyord bo'yidagi evakuatsiya nuqtasiga boring"))
					: BT(TEXT("Kodlar nusxalandi! Endi radar postini ishdan chiqaring, keyin evakuatsiya nuqtasiga boring")), 7.f);
			}
		}
		return;
	}

	// --- 2. Evakuatsiya: fyord bo'yidagi nuqtaga yetganda vertolyot chaqiriladi ---
	const float EvacDistM = GetEvacDistanceM(Hero->GetActorLocation());
	if (!bEvacCalled)
	{
		if (EvacDistM < EvacCallRadiusM && !IsRadarDisabled())
		{
			if (RadarNagTimer <= 0.f)
			{
				RadarNagTimer = 8.f;
				Hero->ShowStatus(BT(TEXT("Radar ishlayapti - vertolyotni urib tushirishadi! Avval radar postini ishdan chiqaring")), 5.f);
			}
		}
		else if (EvacDistM < EvacCallRadiusM)
		{
			bEvacCalled = true;
			EvacTimer = EvacSeconds;
			Hero->ShowStatus(BTF(TEXT("Evakuatsiya nuqtasi. Vertolyot chaqirildi - %d soniyada keladi. Yashirinib turing!"), FMath::RoundToInt(EvacSeconds)), 6.f);
		}
		return;
	}

	if (EvacTimer > 0.f)
	{
		EvacTimer -= DeltaSeconds;
		if (EvacTimer <= 0.f)
		{
			EvacTimer = 0.f;
			Hero->ShowStatus(BT(TEXT("Vertolyot qo'ndi - bortga chiqing!")), 4.f);
		}
		return;
	}

	// --- 3. Vertolyot qo'ngan: bortga chiqish ---
	if (EvacDistM < EvacBoardRadiusM)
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

	// -BurgutFpsTest: o'rmonda FPS o'lchash va sozlamalarni birma-bir sinash (natija: FPS_TEST).
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutFpsTest")))
	{
		StartFpsTest();
		return;
	}

	// -BurgutWallTest: qahramon har bir bino eshigi va devoriga yurgiziladi (natija: WALL_TEST).
	// -BurgutMapShot: xaritani ochib, skrinshot olish (Saved/MapShot.png).
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutMapShot")))
	{
		FTimerHandle H1, H2, H3;
		if (FParse::Param(FCommandLine::Get(), TEXT("BurgutMapDrone")))   // dron bilan: uchib, soqchilarni belgilaydi
		{
			FTimerHandle D1, D2, D3;
			GetWorldTimerManager().SetTimer(D1, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) { Hero->TestToggleDrone(); }
			}), 8.f, false);
			GetWorldTimerManager().SetTimer(D2, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
				if (ABurgutDrone* Drone = Hero ? Hero->GetDrone() : nullptr) { Drone->SetActorLocation(MapToWorld(FVector(-62.f, -5.f, 28.f)), false, nullptr, ETeleportType::TeleportPhysics); Drone->AddLook(0.f, -30.f); }
			}), 8.5f, false);
			GetWorldTimerManager().SetTimer(D3, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
				if (ABurgutDrone* Drone = Hero ? Hero->GetDrone() : nullptr) { Drone->AddLook(40.f, 0.f); }
			}), 13.f, false);
		}
		GetWorldTimerManager().SetTimer(H1, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) { Hero->TestToggleMap(); UE_LOG(LogTemp, Display, TEXT("MAP_SHOT xarita ochiq=%d"), Hero->IsMapOpen() ? 1 : 0); }
		}), 17.f, false);
		// Bir necha marta: xarita ochiq bo'lgan kadrni olish uchun (har biri - ochiq/yopiqligi bilan).
		for (int32 i = 0; i < 3; ++i)
		{
			FTimerHandle HS;
			GetWorldTimerManager().SetTimer(HS, FTimerDelegate::CreateWeakLambda(this, [this, i]()
			{
				const ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
				if (Hero && !Hero->IsMapOpen())
				{
					const_cast<ABurgutCharacter*>(Hero)->TestToggleMap();
				}
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("MapShot_%d.png"), i + 1), false, false);
			}), 19.f + i * 1.5f, false);
		}
		GetWorldTimerManager().SetTimer(H3, FTimerDelegate::CreateWeakLambda(this, []() { FGenericPlatformMisc::RequestExit(false); }), 25.f, false);
		return;
	}
	// -BurgutViews="x,y,z,yaw;x,y,z,yaw;..." (mahalliy metr, yaw: 0 = shimol, 90 = sharq): har 2,5 s da bitta ko'rinish
	// skrinshoti (Saved/View_N.png). Binolar ichini jihozlashda tekshirish uchun.
	{
		FString ViewsStr;
		if (FParse::Value(FCommandLine::Get(), TEXT("BurgutViews="), ViewsStr, false))
		{
			TArray<FString> Views;
			ViewsStr.ParseIntoArray(Views, TEXT(";"));
			for (int32 v = 0; v < Views.Num(); ++v)
			{
				TArray<FString> P;
				Views[v].ParseIntoArray(P, TEXT(","));
				if (P.Num() < 4)
				{
					continue;
				}
				const FVector PosM(FCString::Atof(*P[0]), FCString::Atof(*P[1]), FCString::Atof(*P[2]));
				const float YawRad = FMath::DegreesToRadians(FCString::Atof(*P[3]));
				const float T = 17.f + v * 2.5f;
				FTimerHandle H1, H2;
				GetWorldTimerManager().SetTimer(H1, FTimerDelegate::CreateWeakLambda(this, [this, PosM, YawRad]()
				{
					if (ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
					{
						const FVector W = ToWorld(PosM);
						const FVector Look = ToWorld(PosM + FVector(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.f) * 5.f);
						Hero->SetActorLocation(W, false, nullptr, ETeleportType::TeleportPhysics);
						const FRotator Face = (Look - W).GetSafeNormal2D().Rotation();
						Hero->SetActorRotation(Face);
						if (AController* C = Hero->GetController())
						{
							C->SetControlRotation(FRotator(-8.f, Face.Yaw, 0.f));
						}
					}
				}), T, false);
				GetWorldTimerManager().SetTimer(H2, FTimerDelegate::CreateWeakLambda(this, [v]()
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("View_%d.png"), v + 1), false, false);
				}), T + 1.8f, false);
			}
			FTimerHandle HQ;
			GetWorldTimerManager().SetTimer(HQ, FTimerDelegate::CreateWeakLambda(this, []() { FGenericPlatformMisc::RequestExit(false); }), 17.f + Views.Num() * 2.5f + 1.f, false);
			return;
		}
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutDrainTest")))
	{
		StartDrainTest();
		return;
	}
	int32 KnifeMode = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("BurgutKnifeTest="), KnifeMode))
	{
		StartKnifeTest(KnifeMode);
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutWallTest")))
	{
		StartWallTest();
		return;
	}

	// -BurgutAgentTest: yangi agentlar jamoa tizimiga va AgentMind'ga ulanganini sinash (natija: AGENT_TEST).
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutAgentTest")))
	{
		StartAgentTest();
		return;
	}

	// -BurgutRadarTest: radar vazifasini avtomatik o'ynab sinash (natija jurnalda: RADAR_TEST).
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutRadarTest")))
	{
		StartRadarTest();
		return;
	}

	// -BurgutAirTour: o'yinchi o'rniga havodagi kameralardan suratlar (Saved/BurgutTour_N.png), keyin chiqish.
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutAirTour")))
	{
		struct FTourView { FVector Loc; FRotator Rot; };
		static const FTourView Views[] = {
			{ FVector(-10500.f, -36000.f, 14500.f), FRotator(-27.f, 90.f, 0.f) },   // 1. baza havodan (janubdan)
			{ FVector(-40000.f, -75000.f, 42000.f), FRotator(-30.f, 62.f, 0.f) },   // 2. butun vodiy
			{ FVector(-3000.f, -4500.f, 3000.f), FRotator(4.f, 36.f, 0.f) },        // 3. radar posti, baza tomondan
			{ FVector(-21000.f, -11000.f, 6200.f), FRotator(-22.f, 45.f, 0.f) },    // 4. baza janubi-g'arbiy burchakdan
			{ FVector(7000.f, -8000.f, 7500.f), FRotator(-25.f, 118.f, 0.f) },      // 5. radar posti havodan
			{ FVector(-10500.f, -13500.f, 2950.f), FRotator(-2.f, 90.f, 0.f) },     // 6. darvoza oldidan
		};
		const int32 NumViews = UE_ARRAY_COUNT(Views);
		for (int32 i = 0; i < NumViews; ++i)
		{
			FTimerHandle ViewHandle;
			GetWorldTimerManager().SetTimer(ViewHandle, FTimerDelegate::CreateWeakLambda(this, [this, i]()
			{
				APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
				if (!PC)
				{
					return;
				}
				FActorSpawnParameters P;
				P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Views[i].Loc, Views[i].Rot, P);
				if (Cam)
				{
					Cam->GetCameraComponent()->SetFieldOfView(80.f);
					PC->SetViewTarget(Cam);
				}
				if (AHUD* HUD = PC->GetHUD())
				{
					HUD->bShowHUD = false;
				}
			}), 20.f + i * 8.f, false);
			FTimerHandle ShotHandle;
			GetWorldTimerManager().SetTimer(ShotHandle, [i]()
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("BurgutTour_%d.png"), i + 1), false, false);
			}, 20.f + i * 8.f + 6.f, false);
		}
		FTimerHandle QuitTour;
		GetWorldTimerManager().SetTimer(QuitTour, []() { FPlatformMisc::RequestExit(false); }, 20.f + NumViews * 8.f + 3.f, false);
		return;
	}

	// -BurgutShotCodes: kodlar allaqachon olingan holat (evakuatsiya belgisi va mash'alani tekshirish uchun).
	if (FParse::Param(FCommandLine::Get(), TEXT("BurgutShotCodes")))
	{
		bHasCodes = true;
		bHasPassword = true;
	}

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("BurgutShot_1_Tepalik.png"), false, false);
	}), 25.f, false);

	// Kadr tezligi (FPS) jurnalga: daraxtlar videokartani qanchalik yuklayotganini ko'rish uchun.
	FTimerHandle FpsHandle;
	GetWorldTimerManager().SetTimer(FpsHandle, []()
	{
		const double Dt = FApp::GetDeltaTime();
		UE_LOG(LogTemp, Display, TEXT("BURGUT_FPS %.1f (%.1f ms)"), Dt > 0.0 ? 1.0 / Dt : 0.0, Dt * 1000.0);
	}, 1.f, true, 15.f);

	FTimerHandle MoveHandle;
	GetWorldTimerManager().SetTimer(MoveHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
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
			FVector ShotWorld = ToWorld(ShotPos);
			if (bUseLevelEnvironment)
			{
				// Tog'-manzarada Z = yerdan balandlik.
				const FVector GroundM = GroundLocalM(ShotWorld.X / 100.f, ShotWorld.Y / 100.f, ShotPos.Z + 1.f);
				ShotWorld = ToWorld(GroundM);
			}
			Hero->SetActorLocation(ShotWorld, false, nullptr, ETeleportType::TeleportPhysics);
			UE_LOG(LogTemp, Display, TEXT("BURGUT_SHOTPOS %s local=%s world=%s"), *GetName(), *ShotPos.ToString(), *Hero->GetActorLocation().ToString());
			if (AController* Controller = Hero->GetController())
			{
				Controller->SetControlRotation(FRotator(2.f, GetActorRotation().Yaw + ShotYaw, 0.f));
			}
		}
	}), 28.f, false);

	FTimerHandle Shot2;
	GetWorldTimerManager().SetTimer(Shot2, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("BurgutShot_2_Hovli.png"), false, false);
	}), 36.f, false);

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

	// Radar eshigi chirog'i (radarning o'z quvvati, generatorga bog'liq emas).
	if (const ABurgutRadar* R = Radar.Get())
	{
		if (R->IsPointLit(WorldPos, IgnoreActor))
		{
			return true;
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

bool ABurgutGreybox::IsRadarDisabled() const
{
	const ABurgutRadar* R = Radar.Get();
	return !R || R->IsDisabled();
}

bool ABurgutGreybox::IsHeroNearRadarPanel(const ABurgutCharacter* Hero) const
{
	const ABurgutRadar* R = Radar.Get();
	if (!R || !Hero)
	{
		return false;
	}
	const FVector Panel = R->GetPanelWorldLocation();
	const FVector HeroLoc = Hero->GetActorLocation();
	return FVector::Dist2D(HeroLoc, Panel) < 200.f && FMath::Abs(HeroLoc.Z - Panel.Z) < 250.f;
}

FString ABurgutGreybox::GetInteractPrompt(const ABurgutCharacter* Hero) const
{
	if (!bGrateCut && GrateComp && IsHeroNear(Hero, GratePosM, 2.f))
	{
		return GrateProgress > 0.f ? BTF(TEXT("[E] bosib turing - panjara kesilmoqda %d%%"), FMath::RoundToInt(GrateProgress * 100.f))
			: BT(TEXT("[E] bosib turing - panjarani kesish"));
	}
	if (!IsRadarDisabled() && IsHeroNearRadarPanel(Hero))
	{
		return RadarProgress > 0.f ? BT(TEXT("[E] bosib turing - radar o'chirilmoqda")) : BT(TEXT("[E] bosib turing - radarni ishdan chiqarish"));
	}
	if (!bHasPassword && IsHeroNear(Hero, GetPasswordPosM(), 1.8f))
	{
		return BT(TEXT("[E] Stoldagi qog'ozni olish"));
	}
	if (!bHasCodes && IsHeroNear(Hero, GetTerminalPosM(), 2.f))
	{
		if (!bHasPassword)
		{
			return BT(TEXT("Terminal: parol kerak"));
		}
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
	// Tunnel panjarasi: kesish Tick'da (E bosib turiladi).
	if (!bGrateCut && GrateComp && IsHeroNear(Hero, GratePosM, 2.f))
	{
		return true;
	}
	// Radar paneli ham Tick'da (E bosib turiladi).
	if (!IsRadarDisabled() && IsHeroNearRadarPanel(Hero))
	{
		return true;
	}
	// Ofitser stolidagi parol.
	if (!bHasPassword && IsHeroNear(Hero, GetPasswordPosM(), 1.8f))
	{
		bHasPassword = true;
		Hero->ShowStatus(BT(TEXT("Server paroli olindi - endi terminaldan kodlarni yuklash mumkin")), 4.f);
		return true;
	}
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
	if (HasActorBegunPlay())
	{
		UpdateMachineAudio();
	}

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

UAudioComponent* ABurgutGreybox::MakeLoopAudio(const TCHAR* Name, USoundBase* Sound, const FVector& PosM, float Volume, float Pitch, float FalloffCm)
{
	UAudioComponent* A = NewObject<UAudioComponent>(this, Name);
	A->SetupAttachment(RootComponent);
	A->SetSound(Sound);
	A->bAutoActivate = false;
	A->SetVolumeMultiplier(Volume);
	A->SetPitchMultiplier(Pitch);
	A->SetRelativeLocation(PosM * 100.f);
	A->bAllowSpatialization = true;
	A->bOverrideAttenuation = true;
	A->AttenuationOverrides.bAttenuate = true;
	A->AttenuationOverrides.bSpatialize = true;
	A->AttenuationOverrides.AttenuationShapeExtents = FVector(300.f, 0.f, 0.f);
	A->AttenuationOverrides.FalloffDistance = FalloffCm;
	A->RegisterComponent();
	return A;
}

void ABurgutGreybox::UpdateMachineAudio()
{
	if (!GeneratorAudio)
	{
		if (bHumMissing)
		{
			return;
		}
		USoundBase* Hum = LoadObject<USoundBase>(nullptr, TEXT("/Game/Radar/Audio/Cue_LowHum.Cue_LowHum"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Hum)
		{
			bHumMissing = true;
			return;
		}
		// Generator: past va kuchli (bino ichida va eshik oldida eshitiladi). Server: ingichka va sokin.
		GeneratorAudio = MakeLoopAudio(TEXT("GeneratorHum"), Hum, FVector(GetGeneratorPosM().X, GetGeneratorPosM().Y, 1.f), 0.9f, 0.7f, 2000.f);
		ServerAudio = MakeLoopAudio(TEXT("ServerHum"), Hum, FVector(30.f, 20.f, 2.f), 0.35f, 1.6f, 900.f);
	}
	// Server zaxira akkumulyatorda ishlaydi - generator o'chsa ham g'uvillaydi.
	if (ServerAudio && !ServerAudio->IsPlaying())
	{
		ServerAudio->Play();
	}
	if (bGeneratorOn && !GeneratorAudio->IsPlaying())
	{
		GeneratorAudio->Play();
	}
	else if (!bGeneratorOn && GeneratorAudio->IsPlaying())
	{
		GeneratorAudio->FadeOut(2.f, 0.f);   // generator sekin to'xtaydi
	}
}

void ABurgutGreybox::UpdateCctvAudio(bool bActive)
{
	if (!CctvAudio)
	{
		if (bCctvMissing)
		{
			return;
		}
		USoundWave* Static = LoadObject<USoundWave>(nullptr, TEXT("/Game/SecurityCameras/Sounds/Wav_Static_CCTV.Wav_Static_CCTV"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Static)
		{
			bCctvMissing = true;
			return;
		}
		Static->bLooping = true;
		CctvAudio = NewObject<UAudioComponent>(this, TEXT("CctvStatic"));
		CctvAudio->SetupAttachment(RootComponent);
		CctvAudio->SetSound(Static);
		CctvAudio->bAutoActivate = false;
		CctvAudio->SetVolumeMultiplier(0.35f);
		CctvAudio->SetRelativeLocation(FVector(6.4f, 43.5f, 2.5f) * 100.f);   // shimoliy devordagi 4 monitor
		if (USoundAttenuation* Att = LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/SecurityCameras/Sounds/SA_Static_CCTV.SA_Static_CCTV"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			CctvAudio->AttenuationSettings = Att;
		}
		else
		{
			CctvAudio->bAllowSpatialization = true;
			CctvAudio->bOverrideAttenuation = true;
			CctvAudio->AttenuationOverrides.FalloffDistance = 1200.f;
		}
		CctvAudio->RegisterComponent();
	}
	if (bActive && !CctvAudio->IsPlaying())
	{
		CctvAudio->Play();
	}
	else if (!bActive && CctvAudio->IsPlaying())
	{
		CctvAudio->Stop();
	}
}

void ABurgutGreybox::UpdateCameras(float DeltaSeconds, ABurgutCharacter* Hero)
{
	UpdateCctvAudio(AreCamerasActive());
	if (!GeneratorAudio && !bHumMissing)
	{
		UpdateMachineAudio();
	}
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
	bSeen = bSeen && !UBurgutTeamSubsystem::bTestIgnoreHeroes;   // sinov rejimi (F9)
	CameraDetect = bSeen ? CameraDetect + DeltaSeconds / 1.5f : FMath::Max(0.f, CameraDetect - DeltaSeconds * 0.5f);
	if (CameraDetect >= 1.f)
	{
		CameraDetect = 0.f;
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			It->AlertTo(Target);
		}
		Hero->ShowStatus(BT(TEXT("Kamera sizni qayd etdi - TREVOGA!")), 3.f);
		bIntruderReported = true;   // navbatchi monitorda agentni ko'rdi
		UE_LOG(LogTemp, Display, TEXT("BURGUT_ALERT kamera agentni qayd etdi"));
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
	const FVector Starts[3] = { FVector(-4.f, -46.f, 1.f), FVector(-4.f, -43.5f, 1.f), FVector(-4.f, -41.f, 1.f) };
	for (const FVector& Start : Starts)
	{
		if (ABurgutGuard* Guard = SpawnGuard({ Start, FVector(-8.f, 0.f, 1.f), FVector(-30.f, 0.f, 1.f) }))
		{
			Guard->AlertTo(Target);
		}
	}
	Hero->ShowStatus(BT(TEXT("Kazarmadan qo'shimcha kuch chiqdi!")), 3.f);
}

void ABurgutGreybox::UpdateShiftChange(float DeltaSeconds)
{
	// Trevoga paytida smena bo'lmaydi, kazarmadagilar darhol chiqadi (BecomeAlert).
	if (bWasAlarm || bReinforcementsSent)
	{
		return;
	}

	ShiftTimer -= DeltaSeconds;
	if (ShiftTimer > 0.f)
	{
		return;
	}

	// Bir vaqtda faqat bitta soqchi dam oladi.
	for (const TWeakObjectPtr<ABurgutGuard>& Weak : SpawnedGuards)
	{
		if (const ABurgutGuard* G = Weak.Get())
		{
			if (G->IsOnBreak())
			{
				ShiftTimer = 10.f;
				return;
			}
		}
	}

	// Kazarma eshigi (janubiy devor, y = -44.5..-42.5): eshik oldi va ichkaridagi dahliz.
	const FVector DoorM(-7.8f, -43.5f, 1.f);
	const FVector RestM(-3.5f, -43.5f, 1.f);
	const FVector DoorWorld = ToWorld(DoorM);

	// Navbatdagi mos soqchi: tirik, patrulda, qo'zg'almas emas, juft patrulda emas, kazarmadan 60 m ichida.
	const int32 Num = SpawnedGuards.Num();
	for (int32 Step = 0; Step < Num; ++Step)
	{
		const int32 Index = (ShiftCursor + Step) % Num;
		ABurgutGuard* G = SpawnedGuards[Index].Get();
		if (G && G->GetGuardState() == EBurgutGuardState::Patrol && !G->IsStationary() && !G->HasPartner()
			&& FVector::Dist2D(G->GetActorLocation(), DoorWorld) < 6000.f)
		{
			G->GoOnBreak(DoorWorld, ToWorld(RestM), 45.f);
			ShiftCursor = Index + 1;
			ShiftTimer = 150.f;
			return;
		}
	}
	ShiftTimer = 30.f;   // hozir hech kim mos emas - keyinroq qayta urinamiz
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
	}
	bWasAlarm = bAlarm;

	// Kodlarni o'chirish faqat baza begona agent borligini ANIQ bilganda boshlanadi:
	// soqchi agentni o'z ko'zi bilan ko'rib, ratsiyada xabar berib ulgursa (10 s) yoki kamera qayd etsa.
	// Shovqin, jasad yoki yarador sherik - faqat qidiruv va trevoga, kodlar o'chirilmaydi.
	if (!bIntruderReported)
	{
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			if (It->HasReportedIntruder())
			{
				bIntruderReported = true;
				UE_LOG(LogTemp, Display, TEXT("BURGUT_ALERT %s ratsiyada xabar berdi: bazada begona agent"), *It->GetName());
				break;
			}
		}
	}
	if (bIntruderReported && !bHasCodes && WipeTimer < 0.f)
	{
		WipeTimer = 90.f;
		Hero->ShowStatus(BT(TEXT("Ratsiya: \"Markaz, bazada begona agent!\" - dushman kodlarni o'chirishni boshladi - 90 soniya qoldi!")), 5.f);
	}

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
	OutCheckpoint.bHasPassword = bHasPassword;
	OutCheckpoint.bGrateCut = bGrateCut;
	OutCheckpoint.bReinforcementsSent = bReinforcementsSent;
	OutCheckpoint.WipeTimer = WipeTimer;
	OutCheckpoint.bIntruderReported = bIntruderReported;
	OutCheckpoint.RadioTimer = RadioTimer;
	OutCheckpoint.bEvacCalled = bEvacCalled;
	OutCheckpoint.bRadarDisabled = Radar.IsValid() && Radar->IsDisabled();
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
	bHasPassword = Checkpoint.bHasPassword;
	SetGrateCut(Checkpoint.bGrateCut);
	bReinforcementsSent = Checkpoint.bReinforcementsSent;
	WipeTimer = Checkpoint.WipeTimer;
	bIntruderReported = Checkpoint.bIntruderReported;
	RadioTimer = Checkpoint.RadioTimer;
	bEvacCalled = Checkpoint.bEvacCalled;
	RadarProgress = 0.f;
	if (ABurgutRadar* R = Radar.Get())
	{
		R->SetDisabled(Checkpoint.bRadarDisabled);
	}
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

// ---------------- Radar vazifasini avtomatik sinash (-BurgutShot -BurgutRadarTest) ----------------
// Ketma-ketlik: kodlar olingan holat -> radar ishlab turganda evakuatsiya (vertolyot chaqirilmasligi kerak) ->
// radar paneli: E bosib turish -> uzoqlashish (uzilishi kerak) -> qaytib, 10 s oxirigacha -> evakuatsiya (chaqirilishi kerak).

void ABurgutGreybox::TestTeleportHero(const FVector& WorldTarget, const FVector& LookAt)
{
	ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Hero)
	{
		return;
	}
	// Z berilgan bo'lsa (masalan, radar paneli - tepasida baraban halqasi bor), yer nuri ishlatilmaydi.
	const FVector Ground = WorldTarget.Z != 0.f ? WorldTarget : ToWorld(GroundLocalM(WorldTarget.X / 100.f, WorldTarget.Y / 100.f, 1.f));
	Hero->SetActorLocation(Ground, false, nullptr, ETeleportType::TeleportPhysics);
	const FRotator Face = (LookAt - Ground).GetSafeNormal2D().Rotation();
	Hero->SetActorRotation(Face);
	if (AController* C = Hero->GetController())
	{
		C->SetControlRotation(FRotator(-5.f, Face.Yaw, 0.f));
	}
}

void ABurgutGreybox::TestLog(const TCHAR* Step)
{
	ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const ABurgutRadar* R = Radar.Get();
	const float PanelDist = (Hero && R) ? FVector::Dist2D(Hero->GetActorLocation(), R->GetPanelWorldLocation()) / 100.f : -1.f;
	const float EvacDist = Hero ? GetEvacDistanceM(Hero->GetActorLocation()) : -1.f;
	int32 Alerted = 0;
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (It->GetGuardState() == EBurgutGuardState::Alert)
		{
			++Alerted;
		}
	}
	const float DZ = (Hero && R) ? (Hero->GetActorLocation().Z - R->GetPanelWorldLocation().Z) / 100.f : 0.f;
	UE_LOG(LogTemp, Display, TEXT("RADAR_TEST %s | radar=%s progress=%.2f nearPanel=%d panelDist=%.1fm dz=%.2fm | evacDist=%.1fm evacCalled=%d evacTimer=%.1f | codes=%d dead=%d alertGuards=%d"),
		Step, (R && R->IsDisabled()) ? TEXT("OCHIQ") : TEXT("ISHLAYAPTI"), RadarProgress,
		(Hero && IsHeroNearRadarPanel(Hero)) ? 1 : 0, PanelDist, DZ, EvacDist, bEvacCalled ? 1 : 0, EvacTimer,
		bHasCodes ? 1 : 0, (Hero && Hero->IsDead()) ? 1 : 0, Alerted);
	if (Hero && Hero->IsDead())
	{
		UE_LOG(LogTemp, Display, TEXT("RADAR_TEST qahramon halok bo'ldi - sinov to'xtatildi"));
		FPlatformMisc::RequestExit(false);
	}
}

void ABurgutGreybox::StartRadarTest()
{
	// BeginPlay'da radar hali topilmagan bo'lishi mumkin - o'zimiz qidiramiz.
	if (!Radar.IsValid())
	{
		for (TActorIterator<ABurgutRadar> It(GetWorld()); It; ++It)
		{
			Radar = *It;
			break;
		}
	}
	const ABurgutRadar* R = Radar.Get();
	if (!R)
	{
		UE_LOG(LogTemp, Display, TEXT("RADAR_TEST XATO: darajada radar posti topilmadi"));
		FPlatformMisc::RequestExit(false);
		return;
	}
	bHasCodes = true;
	bHasPassword = true;

	const FVector Panel = R->GetPanelWorldLocation();
	const FVector ToBase = (GetActorLocation() - Panel).GetSafeNormal2D();
	const FVector AtPanel = Panel + ToBase * 110.f - FVector(0.f, 0.f, 40.f);
	const FVector Away = FVector(Panel.X, Panel.Y, 0.f) + ToBase * 600.f;
	const FVector Evac = GetEvacWorldLocation();
	const FVector AtEvac = FVector(Evac.X + 1000.f, Evac.Y, 0.f);

	auto At = [this](float T, TFunction<void()> Fn)
	{
		// Taymerlar o'yin instansiyasida yashaydi: qahramon o'lib daraja qayta yuklansa, eski bazaga murojaat qilmasin.
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Fn]() { Fn(); }), T, false);
	};

	At(18.f, [this, AtEvac, Evac]() { TestTeleportHero(AtEvac, Evac); TestLog(TEXT("1 evakuatsiyada, radar ishlayapti")); });
	At(21.f, [this]() { TestLog(TEXT("2 kutilgan: vertolyot CHAQIRILMAGAN")); });
	At(22.f, [this, AtPanel, Panel]() { TestTeleportHero(AtPanel, Panel); TestLog(TEXT("3 radar paneli yonida")); });
	At(24.f, []() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("RadarTest_1_Panel.png"), false, false); });
	At(25.f, [this]() { bTestHoldE = true; TestLog(TEXT("4 E bosildi")); });
	At(29.f, [this, Away, Panel]() { TestLog(TEXT("5 4 soniyadan keyin")); TestTeleportHero(Away, Panel); });
	At(30.f, [this]() { TestLog(TEXT("6 uzoqlashdi - kutilgan: progress=0")); });
	At(31.f, [this, AtPanel, Panel]() { TestTeleportHero(AtPanel, Panel); TestLog(TEXT("7 qaytdi, E bosib turibdi")); });
	At(36.f, [this]() { TestLog(TEXT("8 5 soniya")); });
	At(42.5f, [this]() { bTestHoldE = false; TestLog(TEXT("9 11,5 soniyadan keyin - kutilgan: radar OCHIQ")); });
	At(44.f, []() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("RadarTest_2_Ochdi.png"), false, false); });
	At(46.f, [this, AtEvac, Evac]() { TestTeleportHero(AtEvac, Evac); TestLog(TEXT("10 evakuatsiyaga qaytdi")); });
	At(48.f, [this]() { TestLog(TEXT("11 kutilgan: vertolyot CHAQIRILDI")); });
	At(49.f, []() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("RadarTest_3_Evakuatsiya.png"), false, false); });
	At(52.f, [this]() { TestLog(TEXT("12 yakun")); FPlatformMisc::RequestExit(false); });
}

// ---------------- Yangi agentlar sinovi (-BurgutShot -BurgutAgentTest -BurgutNoGuards) ----------------
// 1) Dushman agent o'yinchi qahramonini ko'radimi (AgentMind endi har qanday dushman pawnni ko'radi).
// 2) Agent jamoa ro'yxatida bormi (TeamSubsystem). 3) O'q ovozini eshitadimi. 4) Ratsiya trevogasi faqat o'z jamoasiga boradimi.

static void AgentTestLog(const TCHAR* Step, const ABurgutAgent* A, const FVector& Expect = FVector::ZeroVector)
{
	if (!A)
	{
		UE_LOG(LogTemp, Display, TEXT("AGENT_TEST %s | agent yo'q"), Step);
		return;
	}
	FVector Loc = FVector::ZeroVector;
	float Age = -1.f;
	const bool bThreat = A->Mind && A->Mind->GetLastThreat(Loc, Age);
	const AActor* Seen = A->Mind ? A->Mind->GetLastSeenTarget() : nullptr;
	const float ErrM = (bThreat && !Expect.IsZero()) ? FVector::Dist(Loc, Expect) / 100.f : -1.f;
	UE_LOG(LogTemp, Display, TEXT("AGENT_TEST %s | %s jamoa=%d xavf=%d (%.1f s oldin, kutilgan joydan %.1f m) ko'rgani=%s"),
		Step, *A->GetName(), (int32)A->Team, bThreat ? 1 : 0, Age, ErrM, Seen ? *Seen->GetName() : TEXT("-"));
}

void ABurgutGreybox::StartAgentTest()
{
	// Tekis joy kerak: qahramon bazaning janubiy hovlisiga (x -14; y -15), sharqqa qarab ko'chiriladi.
	FTimerHandle H0;
	GetWorldTimerManager().SetTimer(H0, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		const FVector Yard = ToWorld(FVector(-14.f, -15.f, 0.f));
		const FVector East = ToWorld(FVector(-14.f, 20.f, 0.f));
		TestTeleportHero(FVector(Yard.X, Yard.Y, 0.f), East);
	}), 16.f, false);

	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
		UBurgutTeamSubsystem* TeamSys = GetWorld()->GetSubsystem<UBurgutTeamSubsystem>();
		if (!Hero || !TeamSys)
		{
			UE_LOG(LogTemp, Display, TEXT("AGENT_TEST XATO: qahramon yoki TeamSubsystem yo'q"));
			FPlatformMisc::RequestExit(false);
			return;
		}
		const int32 Before = TeamSys->GetAliveMemberCount();
		const FVector HeroLoc = Hero->GetActorLocation();
		const FVector Fwd = Hero->GetActorForwardVector().GetSafeNormal2D();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd);
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		auto Spawn = [&](UClass* Cls, const FVector& Loc, const FVector& LookAt) -> ABurgutAgent*
		{
			return GetWorld()->SpawnActor<ABurgutAgent>(Cls, Loc + FVector(0.f, 0.f, 50.f), (LookAt - Loc).GetSafeNormal2D().Rotation(), P);
		};
		// A: qahramon oldida 8 m, unga qarab turadi.  B: ittifoqchi, qahramon yonida.
		// C va D: 30 m chetda, qahramonga orqa o'girgan (ko'rmaydi).
		ABurgutAgent* A = Spawn(ABurgutAgentEnemyBase::StaticClass(), HeroLoc + Fwd * 800.f, HeroLoc);
		ABurgutAgent* B = Spawn(ABurgutAllyBase::StaticClass(), HeroLoc - Right * 250.f, HeroLoc + Fwd * 1000.f);
		ABurgutAgent* C = Spawn(ABurgutAgentEnemyBase::StaticClass(), HeroLoc + Right * 2000.f, HeroLoc + Right * 6000.f);
		ABurgutAgent* D = Spawn(ABurgutAgentEnemyBase::StaticClass(), HeroLoc - Right * 2000.f, HeroLoc - Right * 6000.f);
		UE_LOG(LogTemp, Display, TEXT("AGENT_TEST 0 jamoa ro'yxati: oldin=%d, 4 agentdan keyin=%d (kutilgan: +4)"), Before, TeamSys->GetAliveMemberCount());

		TWeakObjectPtr<ABurgutAgent> WA(A), WB(B), WC(C), WD(D);
		auto At = [this](float T, TFunction<void()> Fn)
		{
			FTimerHandle T2;
			GetWorldTimerManager().SetTimer(T2, FTimerDelegate::CreateWeakLambda(this, [Fn]() { Fn(); }), T, false);
		};
		At(2.f, [this, WA, WB, WC, WD]()
		{
			if (WA.IsValid() && WB.IsValid() && WD.IsValid())
			{
				FVector BE; FRotator BR; WB->GetActorEyesViewPoint(BE, BR);
				FVector AE; FRotator AR; WA->GetActorEyesViewPoint(AE, AR);
				FHitResult Hit;
				FCollisionQueryParams QP(SCENE_QUERY_STAT(AgentTest), false, WB.Get());
				const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, BE, AE, ECC_Visibility, QP) && Hit.GetActor() != WA.Get();
				const float Dot = FVector::DotProduct(BR.Vector(), (AE - BE).GetSafeNormal());
				UE_LOG(LogTemp, Display, TEXT("AGENT_TEST diag: B->A %.1f m, burchak cos=%.2f, to'siq=%s; A->D %.1f m; B z=%.0f A z=%.0f D z=%.0f"),
					FVector::Dist(BE, AE) / 100.f, Dot, bBlocked ? (Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("?")) : TEXT("yo'q"),
					FVector::Dist(WA->GetActorLocation(), WD->GetActorLocation()) / 100.f, WB->GetActorLocation().Z, WA->GetActorLocation().Z, WD->GetActorLocation().Z);
			}
			AgentTestLog(TEXT("1 dushman A qahramonni ko'radimi (kutilgan: xavf=1, ko'rgani=qahramon)"), WA.Get());
			AgentTestLog(TEXT("2 ittifoqchi B dushman A ni ko'radimi (kutilgan: xavf=1, ko'rgani=A)"), WB.Get());
			AgentTestLog(TEXT("3 orqa o'girgan C (kutilgan: xavf=0)"), WC.Get());
		});
		const FVector ShotLoc = HeroLoc + Right * 2000.f + Fwd * 1500.f;
		At(3.f, [this, ShotLoc]()
		{
			UBurgutTeamSubsystem::ReportNoiseInWorld(GetWorld(), ShotLoc, EBurgutNoiseType::Gunshot, nullptr);
		});
		At(3.5f, [WC, ShotLoc]() { AgentTestLog(TEXT("4 o'q ovozidan keyin C (kutilgan: xavf=1, 0 m)"), WC.Get(), ShotLoc); });
		const FVector AlertLoc = HeroLoc + Fwd * 4000.f;
		At(4.f, [this, WA, AlertLoc]()
		{
			if (UBurgutTeamSubsystem* TS = GetWorld()->GetSubsystem<UBurgutTeamSubsystem>())
			{
				UE_LOG(LogTemp, Display, TEXT("AGENT_TEST ratsiya yuborildi: A=%s"), WA.IsValid() ? *WA->GetName() : TEXT("yo'q"));
				TS->BroadcastAlert(WA.Get(), AlertLoc, 6000.f);
			}
		});
		At(4.5f, [WB, WD, AlertLoc]()
		{
			AgentTestLog(TEXT("5 ratsiya: dushman D (kutilgan: xavf=1, 0 m)"), WD.Get(), AlertLoc);
			AgentTestLog(TEXT("6 ratsiya: ittifoqchi B eshitmasligi kerak (kutilgan: kutilgan joydan >0 m)"), WB.Get(), AlertLoc);
		});
		At(6.f, []() { UE_LOG(LogTemp, Display, TEXT("AGENT_TEST yakun")); FPlatformMisc::RequestExit(false); });
	}), 18.f, false);
}

// ---------------- Pichoq va kodlarni o'chirish sinovi (-BurgutShot -BurgutKnifeTest=1|2) ----------------
// 1: kamera xonasi operatorining orqasiga o'tib, sezdirmay sanchish - kodlar o'chirilmasligi kerak.
// 2: operatorning ro'parasiga chiqib, silash zarbasi - u ko'radi, 10 s dan keyin ratsiyada xabar beradi va kodlar o'chira boshlaydi.

void ABurgutGreybox::KnifeTestLog(const TCHAR* Step)
{
	int32 Alerted = 0, Dead = 0;
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		Alerted += It->GetGuardState() == EBurgutGuardState::Alert ? 1 : 0;
		Dead += It->GetGuardState() == EBurgutGuardState::Dead ? 1 : 0;
	}
	const ABurgutGuard* Op = TestTargetGuard.Get();
	const ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	UE_LOG(LogTemp, Display, TEXT("KNIFE_TEST %s | operator=%s | trevogada=%d o'lgan=%d | xabar berildi=%d | kod o'chirish=%.1f s | qahramon tirik=%d"),
		Step, !Op ? TEXT("yo'q") : (Op->GetGuardState() == EBurgutGuardState::Dead ? TEXT("o'ldi") : (Op->GetGuardState() == EBurgutGuardState::Alert ? TEXT("TREVOGADA") : TEXT("tinch"))),
		Alerted, Dead, bIntruderReported ? 1 : 0, WipeTimer, (Hero && !Hero->IsDead()) ? 1 : 0);
}

void ABurgutGreybox::StartKnifeTest(int32 Mode)
{
	TestKnifeMode = Mode;
	SetActorTickInterval(0.f);
	auto At = [this](float T, TFunction<void()> Fn)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Fn]() { Fn(); }), T, false);
	};
	At(17.f, [this, Mode]()
	{
		// Kamera xonasi operatori: (3,3; 46) ga eng yaqin soqchi.
		const FVector OpPos = ToWorld(FVector(3.3f, 46.f, 0.f));
		float Best = 1e9f;
		for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist2D(It->GetActorLocation(), OpPos);
			if (D < Best) { Best = D; TestTargetGuard = *It; }
		}
		if (Mode == 3)   // pozani solishtirish: operator emas, boshqa soqchi
		{
			for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
			{
				if (*It != TestTargetGuard.Get()) { TestTargetGuard = *It; break; }
			}
		}
		ABurgutGuard* Op = TestTargetGuard.Get();
		ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (!Op || !Hero)
		{
			UE_LOG(LogTemp, Display, TEXT("KNIFE_TEST operator topilmadi"));
			return;
		}
		Hero->TestSelectKnife();
		if (Mode != 2)
		{
			Hero->Crouch();   // cho'kib yaqinlashgan agent
		}
		const FVector Fwd = Op->GetActorForwardVector().GetSafeNormal2D();
		float Dist = Mode == 1 ? -110.f : (Mode >= 3 ? 450.f : 130.f);
		FParse::Value(FCommandLine::Get(), TEXT("BurgutKnifeDist="), Dist);
		const FVector Spot = Op->GetActorLocation() + Fwd * Dist;
		TestTeleportHero(FVector(Spot.X, Spot.Y, Op->GetActorLocation().Z), Op->GetActorLocation());
		UE_LOG(LogTemp, Display, TEXT("KNIFE_TEST operator %s, masofa %.0f sm, rejim %d"), *Op->GetName(), Best, Mode);
	});
	At(18.f, [this]() { KnifeTestLog(TEXT("1 zarbadan oldin")); });
	At(18.5f, [this]()
	{
		if (ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			if (TestKnifeMode <= 2) Hero->TestKnifeAttack();
		}
	});
	At(18.62f, [Mode]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("KnifeTest%d_a.png"), Mode), false, false); });
	At(18.78f, [Mode]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("KnifeTest%d_b.png"), Mode), false, false); });
	At(19.5f, [this, Mode]()
	{
		if (Mode == 2)
		{
			if (ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				Hero->TestKnifeAttack();
			}
		}
	});
	At(21.f, [this]() { KnifeTestLog(TEXT("2 zarbadan 2,5 s keyin")); });
	At(23.f, [Mode]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("KnifeTest%d_jasad.png"), Mode), false, false); });
	At(26.f, [this]() { KnifeTestLog(TEXT("3 zarbadan 7,5 s keyin")); });
	At(32.f, [this]() { KnifeTestLog(TEXT("4 zarbadan 13,5 s keyin")); });
	At(34.f, []() { FGenericPlatformMisc::RequestExit(false); });
}

// ---------------- Devor va eshiklar sinovi (-BurgutShot -BurgutWallTest -BurgutNoGuards) ----------------
// Har bir holat: qahramon boshlang'ich nuqtaga qo'yiladi, 4 soniya yo'nalish bo'ylab yuradi.
// Eshik: ichkariga kirishi kerak. Devor: devor oldida to'xtashi kerak (o'tib ketmasligi).

void ABurgutGreybox::StartWallTest()
{
	// Baza har 0,05 s da tick qiladi; harakat kiritish har kadrda kerak.
	SetActorTickInterval(0.f);

	struct FCase { const TCHAR* Name; FVector2D StartM; FVector2D DirM; bool bDoor; FVector2D MinM; FVector2D MaxM; };
	// MinM/MaxM - bino ichining chegarasi (greybox metrlari).
	static const FCase Cases[] = {
		{ TEXT("Kazarma eshigi"),        FVector2D(-11.f, -43.5f), FVector2D(1.f, 0.f),  true,  FVector2D(-6.15f, -58.5f), FVector2D(8.15f, -28.5f) },
		{ TEXT("Kazarma g'arbiy devori"), FVector2D(1.f, -63.f),   FVector2D(0.f, 1.f),  false, FVector2D(-6.15f, -58.5f), FVector2D(8.15f, -28.5f) },
		{ TEXT("Generator eshigi"),       FVector2D(-11.f, 0.f),   FVector2D(1.f, 0.f),  true,  FVector2D(-6.15f, -12.75f), FVector2D(8.15f, 12.75f) },
		{ TEXT("Generator sharqiy devori"), FVector2D(1.f, 17.f),  FVector2D(0.f, -1.f), false, FVector2D(-6.15f, -12.75f), FVector2D(8.15f, 12.75f) },
		{ TEXT("Kamera xonasi eshigi"),   FVector2D(-11.f, 43.5f), FVector2D(1.f, 0.f),  true,  FVector2D(-6.3f, 28.5f), FVector2D(8.15f, 58.5f) },
		{ TEXT("Kamera xonasi sharqiy devori"), FVector2D(1.f, 63.f), FVector2D(0.f, -1.f), false, FVector2D(-6.3f, 28.5f), FVector2D(8.15f, 58.5f) },
		{ TEXT("Bosh bino eshigi"),       FVector2D(17.f, 0.f),    FVector2D(1.f, 0.f),  true,  FVector2D(22.3f, -31.5f), FVector2D(41.3f, 31.5f) },
		{ TEXT("Bosh bino shimoliy devori"), FVector2D(46.f, 10.f), FVector2D(-1.f, 0.f), false, FVector2D(22.3f, -31.5f), FVector2D(41.3f, 31.5f) },
		{ TEXT("Garaj darvozasi"),        FVector2D(-41.f, -43.5f), FVector2D(1.f, 0.f), true,  FVector2D(-35.85f, -58.5f), FVector2D(-22.15f, -28.5f) },
		{ TEXT("Ombor eshigi"),           FVector2D(-41.f, 44.f),  FVector2D(1.f, 0.f),  true,  FVector2D(-36.2f, 29.5f), FVector2D(-22.15f, 57.5f) },
	};
	const int32 Num = UE_ARRAY_COUNT(Cases);
	const float Step = 6.f;
	for (int32 i = 0; i < Num; ++i)
	{
		const float T0 = 18.f + i * Step;
		FTimerHandle HStart;
		GetWorldTimerManager().SetTimer(HStart, FTimerDelegate::CreateWeakLambda(this, [this, i]()
		{
			const FCase& C = Cases[i];
			const FVector Start = ToWorld(FVector(C.StartM.X, C.StartM.Y, 0.f));
			const FVector Toward = ToWorld(FVector(C.StartM.X + C.DirM.X * 10.f, C.StartM.Y + C.DirM.Y * 10.f, 0.f));
			TestMoveDir = FVector::ZeroVector;
			TestTeleportHero(FVector(Start.X, Start.Y, 0.f), Toward);
		}), T0, false);
		FTimerHandle HMove;
		GetWorldTimerManager().SetTimer(HMove, FTimerDelegate::CreateWeakLambda(this, [this, i]()
		{
			const FCase& C = Cases[i];
			const FVector A = ToWorld(FVector(C.StartM.X, C.StartM.Y, 0.f));
			const FVector B = ToWorld(FVector(C.StartM.X + C.DirM.X, C.StartM.Y + C.DirM.Y, 0.f));
			TestMoveDir = (B - A).GetSafeNormal2D();
		}), T0 + 0.5f, false);
		FTimerHandle HEnd;
		GetWorldTimerManager().SetTimer(HEnd, FTimerDelegate::CreateWeakLambda(this, [this, i]()
		{
			const FCase& C = Cases[i];
			TestMoveDir = FVector::ZeroVector;
			const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
			if (!Hero)
			{
				return;
			}
			const FVector L = ToLocalMeters(Hero->GetActorLocation());
			const bool bInside = L.X > C.MinM.X && L.X < C.MaxM.X && L.Y > C.MinM.Y && L.Y < C.MaxM.Y;
			const float Moved = FVector2D::Distance(FVector2D(L.X, L.Y), C.StartM);
			const bool bOk = C.bDoor ? bInside : !bInside;
			UE_LOG(LogTemp, Display, TEXT("WALL_TEST %s | %s | joyi (x %.1f; y %.1f; z %.2f m), yurdi %.1f m, ichkarida=%d -> %s"),
				C.Name, C.bDoor ? TEXT("eshik: kirishi kerak") : TEXT("devor: to'xtashi kerak"), L.X, L.Y, L.Z, Moved, bInside ? 1 : 0,
				bOk ? TEXT("OK") : TEXT("XATO"));
		}), T0 + 4.5f, false);
	}
	FTimerHandle HDiag;
	GetWorldTimerManager().SetTimer(HDiag, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		const ACharacter* Hero = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (Hero && !TestMoveDir.IsNearlyZero())
		{
			const double Dt = FApp::GetDeltaTime();
			UE_LOG(LogTemp, Display, TEXT("WALL_TEST diag: tezlik %.0f sm/s, rejim %d, maxWalk %.0f, FPS %.1f"),
				Hero->GetVelocity().Size2D(), (int32)Hero->GetCharacterMovement()->MovementMode.GetValue(), Hero->GetCharacterMovement()->MaxWalkSpeed, Dt > 0.0 ? 1.0 / Dt : 0.0);
		}
	}), 1.f, true, 18.f);

	FTimerHandle HQuit;
	GetWorldTimerManager().SetTimer(HQuit, FTimerDelegate::CreateWeakLambda(this, []()
	{
		UE_LOG(LogTemp, Display, TEXT("WALL_TEST yakun"));
		FPlatformMisc::RequestExit(false);
	}), 18.f + Num * Step + 1.f, false);
}

// ---------------- O'rmon FPS sinovi (-BurgutShot -BurgutFpsTest -BurgutNoGuards) ----------------
// Bitta zich o'rmon nuqtasida har bir sozlama uchun 4 tomonga 2 soniyadan qarab, o'rtacha va eng yomon kadrni yozadi.
// Har bir sozlama alohida sinaladi (oldingisi qaytariladi), oxirida hammasi birga.

namespace BurgutFpsTest
{
	struct FConfig { const TCHAR* Name; int32 Id; };
	static const FConfig Configs[] = {
		{ TEXT("0 hozirgi holat"), 0 },
		{ TEXT("1 shamol tebranishi o'chiq"), 1 },
		{ TEXT("2 o'rta daraxtlar soyasiz"), 2 },
		{ TEXT("3 hamma daraxtlar soyasiz (o'lchov uchun)"), 3 },
		{ TEXT("4 foliage LOD 0,5 (sodda LOD ertaroq)"), 4 },
		{ TEXT("5 o'rta 150 m, nihol 60 m"), 5 },
		{ TEXT("6 virtual soyalar o'chiq (CSM)"), 6 },
		{ TEXT("7 Lumen o'chiq"), 7 },
		{ TEXT("8 ekran 80% (TSR bilan)"), 8 },
		{ TEXT("9 birga: 1+2+4+5"), 9 },
		{ TEXT("10 shamol faqat 15 m gacha"), 10 },
		{ TEXT("11 shamol faqat 25 m gacha"), 11 },
		{ TEXT("12 shamol 15 m + foliage LOD 0,7"), 12 },
		{ TEXT("13 shamol bor, soya keshi qotirilgan (Static)"), 13 },
		{ TEXT("14 shamol bor, VSM WPO invalidatsiyasi 15 m gacha"), 14 },
		{ TEXT("15 13 + foliage LOD 0,7"), 15 },
	};

	static void SetCVar(const TCHAR* Name, const TCHAR* Value)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			V->Set(Value, ECVF_SetByCode);
		}
	}
}

void ABurgutGreybox::ApplyFpsConfig(int32 Id, bool bOn)
{
	using namespace BurgutFpsTest;
	TArray<UHierarchicalInstancedStaticMeshComponent*> Trees;
	for (TActorIterator<ABurgutForest> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Comps(*It);
		Trees.Append(Comps);
	}
	auto IsMid = [](const UHierarchicalInstancedStaticMeshComponent* C) { return C->InstanceEndCullDistance > 15000 && C->InstanceEndCullDistance < 40000; };
	auto IsSmall = [](const UHierarchicalInstancedStaticMeshComponent* C) { return C->InstanceEndCullDistance <= 15000; };
	auto IsBig = [](const UHierarchicalInstancedStaticMeshComponent* C) { return C->InstanceEndCullDistance >= 40000; };

	switch (Id)
	{
	case 1:
		for (auto* C : Trees) { C->WorldPositionOffsetDisableDistance = bOn ? 1 : 6000; C->MarkRenderStateDirty(); }
		break;
	case 2:
		for (auto* C : Trees) { if (IsMid(C)) { C->SetCastShadow(!bOn); } }
		break;
	case 3:
		for (auto* C : Trees) { if (!IsSmall(C)) { C->SetCastShadow(!bOn); } }
		break;
	case 4:
		SetCVar(TEXT("foliage.LODDistanceScale"), bOn ? TEXT("0.5") : TEXT("1.0"));
		break;
	case 5:
		for (auto* C : Trees)
		{
			if (IsMid(C)) { C->SetCullDistances(bOn ? 12000 : 20000, bOn ? 15000 : 25000); }
			else if (IsSmall(C)) { C->SetCullDistances(bOn ? 4800 : 7200, bOn ? 6000 : 9000); }
		}
		break;
	case 6:
		SetCVar(TEXT("r.Shadow.Virtual.Enable"), bOn ? TEXT("0") : TEXT("1"));
		break;
	case 7:
		SetCVar(TEXT("r.DynamicGlobalIlluminationMethod"), bOn ? TEXT("0") : TEXT("1"));
		break;
	case 8:
		SetCVar(TEXT("r.ScreenPercentage"), bOn ? TEXT("80") : TEXT("100"));
		break;
	case 9:
		ApplyFpsConfig(1, bOn); ApplyFpsConfig(2, bOn); ApplyFpsConfig(4, bOn); ApplyFpsConfig(5, bOn);
		break;
	case 10:
	case 11:
		for (auto* C : Trees) { C->WorldPositionOffsetDisableDistance = bOn ? (Id == 10 ? 1500 : 2500) : 6000; C->MarkRenderStateDirty(); }
		break;
	case 13:
		for (auto* C : Trees) { C->ShadowCacheInvalidationBehavior = bOn ? EShadowCacheInvalidationBehavior::Static : EShadowCacheInvalidationBehavior::Auto; C->MarkRenderStateDirty(); }
		break;
	case 14:
		SetCVar(TEXT("r.Shadow.Virtual.Cache.MaxMaterialPositionInvalidationRange"), bOn ? TEXT("1500") : TEXT("-1"));
		break;
	case 15:
		ApplyFpsConfig(13, bOn);
		SetCVar(TEXT("foliage.LODDistanceScale"), bOn ? TEXT("0.7") : TEXT("1.0"));
		break;
	case 12:
		ApplyFpsConfig(10, bOn);
		SetCVar(TEXT("foliage.LODDistanceScale"), bOn ? TEXT("0.7") : TEXT("1.0"));
		break;
	default:
		break;
	}
	(void)IsBig;
}

void ABurgutGreybox::StartFpsTest()
{
	using namespace BurgutFpsTest;
	SetActorTickInterval(0.f);

	// Zich o'rmon: evakuatsiya yo'li bo'yida (dunyo metrlari), yo'ldan 20 m chetda.
	const FVector ForestM(10.f + 20.f, 280.f - 10.f, 0.f);
	const int32 Num = UE_ARRAY_COUNT(Configs);
	const float PerConfig = 11.f;
	const float T0 = 20.f;

	auto At = [this](float T, TFunction<void()> Fn)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Fn]() { Fn(); }), T, false);
	};

	At(T0 - 2.f, [this, ForestM]()
	{
		TestTeleportHero(FVector(ForestM.X * 100.f, ForestM.Y * 100.f, 0.f), FVector(ForestM.X * 100.f + 1000.f, ForestM.Y * 100.f, 0.f));
		const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
		UE_LOG(LogTemp, Display, TEXT("FPS_TEST nuqta: dunyo (%.0f; %.0f) m, qahramon z=%.1f m"), ForestM.X, ForestM.Y, Hero ? Hero->GetActorLocation().Z / 100.f : 0.f);
	});

	// -BurgutFpsFrom=N: faqat 0 (taqqoslash uchun) va N dan boshlab sinaladi.
	int32 From = 0;
	FParse::Value(FCommandLine::Get(), TEXT("BurgutFpsFrom="), From);
	TArray<int32> Order;
	for (int32 c = 0; c < Num; ++c)
	{
		if (c == 0 || c >= From)
		{
			Order.Add(c);
		}
	}
	for (int32 k = 0; k < Order.Num(); ++k)
	{
		const int32 c = Order[k];
		const float TC = T0 + k * PerConfig;
		At(TC, [this, c]() { ApplyFpsConfig(Configs[c].Id, true); });
		for (int32 d = 0; d < 4; ++d)
		{
			const float TD = TC + 1.5f + d * 2.3f;
			At(TD, [this, d]()
			{
				if (APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0))
				{
					if (AController* C = Hero->GetController())
					{
						C->SetControlRotation(FRotator(-3.f, 90.f * d, 0.f));
					}
				}
			});
			At(TD + 0.3f, [this]() { FpsAccum = 0.0; FpsFrames = 0; FpsWorst = 0.0; bFpsSampling = true; });
			At(TD + 2.2f, [this, c, d]()
			{
				bFpsSampling = false;
				const double Avg = FpsFrames > 0 ? FpsAccum / FpsFrames : 0.0;
				UE_LOG(LogTemp, Display, TEXT("FPS_TEST %s | tomon %d | o'rtacha %.1f FPS (%.1f ms), eng yomon kadr %.1f ms"),
					Configs[c].Name, d, Avg > 0.0 ? 1.0 / Avg : 0.0, Avg * 1000.0, FpsWorst * 1000.0);
			});
		}
		At(TC + PerConfig - 0.3f, [this, c]() { if (Configs[c].Id != 9) { ApplyFpsConfig(Configs[c].Id, false); } });
	}
	At(T0 + Order.Num() * PerConfig + 1.f, []() { UE_LOG(LogTemp, Display, TEXT("FPS_TEST yakun")); FPlatformMisc::RequestExit(false); });
}

// ---------------- C yo'l: drenaj tunneli ----------------
// Tashqarida, panjaradan 20 m narida qor jarligi ichida beton og'iz va zanglagan panjara. Tunnel ichi 1,2 m -
// faqat cho'kib o'tiladi; yer ustida yotgan beton quvur (soqchilar ichini ko'rmaydi). Ichkarida ombor orqasiga chiqadi.

void ABurgutGreybox::BuildDrainTunnel()
{
	const float PW = PerimeterHalfWidthM;
	const float AxisX = -28.f;
	const float InnerY = PW - 3.f;     // ichki chiqish (ombor sharqiy devori orqasi)
	const float OuterY = PW + 20.f;    // tashqi og'iz
	auto GroundZ = [this](float X, float Y)
	{
		const FVector W = ToWorld(FVector(X, Y, 0.f));
		return GroundLocalM(W.X / 100.f, W.Y / 100.f, 0.f).Z;
	};
	auto Tint = [](UStaticMeshComponent* C, const FLinearColor& Color)
	{
		if (C)
		{
			if (UMaterialInstanceDynamic* Mat = C->CreateAndSetMaterialInstanceDynamic(0))
			{
				Mat->SetVectorParameterValue(TEXT("Color"), Color);
			}
		}
	};
	const FLinearColor Concrete(0.42f, 0.42f, 0.40f);
	const FLinearColor Snow(0.82f, 0.86f, 0.92f);

	// Yer sathini quvur qurilmasdan oldin o'lchaymiz (aks holda nur quvurning o'ziga tegadi).
	const float SegLen = 2.f;
	TArray<float> SegY, SegZ;
	for (float Y = InnerY; Y < OuterY - 0.01f; Y += SegLen)
	{
		const float Len = FMath::Min(SegLen, OuterY - Y);
		SegY.Add(Y + Len * 0.5f);
		SegZ.Add(GroundZ(AxisX, Y + Len * 0.5f));
	}
	const float InnerZ = GroundZ(AxisX, InnerY - 0.5f);
	const float OuterZ = GroundZ(AxisX, OuterY + 1.f);
	const float BermZ = GroundZ(AxisX, OuterY + 5.f);

	// Fab (Megascans) modellari: qor uyumlari, toshli qor, qor to'pi. Bo'lmasa - oddiy qiya qatlamlar ko'rinadi.
	auto LoadSM = [](const TCHAR* Path) { return LoadObject<UStaticMesh>(nullptr, Path); };
	UStaticMesh* SnowPile = LoadSM(TEXT("/Game/Fab/Megascans/3D/Snow_Pile_xgxhcjxqx/Medium/xgxhcjxqx_tier_2/StaticMeshes/xgxhcjxqx_tier_2.xgxhcjxqx_tier_2"));
	UStaticMesh* RockySnow = LoadSM(TEXT("/Game/Fab/Megascans/3D/Rocky_Snow_Pile_xfroec0qx/Raw/xfroec0qx_tier_0/StaticMeshes/xfroec0qx_tier_0.xfroec0qx_tier_0"));
	UStaticMesh* SnowyRocks = LoadSM(TEXT("/Game/Fab/Megascans/3D/Snowy_Rocks_Pile_vcykbjsva/Medium/vcykbjsva_tier_2/StaticMeshes/vcykbjsva_tier_2.vcykbjsva_tier_2"));
	const bool bDressDrain = SnowPile != nullptr && RockySnow != nullptr;
	UE_LOG(LogTemp, Display, TEXT("BURGUT_DRAIN Megascans: qor=%d toshliQor=%d toshlar=%d"), SnowPile ? 1 : 0, RockySnow ? 1 : 0, SnowyRocks ? 1 : 0);
	// Modelni berilgan qutiga moslab qo'yish: pastki markazi BottomM nuqtada, o'lchami SizeM (m), uzun tomoni mahalliy Y bo'ylab.
	auto Dress = [this](const TCHAR* Name, UStaticMesh* M, const FVector& BottomM, const FVector& SizeM, float ExtraYaw)
	{
		if (!M)
		{
			return;
		}
		const FBox B = M->GetBoundingBox();
		FVector Ext = B.GetSize();
		float Yaw = ExtraYaw;
		if (Ext.X > Ext.Y)   // modelning uzun tomoni X bo'ylab - 90 gradus buramiz, uzun tomoni Y ga tushsin
		{
			Yaw += 90.f;
			Ext = FVector(Ext.Y, Ext.X, Ext.Z);
		}
		FVector Scale(SizeM.X * 100.f / FMath::Max(Ext.X, 1.f), SizeM.Y * 100.f / FMath::Max(Ext.Y, 1.f), SizeM.Z * 100.f / FMath::Max(Ext.Z, 1.f));
		// Model shaklini buzmaslik uchun o'qlar bo'yicha masshtab farqi 1,6 martadan oshmaydi (cho'zilgan "varaq" bo'lmasin).
		const float Mid = (Scale.X + Scale.Y + Scale.Z) / 3.f;
		Scale = FVector(FMath::Clamp(Scale.X, Mid / 1.6f, Mid * 1.6f), FMath::Clamp(Scale.Y, Mid / 1.6f, Mid * 1.6f), FMath::Clamp(Scale.Z, Mid / 1.6f, Mid * 1.6f));
		UE_LOG(LogTemp, Display, TEXT("BURGUT_DRAIN_DRESS %s model=%s o'lcham=%s sm masshtab=%s"), Name, *M->GetName(), *B.GetSize().ToString(), *Scale.ToString());
		const FVector MeshScale = (FMath::IsNearlyEqual(FMath::Fmod(Yaw - ExtraYaw, 180.f), 90.f, 1.f)) ? FVector(Scale.Y, Scale.X, Scale.Z) : Scale;
		const FRotator Rot(0.f, Yaw, 0.f);
		const FVector PivotToBottom = Rot.RotateVector(FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z) * MeshScale);
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(Name)));
		C->SetStaticMesh(M);
		C->SetupAttachment(RootComponent);
		C->SetRelativeScale3D(MeshScale);
		C->SetRelativeRotation(Rot);
		C->SetRelativeLocation(BottomM * 100.f - PivotToBottom);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // to'qnashuvni ko'rinmas qatlamlar beradi
		C->RegisterComponent();
	};

	// Materiallar: beton va qor (kulrang to'r emas).
	UMaterialInterface* DrainSnowMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Burgut/Materials/M_Burgut_SnowFresh.M_Burgut_SnowFresh"));
	UMaterialInterface* DrainConcreteMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Burgut/Materials/M_Burgut_Concrete.M_Burgut_Concrete"));
	auto Mat = [](UStaticMeshComponent* C, UMaterialInterface* M) { if (C && M) { C->SetMaterial(0, M); } };
	// Qiya qor qatlami (uyum yonbag'ri): markazi, o'lchami va Y o'qi atrofida qiyaligi (gradus).
	auto Slab = [&](const TCHAR* Name, const FVector& C, const FVector& S, float PitchDeg)
	{
		UStaticMeshComponent* Comp = AddBox(Name, C, S);
		Comp->SetRelativeRotation(FRotator(PitchDeg, 0.f, 0.f));
		Tint(Comp, Snow);
		Mat(Comp, DrainSnowMat);
		// Ko'rinishni Megascans qor uyumlari beradi; bu qiya qatlam faqat to'qnashuv uchun (yurish, tunnel ichiga kirmaydi).
		if (bDressDrain)
		{
			Comp->SetVisibility(false);
			Comp->SetHiddenInGame(true);
		}
		return Comp;
	};

	// Quvur bo'laklari: pol, ikki devor, tom (ichi 1,6 m keng, 1,2 m baland). Ustidan qor uyumi:
	// ikki qiya qatlam (tepasi 2,1 m, etagi quvur o'qidan 3 m) - tashqaridan tabiiy do'nglik bo'lib ko'rinadi.
	const float RidgeH = 2.1f, HalfBase = 3.f;
	const float SlopeDeg = FMath::RadiansToDegrees(FMath::Atan2(RidgeH, HalfBase));
	const float SlopeLen = FMath::Sqrt(RidgeH * RidgeH + HalfBase * HalfBase) + 1.4f;   // etagi yerga botsin (nishablikda osilib qolmasin)
	for (int32 i = 0; i < SegY.Num(); ++i)
	{
		const float Len = (i == SegY.Num() - 1) ? (OuterY - (SegY[i] - SegLen * 0.5f)) : SegLen;
		const float Y = SegY[i], Z = SegZ[i];
		UStaticMeshComponent* Floor = AddBox(TEXT("Culvert_Floor"), FVector(AxisX, Y, Z - 0.08f), FVector(2.2f, Len + 0.02f, 0.2f));
		UStaticMeshComponent* WL = AddBox(TEXT("Culvert_WallL"), FVector(AxisX - 0.95f, Y, Z + 0.75f), FVector(0.3f, Len + 0.02f, 1.5f));
		UStaticMeshComponent* WR = AddBox(TEXT("Culvert_WallR"), FVector(AxisX + 0.95f, Y, Z + 0.75f), FVector(0.3f, Len + 0.02f, 1.5f));
		UStaticMeshComponent* Roof = AddBox(TEXT("Culvert_Roof"), FVector(AxisX, Y, Z + 1.35f), FVector(2.2f, Len + 0.02f, 0.3f));
		for (UStaticMeshComponent* C : { Floor, WL, WR, Roof }) { Tint(C, Concrete); Mat(C, DrainConcreteMat); }
		// Panjara chizig'idan ichkarida (hovli) uyum yo'q - u yerda beton ariq ochiq turadi.
		if (Y > PW + 0.5f)
		{
			Slab(TEXT("Culvert_MoundL"), FVector(AxisX - HalfBase * 0.5f, Y, Z + RidgeH * 0.5f - 0.45f), FVector(SlopeLen, Len + 0.05f, 0.3f), SlopeDeg);
			Slab(TEXT("Culvert_MoundR"), FVector(AxisX + HalfBase * 0.5f, Y, Z + RidgeH * 0.5f - 0.45f), FVector(SlopeLen, Len + 0.05f, 0.3f), -SlopeDeg);
		}
	}

	// Megascans: quvur ustidagi qor uyumlari (har 6 m da bittadan, navbatma-navbat ikki xil), jarlik yonbag'irlari,
	// og'iz atrofida toshli qor va og'iz tepasida qor to'pi.
	if (bDressDrain)
	{
		// Yer sathi: quvur qurilishidan oldin o'lchangan nuqtalardan eng yaqini (endi nur qor qatlamiga tegadi).
		auto SegGroundZ = [&](float Y)
		{
			int32 Best = 0;
			for (int32 j = 1; j < SegY.Num(); ++j) { if (FMath::Abs(SegY[j] - Y) < FMath::Abs(SegY[Best] - Y)) { Best = j; } }
			return SegZ.Num() ? SegZ[Best] : 0.f;
		};
		// Quvur ustida: yumaloq qor uyumlari bir-birini yopib turadi (har 3,5 m da), orasida toshli qor.
		int32 k = 0;
		for (float Y = PW + 2.f; Y < OuterY - 2.8f; Y += 3.5f, ++k)   // og'iz oldini to'smasin
		{
			Dress(TEXT("Culvert_DressMound"), SnowPile, FVector(AxisX + ((k % 2) ? 0.4f : -0.4f), Y, SegGroundZ(Y) - 0.4f), FVector(6.5f, 5.f, 2.6f), k * 67.f);
			if (k % 3 == 1 && RockySnow)
			{
				Dress(TEXT("Culvert_DressRocks"), RockySnow, FVector(AxisX + ((k % 2) ? 3.f : -3.f), Y, SegGroundZ(Y) - 0.3f), FVector(2.2f, 2.2f, 1.4f), k * 41.f);
			}
		}
		// Jarlik yonbag'irlari: toshli qor va qor bosgan toshlar (to'qnashuvni ko'rinmas qatlamlar beradi).
		for (const float Side : { -1.f, 1.f })
		{
			for (int32 j = 0; j < 3; ++j)
			{
				UStaticMesh* M = (j % 2 == 0) ? RockySnow : SnowPile;
				Dress(TEXT("Culvert_DressBerm"), M, FVector(AxisX + Side * 4.4f, OuterY + 1.8f + j * 3.3f, BermZ - 0.35f), FVector(4.f, 3.8f, 2.3f), Side * 30.f + j * 80.f);
			}
			Dress(TEXT("Culvert_DressRocks"), SnowyRocks, FVector(AxisX + Side * 2.5f, OuterY + 1.2f, OuterZ - 0.15f), FVector(1.3f, 1.4f, 0.7f), Side * 70.f);
		}
		Dress(TEXT("Culvert_DressCap"), SnowPile, FVector(AxisX, OuterY + 0.1f, OuterZ + 1.95f), FVector(4.f, 1.4f, 0.6f), 0.f);
	}

	// Beton og'izlar (ikkala uchida): ikki ustun + tepasida to'sin, o'rtada 1,6 x 1,2 m teshik.
	auto Headwall = [&](float Y, float Z, const TCHAR* Tag)
	{
		for (UStaticMeshComponent* C : {
			AddBox(*FString::Printf(TEXT("Culvert_%s_L"), Tag), FVector(AxisX - 1.55f, Y, Z + 0.9f), FVector(1.5f, 0.35f, 2.2f)),
			AddBox(*FString::Printf(TEXT("Culvert_%s_R"), Tag), FVector(AxisX + 1.55f, Y, Z + 0.9f), FVector(1.5f, 0.35f, 2.2f)),
			AddBox(*FString::Printf(TEXT("Culvert_%s_Top"), Tag), FVector(AxisX, Y, Z + 1.6f), FVector(1.6f, 0.35f, 0.8f)) })
		{
			Tint(C, Concrete);
			Mat(C, DrainConcreteMat);
		}
	};
	Headwall(OuterY + 0.18f, OuterZ, TEXT("OuterHead"));
	Headwall(InnerY - 0.18f, InnerZ, TEXT("InnerHead"));

	// Zanglagan panjara (tashqi og'izda): kesilmaguncha yo'lni to'sadi.
	GratePosM = FVector2D(AxisX, OuterY + 0.6f);
	// Panjara: ko'rinmas to'siq (yo'lni to'sadi) + zanglagan temir chiviqlar (orasidan qorong'i tunnel ko'rinadi).
	GrateComp = AddBox(TEXT("Culvert_Grate"), FVector(AxisX, OuterY + 0.4f, OuterZ + 0.6f), FVector(1.6f, 0.08f, 1.2f));
	GrateComp->SetVisibility(false);
	UMaterialInterface* RustMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fab/Megascans/3D/Military_Trenches_Wire_Barbed_Set_zjtmfhciy/Raw/SM_zjtmfhciy_tier_0/Materials/MI_zjtmfhciy.MI_zjtmfhciy"));
	auto Bar = [&](const FVector& C, const FVector& S)
	{
		UStaticMeshComponent* B = AddBox(TEXT("Culvert_GrateBar"), C, S);
		Tint(B, FLinearColor(0.2f, 0.09f, 0.04f));
		Mat(B, RustMat);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	};
	for (int32 b = -3; b <= 3; ++b)   // vertikal chiviqlar
	{
		Bar(FVector(AxisX + b * 0.22f, OuterY + 0.42f, OuterZ + 0.6f), FVector(0.05f, 0.05f, 1.2f));
	}
	for (const float Hz : { 0.15f, 0.6f, 1.05f })   // gorizontal tasmalar
	{
		Bar(FVector(AxisX, OuterY + 0.38f, OuterZ + Hz), FVector(1.6f, 0.04f, 0.07f));
	}

	// Qor jarligi: og'izga olib boradigan 10 m lik yo'lak, ikki tomonida 2,2 m qor uyumi (minoradan ko'rinmaydi).
	// Har bir uyum - ikki qiya qor qatlami (tepasi 2 m), etagi yerga botib turadi.
	for (const float Side : { -1.f, 1.f })
	{
		const float CX = AxisX + Side * 4.2f;
		const float BH = 2.f, BHalf = 2.4f;
		const float BDeg = FMath::RadiansToDegrees(FMath::Atan2(BH, BHalf));
		const float BLen = FMath::Sqrt(BH * BH + BHalf * BHalf) + 1.2f;
		Slab(TEXT("Culvert_BermIn"), FVector(CX - Side * BHalf * 0.5f, OuterY + 5.2f, BermZ + BH * 0.5f - 0.5f), FVector(BLen, 10.f, 0.4f), Side * BDeg);
		Slab(TEXT("Culvert_BermOut"), FVector(CX + Side * BHalf * 0.5f, OuterY + 5.2f, BermZ + BH * 0.5f - 0.5f), FVector(BLen, 10.f, 0.4f), -Side * BDeg);
	}

	AddMapLabel(TEXT("C quvur"), FVector2D(AxisX, OuterY + 4.f));
	SetGrateCut(bGrateCut);
	UE_LOG(LogTemp, Display, TEXT("BURGUT_DRAIN tunnel %d bo'lak, ichki y=%.1f (z %.2f), tashqi y=%.1f (z %.2f), PW=%.1f"), SegY.Num(), InnerY, InnerZ, OuterY, OuterZ, PW);
}

void ABurgutGreybox::SetGrateCut(bool bCut)
{
	bGrateCut = bCut;
	GrateProgress = 0.f;
	TInlineComponentArray<UStaticMeshComponent*> Comps(this);
	for (UStaticMeshComponent* C : Comps)
	{
		if (C && (C == GrateComp || C->GetName().StartsWith(TEXT("Culvert_GrateBar"))))
		{
			C->SetVisibility(!bCut && C != GrateComp);
			C->SetHiddenInGame(bCut);
			C->SetCollisionEnabled((bCut || C != GrateComp) ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		}
	}
}

// -BurgutShot -BurgutDrainTest -BurgutNoGuards: tashqi og'izga borib panjarani kesadi, cho'kib tunneldan o'tadi.
void ABurgutGreybox::StartDrainTest()
{
	SetActorTickInterval(0.f);
	auto At = [this](float T, TFunction<void()> Fn)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Fn]() { Fn(); }), T, false);
	};
	auto Log = [this](const TCHAR* Step)
	{
		const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
		const FVector L = Hero ? ToLocalMeters(Hero->GetActorLocation()) : FVector::ZeroVector;
		UE_LOG(LogTemp, Display, TEXT("DRAIN_TEST %s | qahramon x %.1f y %.1f z %.2f | panjara kesilgan=%d progress=%.2f | ichkarida=%d"),
			Step, L.X, L.Y, L.Z, bGrateCut ? 1 : 0, GrateProgress, L.Y < PerimeterHalfWidthM - 1.f ? 1 : 0);
	};
	const float PW = PerimeterHalfWidthM;
	At(14.f, [this, PW]()
	{
		// Tashqaridan umumiy ko'rinish: jarlik va quvur ustidagi qor uyumi.
		const FVector Spot = ToWorld(FVector(-14.f, PW + 30.f, 0.f));
		TestTeleportHero(FVector(Spot.X, Spot.Y, 0.f), ToWorld(FVector(-28.f, PW + 12.f, 0.f)));
	});
	At(15.5f, []() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Drain_0_Tashqi.png"), false, false); });
	At(17.f, [this, PW]()
	{
		const FVector Spot = ToWorld(FVector(-28.f, PW + 21.8f, 0.f));
		const FVector Look = ToWorld(FVector(-28.f, PW, 0.f));
		TestTeleportHero(FVector(Spot.X, Spot.Y, 0.f), Look);
		if (ABurgutCharacter* Hero = Cast<ABurgutCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) { Hero->Crouch(); }
	});
	At(18.f, [Log]() { Log(TEXT("1 og'iz oldida")); });
	At(18.2f, [this, PW]() { TestMoveDir = (ToWorld(FVector(-28.f, PW, 0.f)) - ToWorld(FVector(-28.f, PW + 1.f, 0.f))).GetSafeNormal2D(); });
	At(20.f, [this, Log]() { TestMoveDir = FVector::ZeroVector; Log(TEXT("2 panjara oldida (kesilmagan - to'xtashi kerak)")); });
	At(20.5f, [this]() { bTestHoldE = true; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Drain_1_Panjara.png"), false, false); });
	At(26.f, [this, Log]() { bTestHoldE = false; Log(TEXT("3 E 5,5 s bosildi - kutilgan: kesilgan")); });
	At(26.2f, [this, PW]() { TestMoveDir = (ToWorld(FVector(-28.f, PW, 0.f)) - ToWorld(FVector(-28.f, PW + 1.f, 0.f))).GetSafeNormal2D(); });
	At(30.f, []() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Drain_2_Tunnel.png"), false, false); });
	At(32.f, [Log]() { Log(TEXT("4 tunnel ichida")); });
	At(46.f, [this, Log]() { Log(TEXT("5 20 s yurdi - kutilgan: ichkarida")); });
	At(46.5f, [this]() { TestMoveDir = FVector::ZeroVector; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Drain_3_Chiqish.png"), false, false); });
	At(48.f, []() { FGenericPlatformMisc::RequestExit(false); });
}
