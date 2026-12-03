// Burgut - greybox kublarini haqiqiy modellar bilan "kiyintirish".
// O'yin uchun kublar joyida qoladi (to'qnashuv, soqchilar ko'rishi, yorug'lik hisobi),
// faqat ko'rinmas qilinadi. Ustidan MOUT, Megascans va Megaplants modellari qo'yiladi.
// bRealModels = false qilinsa, yana oddiy kulrang maket ko'rinadi.

#include "BurgutGreybox.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Modellarning o'z o'lchamlari (sm), Saved/asset_dump.json dan olingan.
	constexpr float PanelLen = 250.f;     // devor paneli bo'yi
	constexpr float PanelThick = 10.f;    // devor paneli qalinligi
	constexpr float PanelFullH = 250.f;   // to'liq panel balandligi
	constexpr float PanelHalfH = 125.f;   // yarim panel balandligi
	constexpr float WireLen = 510.f;      // tikanli sim bo'lagi (SM_zjtmfhciy_2)
	constexpr float WireNetH = 120.f;     // devor ustidagi sim to'r balandligi

	template <typename T>
	T* FindAsset(const TCHAR* Path)
	{
		ConstructorHelpers::FObjectFinder<T> Finder(Path);
		return Finder.Succeeded() ? Finder.Object : nullptr;
	}
}

void ABurgutGreybox::LoadDressAssets()
{
	const FString W = TEXT("/Game/MOUT_Fabrication/Meshes/MOUTFabrications/ModularAssets/BreezeBlockKit/");
	const FString M = TEXT("/Game/MOUT_Fabrication/Meshes/");
	const FString F = TEXT("/Game/Fab/Megascans/3D/");

	WallFullMesh = FindAsset<UStaticMesh>(*(W + TEXT("Walls/SM_Wall_Plain_Full.SM_Wall_Plain_Full")));
	WallHalfMesh = FindAsset<UStaticMesh>(*(W + TEXT("Walls/HalfHeight/SM_Wall_Plain.SM_Wall_Plain")));
	WallWindowMesh = FindAsset<UStaticMesh>(*(W + TEXT("Walls/Windows/SM_Wall_WindowRegular_Full.SM_Wall_WindowRegular_Full")));
	WallDoorMesh = FindAsset<UStaticMesh>(*(W + TEXT("Walls/SM_Wall_Door_Full.SM_Wall_Door_Full")));
	FloorMesh = FindAsset<UStaticMesh>(*(W + TEXT("Flooring/FullSize/SM_Floor_Full.SM_Floor_Full")));

	HangarMesh = FindAsset<UStaticMesh>(TEXT("/Game/MOUT_Fabrication/Blueprints/Hangar/SM_Hangar.SM_Hangar"));
	GuardTowerMesh = FindAsset<UStaticMesh>(*(M + TEXT("Checkpoint/GuardTower/SM_GuardTower_01/SM_GuardTower_01.SM_GuardTower_01")));
	RadioTowerMesh = FindAsset<UStaticMesh>(*(M + TEXT("Communications/ATCandRadio/SM_RadioTower_01.SM_RadioTower_01")));
	MobileRadarMesh = FindAsset<UStaticMesh>(*(M + TEXT("Communications/MobileRadar/SM_MobileRadar_01.SM_MobileRadar_01")));

	SnowGroundMesh = FindAsset<UStaticMesh>(*(F + TEXT("Plowed_Snow_Ground_vcyhedzga/Raw/vcyhedzga_tier_0/StaticMeshes/vcyhedzga_tier_0.vcyhedzga_tier_0")));
	SnowBankMesh = FindAsset<UStaticMesh>(*(F + TEXT("Snow_Embankment_uhqffeyfa/Raw/uhqffeyfa_tier_0/StaticMeshes/uhqffeyfa_tier_0.uhqffeyfa_tier_0")));
	RockySnowMesh = FindAsset<UStaticMesh>(*(F + TEXT("Rocky_Snow_Pile_xfroec0qx/Raw/xfroec0qx_tier_0/StaticMeshes/xfroec0qx_tier_0.xfroec0qx_tier_0")));
	LedgeRockMesh = FindAsset<UStaticMesh>(*(F + TEXT("Nordic_Forest_Ledge_Rock_Large_tmrwaj1da/Raw/tmrwaj1da_tier_0/StaticMeshes/tmrwaj1da_tier_0.tmrwaj1da_tier_0")));
	BoulderMesh = FindAsset<UStaticMesh>(*(F + TEXT("Forest_Nordic_Rock_Boulder_Stone_Large_02_zcmjaf0/Raw/SM_zcmjaf0_tier_0/StaticMeshes/SM_zcmjaf0_tier_0.SM_zcmjaf0_tier_0")));
	BarbedWireMesh = FindAsset<UStaticMesh>(*(F + TEXT("Military_Trenches_Wire_Barbed_Set_zjtmfhciy/Raw/SM_zjtmfhciy_tier_0/StaticMeshes/SM_zjtmfhciy_2.SM_zjtmfhciy_2")));

	// MOUT ning asl materiallari Substance (.sbsar) ga bog'liq va UE 5.8 da ochilmaydi.
	// O'rniga Tools/create_materials.py yasagan materiallar qo'yiladi.
	BreezeBlockMat = FindAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_BreezeBlock.M_Burgut_BreezeBlock"));
	ConcreteMat = FindAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_Concrete.M_Burgut_Concrete"));

	// Tungi hayot: yonib turgan derazalar va chiroqlar.
	WindowGlowMat = FindAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_WindowGlow.M_Burgut_WindowGlow"));
	WallLampMesh = FindAsset<UStaticMesh>(*(M + TEXT("Barracks/SM_Lamps/SM_Lamp_01a.SM_Lamp_01a")));
	PoleLampMesh = FindAsset<UStaticMesh>(TEXT("/Game/MOUT_Fabrication/Meshes/MOUTFabrications/Props/SM_StreetLamps/SM_SingleLight_01.SM_SingleLight_01"));

	// Qor: takrorlanuvchi Megascans yuzalari (Tools/create_snow_materials.py).
	SnowFreshMat = FindAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_SnowFresh.M_Burgut_SnowFresh"));
	SnowTrampledMat = FindAsset<UMaterialInterface>(TEXT("/Game/Burgut/Materials/M_Burgut_SnowTrampled.M_Burgut_SnowTrampled"));

	// Norvegiya qoraqarag'aylari (Project Nature "Spruce Forest", yengil "low" versiyalar).
	const FString S = TEXT("/Game/PN_interactiveSpruceForest/Meshes/");
	const TCHAR* SpruceNames[] = {
		TEXT("half/low/spruce_half_01_low"), TEXT("half/low/spruce_half_02_low"), TEXT("half/low/spruce_half_03_low"), TEXT("half/low/spruce_half_04_low"),
		TEXT("full/low/spruce_full_01_low"), TEXT("full/low/spruce_full_02_low"), TEXT("full/low/spruce_full_03_low"),
		TEXT("small/spruce_small_05"), TEXT("small/spruce_small_06"), TEXT("small/spruce_small_07"),
	};
	const TCHAR* SmallNames[] = { TEXT("small/spruce_small_02"), TEXT("small/spruce_small_03"), TEXT("small/spruce_small_04") };
	for (const TCHAR* Rel : SmallNames)
	{
		const FString Name = FPaths::GetBaseFilename(Rel);
		if (UStaticMesh* Small = FindAsset<UStaticMesh>(*(S + Rel + TEXT(".") + Name)))
		{
			SmallSpruceMeshes.Add(Small);
		}
	}
	for (const TCHAR* Rel : SpruceNames)
	{
		const FString Name = FPaths::GetBaseFilename(Rel);
		if (UStaticMesh* Spruce = FindAsset<UStaticMesh>(*(S + Rel + TEXT(".") + Name)))
		{
			SpruceMeshes.Add(Spruce);
		}
	}
}

void ABurgutGreybox::AddInstance(UStaticMesh* Mesh, const FTransform& LocalCm, bool bCollide, UMaterialInterface* Override)
{
	if (!Mesh)
	{
		return;
	}

	// Bir xil model (va material) uchun bitta "instanced" komponent: yuzlab panel bitta chizish chaqiruvida chiziladi.
	const FName Key(*FString::Printf(TEXT("%s_%d_%s"), *Mesh->GetName(), bCollide ? 1 : 0, Override ? *Override->GetName() : TEXT("")));
	TObjectPtr<UInstancedStaticMeshComponent>* Found = DressInstances.Find(Key);
	UInstancedStaticMeshComponent* Ism = Found ? Found->Get() : nullptr;
	if (!Ism)
	{
		const FName UniqueName = MakeUniqueObjectName(this, UInstancedStaticMeshComponent::StaticClass(), FName(*(TEXT("Dress_") + Key.ToString())));
		Ism = NewObject<UInstancedStaticMeshComponent>(this, UniqueName);
		Ism->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Ism->SetStaticMesh(Mesh);
		Ism->SetupAttachment(RootComponent);
		Ism->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (Override)
		{
			Ism->SetMaterial(0, Override);
			Ism->SetCastShadow(false);
			Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			GlowInstances.Add(Ism);
		}
		else
		{
			FixBrokenMaterials(Ism, Mesh);
		}
		Ism->RegisterComponent();
		DressInstances.Add(Key, Ism);
	}
	Ism->AddInstance(LocalCm, /*bWorldSpace=*/false);
}

void ABurgutGreybox::FixBrokenMaterials(UMeshComponent* Comp, UStaticMesh* Mesh) const
{
	// Asl materiali ochilmagan slotlar kulrang to'r (WorldGridMaterial) bo'lib qoladi - ularni almashtiramiz.
	for (int32 i = 0; i < Mesh->GetStaticMaterials().Num(); ++i)
	{
		UMaterialInterface* Src = Mesh->GetMaterial(i);
		const UMaterial* Base = Src ? Src->GetBaseMaterial() : nullptr;
		if (Base && Base->GetName() != TEXT("WorldGridMaterial"))
		{
			continue;
		}
		const bool bConcrete = Src && Src->GetName().Contains(TEXT("Concrete")) && !Src->GetName().Contains(TEXT("Breeze"));
		if (UMaterialInterface* Replacement = bConcrete ? ConcreteMat.Get() : BreezeBlockMat.Get())
		{
			Comp->SetMaterial(i, Replacement);
		}
	}
}

bool ABurgutGreybox::ReplaceCollision(UStaticMeshComponent* GreyComp, const UStaticMesh* Mesh) const
{
	// Modelning o'z to'qnashuvi bo'lsa - u ishlatiladi, kulrang kub esa to'qnashuvsiz qoladi
	// (aks holda modelga mos kelmaydigan ko'rinmas devor paydo bo'ladi). Bo'lmasa - kub qoladi.
	const UBodySetup* Body = Mesh ? Mesh->GetBodySetup() : nullptr;
	const bool bHasCollision = Body && (Body->AggGeom.GetElementCount() > 0 || Body->CollisionTraceFlag == CTF_UseComplexAsSimple);
	if (bHasCollision && GreyComp)
	{
		GreyComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return bHasCollision;
}

void ABurgutGreybox::HideGreybox(UStaticMeshComponent* Comp)
{
	if (Comp)
	{
		// Ko'rinmaydi, lekin to'qnashuv va ko'rish chizig'ini to'sishda davom etadi.
		Comp->SetVisibility(false);
		Comp->SetHiddenInGame(true);
		Comp->SetCastShadow(false);
	}
}

void ABurgutGreybox::DressWall(const FVector& CenterM, const FVector& SizeM, bool bWindows, bool bDoorInMiddle, float GlowOffsetM)
{
	// Devorning uzun tomoni qaysi o'q bo'ylab.
	const bool bAlongX = SizeM.X >= SizeM.Y;
	const float Len = (bAlongX ? SizeM.X : SizeM.Y) * 100.f;
	const float Thick = (bAlongX ? SizeM.Y : SizeM.X) * 100.f;
	const float Height = SizeM.Z * 100.f;
	const FVector C = CenterM * 100.f;
	const float Bottom = C.Z - Height * 0.5f;

	// Ustunlar: 2,5 m lik panellar, devorga aniq sig'ishi uchun biroz cho'ziladi.
	const int32 Cols = FMath::Max(1, FMath::RoundToInt(Len / PanelLen));
	const float ScaleX = Len / (Cols * PanelLen);

	// Qatorlar: to'liq panellar, qoldiq katta bo'lsa yarim panel.
	TArray<bool> RowIsFull;
	float RowsSum = 0.f;
	const int32 FullRows = FMath::FloorToInt(Height / PanelFullH);
	if (FullRows == 0)
	{
		const int32 HalfRows = FMath::Max(1, FMath::RoundToInt(Height / PanelHalfH));
		for (int32 i = 0; i < HalfRows; ++i) { RowIsFull.Add(false); RowsSum += PanelHalfH; }
	}
	else
	{
		for (int32 i = 0; i < FullRows; ++i) { RowIsFull.Add(true); RowsSum += PanelFullH; }
		if (Height - FullRows * PanelFullH > PanelHalfH * 0.5f) { RowIsFull.Add(false); RowsSum += PanelHalfH; }
	}
	const float ScaleZ = Height / RowsSum;

	// Qalin devorga ikki tomondan panel, yupqasiga bitta o'rtadan.
	TArray<float> FaceOffsets;
	if (Thick >= 30.f)
	{
		FaceOffsets = { -(Thick * 0.5f - PanelThick * 0.5f), (Thick * 0.5f - PanelThick * 0.5f) };
	}
	else
	{
		FaceOffsets = { 0.f };
	}

	for (const float Offset : FaceOffsets)
	{
		float Z = Bottom;
		for (int32 Row = 0; Row < RowIsFull.Num(); ++Row)
		{
			for (int32 Col = 0; Col < Cols; ++Col)
			{
				UStaticMesh* Mesh = RowIsFull[Row] ? WallFullMesh.Get() : WallHalfMesh.Get();
				if (Row == 0 && RowIsFull[Row])
				{
					if (bDoorInMiddle && Col == Cols / 2)
					{
						Mesh = WallDoorMesh;
					}
					else if (bWindows && Col % 3 == 1)
					{
						Mesh = WallWindowMesh;
					}
				}

				const float Along = -Len * 0.5f + Col * PanelLen * ScaleX;
				FVector Pos;
				FRotator Rot;
				if (bAlongX)
				{
					// Panel: mahalliy X = dunyo X, qalinligi +Y tomonga.
					Pos = FVector(C.X + Along, C.Y + Offset - PanelThick * 0.5f, Z);
					Rot = FRotator::ZeroRotator;
				}
				else
				{
					// 90 gradusga burilgan: mahalliy X = dunyo +Y, qalinligi -X tomonga.
					Pos = FVector(C.X + Offset + PanelThick * 0.5f, C.Y + Along, Z);
					Rot = FRotator(0.f, 90.f, 0.f);
				}
				AddInstance(Mesh, FTransform(Rot, Pos, FVector(ScaleX, 1.f, ScaleZ)));
			}
			Z += (RowIsFull[Row] ? PanelFullH : PanelHalfH) * ScaleZ;
		}
	}

	// Deraza teshiklari ortida ichki yorug'lik: taxminan yarmi yonib turadi (hayotdagidek, hammasi emas).
	// Teshik o'lchami: panel ichida x = 77..173 sm, z = 103..200 sm.
	if (bWindows && CubeMesh && WindowGlowMat && RowIsFull.Num() > 0 && RowIsFull[0])
	{
		const float GlowOffset = GlowOffsetM * 100.f;
		for (int32 Col = 0; Col < Cols; ++Col)
		{
			if (Col % 3 != 1 || (bDoorInMiddle && Col == Cols / 2))
			{
				continue;
			}
			const float Roll = WindowRand.FRand();
			if (Roll > 0.55f)
			{
				continue;   // qorong'i xona
			}
			const bool bCool = Roll < 0.15f;   // lyuminessent lampa (sovuq oq)
			UMaterialInterface* Glow = bCool ? GlowCool.Get() : GlowWarm.Get();

			const float Along = -Len * 0.5f + Col * PanelLen * ScaleX + 125.f * ScaleX;
			const float Z = Bottom + 151.5f * ScaleZ;
			FVector Pos;
			FVector Scale;
			if (bAlongX)
			{
				Pos = FVector(C.X + Along, C.Y + GlowOffset, Z);
				Scale = FVector(0.96f * ScaleX, 0.02f, 0.97f * ScaleZ);
			}
			else
			{
				Pos = FVector(C.X + GlowOffset, C.Y + Along, Z);
				Scale = FVector(0.02f, 0.96f * ScaleX, 0.97f * ScaleZ);
			}
			AddInstance(CubeMesh, FTransform(FRotator::ZeroRotator, Pos, Scale), false, Glow);

			// Derazadan qorga tushadigan zaif yorug'lik (soyasiz, generatorga ulangan).
			AddAreaLight(Pos / 100.f, bCool ? FLinearColor(0.8f, 0.88f, 1.f) : FLinearColor(1.f, 0.7f, 0.42f), 35.f, 520.f, false, false);
		}
	}
}

UPointLightComponent* ABurgutGreybox::AddAreaLight(const FVector& PosM, const FLinearColor& Color, float Candelas, float RadiusCm, bool bShadows, bool bCountsForStealth)
{
	const FName UniqueName = MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), FName(TEXT("Dress_Light")));
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, UniqueName);
	Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(PosM * 100.f);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Candelas);
	Light->SetAttenuationRadius(RadiusCm);
	Light->SetLightColor(Color);
	Light->SetCastShadows(bShadows);
	Light->SetVolumetricScatteringIntensity(bShadows ? 1.f : 0.f);
	Light->RegisterComponent();
	AreaLights.Add(Light);
	if (bCountsForStealth)
	{
		StealthLights.Add(Light);
	}
	return Light;
}

void ABurgutGreybox::AddWallLamp(const FVector& PosM, float OutwardYawDeg)
{
	// MOUT devor chirog'i: qo'li mahalliy -Y tomonga chiqadi, shuning uchun -90 burilish = tashqariga.
	AddSingleMesh(WallLampMesh, PosM * 100.f, OutwardYawDeg - 90.f, FVector(1.3f));
	const FVector Out(FMath::Cos(FMath::DegreesToRadians(OutwardYawDeg)), FMath::Sin(FMath::DegreesToRadians(OutwardYawDeg)), 0.f);
	// Iliq natriy chirog'i: eshik oldini yoritadi, soyasi bor, o'yinchini ko'rsatadi.
	AddAreaLight(PosM + Out * 0.55f - FVector(0.f, 0.f, 0.15f), FLinearColor(1.f, 0.62f, 0.3f), 260.f, 1000.f, true, true);
}

void ABurgutGreybox::AddPoleLamp(const FVector& PosM, float YawDeg)
{
	// Ustunli LED chiroq (4,1 m), qo'li mahalliy +Y tomonga.
	AddSingleMesh(PoleLampMesh, PosM * 100.f, YawDeg, FVector::OneVector);
	const FVector Arm(-FMath::Sin(FMath::DegreesToRadians(YawDeg)), FMath::Cos(FMath::DegreesToRadians(YawDeg)), 0.f);
	AddAreaLight(PosM + Arm * 1.35f + FVector(0.f, 0.f, 3.9f), FLinearColor(0.86f, 0.92f, 1.f), 700.f, 1500.f, true, true);
}

void ABurgutGreybox::DressSlab(const FVector& CenterM, const FVector& SizeM)
{
	// Tom yoki pol: 2,5 x 2,5 m lik plitalar.
	const FVector C = CenterM * 100.f;
	const FVector S = SizeM * 100.f;
	const int32 Nx = FMath::Max(1, FMath::RoundToInt(S.X / PanelLen));
	const int32 Ny = FMath::Max(1, FMath::RoundToInt(S.Y / PanelLen));
	const FVector Scale(S.X / (Nx * PanelLen), S.Y / (Ny * PanelLen), FMath::Max(S.Z, 5.f) / 10.f);
	for (int32 Ix = 0; Ix < Nx; ++Ix)
	{
		for (int32 Iy = 0; Iy < Ny; ++Iy)
		{
			const FVector Pos(C.X - S.X * 0.5f + Ix * PanelLen * Scale.X, C.Y - S.Y * 0.5f + Iy * PanelLen * Scale.Y, C.Z - FMath::Max(S.Z, 5.f) * 0.5f);
			AddInstance(FloorMesh, FTransform(FRotator::ZeroRotator, Pos, Scale));
		}
	}
}

void ABurgutGreybox::DressBarbedWire(const FVector& CenterM, const FVector& SizeM)
{
	// Sim to'r ustidagi tikanli sim spirali.
	const bool bAlongX = SizeM.X >= SizeM.Y;
	const float Len = (bAlongX ? SizeM.X : SizeM.Y) * 100.f;
	const FVector C = CenterM * 100.f;
	const float Top = C.Z + SizeM.Z * 50.f + WireNetH + 10.f;
	const int32 N = FMath::Max(1, FMath::RoundToInt(Len / WireLen));
	const float ScaleX = Len / (N * WireLen);
	for (int32 i = 0; i < N; ++i)
	{
		const float Along = -Len * 0.5f + i * WireLen * ScaleX + 4.f * ScaleX;
		const FVector Pos = bAlongX ? FVector(C.X + Along, C.Y, Top) : FVector(C.X, C.Y + Along, Top);
		AddInstance(BarbedWireMesh, FTransform(FRotator(0.f, bAlongX ? 0.f : 90.f, 0.f), Pos, FVector(ScaleX, 1.f, 1.f)));
	}
}

UInstancedStaticMeshComponent* ABurgutGreybox::GetWireNetInstances(const TCHAR* KeyName, bool bShadows)
{
	const FName Key(KeyName);
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = DressInstances.Find(Key))
	{
		return Found->Get();
	}
	UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(this, MakeUniqueObjectName(this, UInstancedStaticMeshComponent::StaticClass(), Key));
	Ism->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Ism->SetStaticMesh(CubeMesh);
	Ism->SetupAttachment(RootComponent);
	Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ism->SetCastShadow(bShadows);
	// Rux qoplangan och kulrang metall: tunda qorong'i osmon fonida ko'rinib tursin.
	if (GridGrayMat)
	{
		Ism->SetMaterial(0, GridGrayMat);
	}
	Ism->RegisterComponent();
	DressInstances.Add(Key, Ism);
	return Ism;
}

void ABurgutGreybox::DressWireFence(const FVector& CenterM, const FVector& SizeM)
{
	// Devor ustidagi sim to'r: har ~2,5 m da metall ustun, orasida 5 qator gorizontal sim
	// va har oraliqda X shaklidagi ikki sim (to'r ko'rinishi). To'qnashuvi yo'q: devorning o'zi to'sadi.
	if (!CubeMesh)
	{
		return;
	}
	UInstancedStaticMeshComponent* Posts = GetWireNetInstances(TEXT("WireNet_Posts"), true);
	UInstancedStaticMeshComponent* Strands = GetWireNetInstances(TEXT("WireNet_Strands"), false);

	const bool bAlongX = SizeM.X >= SizeM.Y;
	const float Len = (bAlongX ? SizeM.X : SizeM.Y) * 100.f;
	const FVector C = CenterM * 100.f;
	const float Top = C.Z + SizeM.Z * 50.f;
	const float Yaw = bAlongX ? 0.f : 90.f;
	const int32 N = FMath::Max(1, FMath::RoundToInt(Len / PanelLen));
	const float Step = Len / N;
	auto At = [&](float Along, float Up)
	{
		return bAlongX ? FVector(C.X + Along, C.Y, Top + Up) : FVector(C.X, C.Y + Along, Top + Up);
	};

	// Ustunlar (6 x 6 sm).
	for (int32 i = 0; i <= N; ++i)
	{
		Posts->AddInstance(FTransform(FRotator::ZeroRotator, At(-Len * 0.5f + i * Step, WireNetH * 0.5f), FVector(0.06f, 0.06f, WireNetH / 100.f)), false);
	}

	// Gorizontal simlar (2,5 sm).
	for (int32 k = 0; k < 5; ++k)
	{
		const float Up = 12.f + k * (WireNetH - 14.f) / 4.f;
		Strands->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), At(0.f, Up), FVector(Len / 100.f, 0.025f, 0.025f)), false);
	}

	// Har oraliqda X shaklidagi simlar.
	const float DiagLen = FMath::Sqrt(FMath::Square(Step) + FMath::Square(WireNetH - 12.f));
	const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(WireNetH - 12.f, Step));
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Mid = At(-Len * 0.5f + (i + 0.5f) * Step, 6.f + WireNetH * 0.5f);
		Strands->AddInstance(FTransform(FRotator(Pitch, Yaw, 0.f), Mid, FVector(DiagLen / 100.f, 0.02f, 0.02f)), false);
		Strands->AddInstance(FTransform(FRotator(-Pitch, Yaw, 0.f), Mid, FVector(DiagLen / 100.f, 0.02f, 0.02f)), false);
	}
}

void ABurgutGreybox::AddSingleMesh(UStaticMesh* Mesh, const FVector& PosCm, float YawDeg, const FVector& Scale, bool bCollide)
{
	AddInstance(Mesh, FTransform(FRotator(0.f, YawDeg, 0.f), PosCm, Scale), bCollide);
}

void ABurgutGreybox::DressBase()
{
	if (!bRealModels)
	{
		return;
	}

	// Yonib turgan derazalar: iliq (cho'g'lanma lampa) va sovuq (lyuminessent) yorug'lik.
	WindowRand.Initialize(2026);
	if (WindowGlowMat)
	{
		GlowWarm = UMaterialInstanceDynamic::Create(WindowGlowMat, this, TEXT("Glow_Warm"));
		GlowWarm->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.66f, 0.36f));
		GlowWarm->SetScalarParameterValue(TEXT("Strength"), WindowGlowStrength);
		GlowCool = UMaterialInstanceDynamic::Create(WindowGlowMat, this, TEXT("Glow_Cool"));
		GlowCool->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.78f, 0.88f, 1.f));
		GlowCool->SetScalarParameterValue(TEXT("Strength"), WindowGlowStrength);
	}

	// --- 1. Greybox qismlarini nomiga qarab almashtiramiz ---
	for (const FGreyPiece& Piece : GreyPieces)
	{
		const FString& N = Piece.Name;
		const FVector& C = Piece.CenterM;
		const FVector& S = Piece.SizeM;
		bool bReplaced = true;

		if (N == TEXT("Ground") || N.StartsWith(TEXT("Hill")))
		{
			// Tashqaridagi yer va tepalik: toza, shamol uchirgan qor.
			if (SnowFreshMat && Piece.Comp)
			{
				Piece.Comp->SetMaterial(0, SnowFreshMat);
			}
			bReplaced = false;
		}
		else if (N == TEXT("Ground_Yard"))
		{
			// Baza hovlisi: oyoq bosgan, iflos qor.
			if (SnowTrampledMat && Piece.Comp)
			{
				Piece.Comp->SetMaterial(0, SnowTrampledMat);
			}
			bReplaced = false;
		}
		else if (N.StartsWith(TEXT("Fence_")))
		{
			// Perimetr: yaxlit 4 m beton devor (kubning o'zi beton material bilan), ustida sim to'r va tikanli sim.
			if (ConcreteMat && Piece.Comp)
			{
				Piece.Comp->SetMaterial(0, ConcreteMat);
			}
			DressWireFence(C, S);
			DressBarbedWire(C, S);
			bReplaced = false;
		}
		else if (N.Contains(TEXT("Roof")))
		{
			DressSlab(C, S);
		}
		else if (N.StartsWith(TEXT("Main_")) || N.StartsWith(TEXT("Server_Wall")) || N.StartsWith(TEXT("Server_DoorTop"))
			|| (N.StartsWith(TEXT("CamRoom_")) && !N.Contains(TEXT("Desk"))) || N.StartsWith(TEXT("GenShed_")) || N.StartsWith(TEXT("Barracks_")))
		{
			// Tashqi devorlarda derazalar bo'ladi (bino ichidagi server devoridan tashqari).
			const bool bOuter = N.StartsWith(TEXT("Main_")) || N.StartsWith(TEXT("CamRoom_")) || N.StartsWith(TEXT("Barracks_"));
			DressWall(C, S, bOuter && !N.Contains(TEXT("DoorTop")), false);
		}
		else if (N == TEXT("Garage") && HangarMesh)
		{
			// Angar 20 x 18 x 7,5 m - garaj o'lchamiga kichraytiriladi.
			const FVector HangarSize(2009.f, 1839.f, 753.f);
			const FVector Scale(S.X * 100.f / HangarSize.X, S.Y * 100.f / HangarSize.Y, S.Z * 100.f / HangarSize.Z);
			const FVector HangarPivot(-996.f + HangarSize.X * 0.5f, -914.f + HangarSize.Y * 0.5f, 0.f);
			AddSingleMesh(HangarMesh, FVector(C.X * 100.f, C.Y * 100.f, 0.f) - HangarPivot * Scale, 0.f, Scale, ReplaceCollision(Piece.Comp, HangarMesh));
		}
		else if (N.StartsWith(TEXT("WatchTower_")) && GuardTowerMesh)
		{
			// Minora 3,9 x 5,3 x 7,2 m, kuzatuv maydonchasi 5,4 m balandlikda.
			const FVector TowerPivot(0.5f, 85.f, 0.f);
			AddSingleMesh(GuardTowerMesh, FVector(C.X * 100.f, C.Y * 100.f, 0.f) - TowerPivot, 0.f, FVector::OneVector, ReplaceCollision(Piece.Comp, GuardTowerMesh));
		}
		else if (N == TEXT("Radar_Tower") && RadioTowerMesh)
		{
			// Tomdagi panjarali antenna (9,2 m lik minoraning 40 foizi).
			AddSingleMesh(RadioTowerMesh, FVector(C.X * 100.f, C.Y * 100.f, 620.f), 30.f, FVector(0.4f));
		}
		else if (N == TEXT("Radar_Dish"))
		{
			// Antenna bilan birga almashtirildi.
		}
		else if (N == TEXT("Truck") && MobileRadarMesh)
		{
			// Radar o'rnatilgan harbiy yuk mashinasi.
			AddSingleMesh(MobileRadarMesh, FVector(C.X * 100.f, C.Y * 100.f, 0.f), 0.f, FVector::OneVector, ReplaceCollision(Piece.Comp, MobileRadarMesh));
		}
		else
		{
			bReplaced = false;
		}

		if (bReplaced)
		{
			HideGreybox(Piece.Comp);
		}
	}

	// Eshiklar ustidagi chiroqlar (yaqinida o'yinchi soqchilarga ko'rinadi).
	if (WallLampMesh)
	{
		AddWallLamp(FVector(17.75f, 0.f, 4.3f), 180.f);    // bosh bino, janubiy eshik
		AddWallLamp(FVector(32.25f, 0.f, 4.3f), 0.f);      // bosh bino, shimoliy eshik
		AddWallLamp(FVector(-2.2f, 21.f, 2.75f), 180.f);   // kamera xonasi eshigi
		AddWallLamp(FVector(-2.1f, -20.8f, 2.55f), 180.f); // kazarma eshigi
		AddWallLamp(FVector(-2.1f, 3.8f, 3.4f), 180.f);    // generator shiyponi
	}
	// Markaziy yo'ldagi ikki ustunli chiroq. Garaj va yashiklar orti qorong'i qoladi.
	if (PoleLampMesh)
	{
		AddPoleLamp(FVector(12.5f, -8.f, 0.f), 90.f);
		AddPoleLamp(FVector(12.5f, 8.f, 0.f), 90.f);
	}

	// Bino ichidagi pollar (aks holda ichkarida qor ko'rinadi).
	DressSlab(FVector(25.f, 0.f, 0.f), FVector(14.f, 24.f, 0.1f));   // bosh bino
	DressSlab(FVector(2.f, 22.f, 0.f), FVector(8.f, 12.f, 0.1f));    // kamera xonasi
	DressSlab(FVector(2.f, 0.f, 0.f), FVector(8.f, 10.f, 0.1f));     // generator shiyponi
	DressSlab(FVector(2.f, -22.f, 0.f), FVector(8.f, 14.f, 0.1f));   // kazarma

	DressEnvironment();
}

void ABurgutGreybox::DressEnvironment()
{
	FRandomStream Rand(1986);

	// Yer endi takrorlanuvchi qor materiali bilan qoplanadi (DressBase), skan bo'laklari kerak emas.

	// --- Devor tagidagi qor uyumlari (tashqi tomonda, darvoza va teshiklardan uzoqroqda) ---
	if (SnowBankMesh)
	{
		struct FRun { FVector2D Start; FVector2D Dir; float Len; FVector2D Out; float Yaw; };
		const FRun Runs[] = {
			{ FVector2D(-40.f, -40.f), FVector2D(1.f, 0.f), 80.f, FVector2D(0.f, -1.f), 0.f },    // g'arbiy devor
			{ FVector2D(-40.f, 40.f), FVector2D(1.f, 0.f), 80.f, FVector2D(0.f, 1.f), 0.f },      // sharqiy devor
			{ FVector2D(-40.f, -40.f), FVector2D(0.f, 1.f), 80.f, FVector2D(-1.f, 0.f), 90.f },   // janubiy devor
			{ FVector2D(40.f, -40.f), FVector2D(0.f, 1.f), 80.f, FVector2D(1.f, 0.f), 90.f },     // shimoliy devor
		};
		const FVector2D Openings[] = { FVector2D(-10.5f, -40.f), FVector2D(-40.f, 0.f), FVector2D(-28.f, 40.f), FVector2D(40.f, 0.f) };
		for (const FRun& Run : Runs)
		{
			for (float D = 4.f; D < Run.Len - 2.f; D += Rand.FRandRange(7.f, 12.f))
			{
				const FVector2D P = Run.Start + Run.Dir * D + Run.Out * 1.6f;
				bool bNearOpening = false;
				for (const FVector2D& O : Openings)
				{
					bNearOpening |= FVector2D::Distance(P, O) < 6.f;
				}
				if (bNearOpening)
				{
					continue;
				}
				const float S = Rand.FRandRange(0.8f, 1.3f);
				AddSingleMesh(SnowBankMesh, FVector(P.X * 100.f, P.Y * 100.f, -5.f), Run.Yaw + Rand.FRandRange(-8.f, 8.f), FVector(S, S, S * 0.9f));
			}
		}
	}

	// Tayyor tog'-manzarada qoyalar, tepalik va o'rmon darajaning o'zida bor.
	if (bUseLevelEnvironment)
	{
		return;
	}

	// --- Tepalik atrofidagi qoyalar va toshli qor uyumlari (qiyaliklarga tegmaydi) ---
	if (LedgeRockMesh)
	{
		// Tepalikning janubiy tik yonbag'ri bo'ylab.
		AddSingleMesh(LedgeRockMesh, FVector(-10520.f, -380.f, 250.f), 90.f, FVector(1.6f), true);
		AddSingleMesh(LedgeRockMesh, FVector(-10520.f, 420.f, 260.f), 95.f, FVector(1.5f), true);
	}
	if (BoulderMesh)
	{
		AddSingleMesh(BoulderMesh, FVector(-8200.f, -2000.f, 0.f), 30.f, FVector(0.8f), true);
		AddSingleMesh(BoulderMesh, FVector(-8300.f, 2100.f, 0.f), 200.f, FVector(0.9f), true);
		AddSingleMesh(BoulderMesh, FVector(-11200.f, -1800.f, 0.f), 110.f, FVector(1.1f), true);
		AddSingleMesh(BoulderMesh, FVector(6500.f, 1400.f, 0.f), 60.f, FVector(0.7f), true);
	}
	if (RockySnowMesh)
	{
		const FVector Spots[] = {
			FVector(-6200.f, -1200.f, 0.f), FVector(-6000.f, 1500.f, 0.f), FVector(-5200.f, -2600.f, 0.f),
			FVector(-4700.f, 3300.f, 0.f), FVector(-11000.f, 2600.f, 0.f), FVector(5200.f, -2800.f, 0.f),
		};
		for (const FVector& Spot : Spots)
		{
			AddSingleMesh(RockySnowMesh, Spot, Rand.FRandRange(0.f, 360.f), FVector(Rand.FRandRange(0.8f, 1.2f)), true);
		}
	}

	// --- Qoraqarag'aylar: bazani o'rab turgan o'rmon ---
	// Bazaga yaqin (55-75 m) siyrak - soqchilar ko'radi va o'yinchi yashirina oladi,
	// uzoqda (75 m dan keyin) zich o'rmon. Yo'llar va vertolyot maydonchasi ochiq qoladi.
	if (SpruceMeshes.Num() > 0)
	{
		auto IsBlocked = [](const FVector2D& P)
		{
			const bool bInBase = FMath::Abs(P.X) < 52.f && FMath::Abs(P.Y) < 52.f;
			const bool bHillPath = P.X < -45.f && P.X > -128.f && FMath::Abs(P.Y) < 34.f;
			const bool bHelipad = P.X > 40.f && P.X < 78.f && FMath::Abs(P.Y) < 20.f;
			return bInBase || bHillPath || bHelipad;
		};

		int32 Placed = 0;
		for (int32 Try = 0; Try < 6000 && Placed < 260; ++Try)
		{
			const FVector2D P(Rand.FRandRange(-185.f, 160.f), Rand.FRandRange(-170.f, 170.f));
			if (IsBlocked(P))
			{
				continue;
			}
			// Bazadan uzoqlashgan sari o'rmon zichlashadi.
			const float Dist = FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y));
			const float Keep = Dist < 75.f ? 0.25f : 1.f;
			if (Rand.FRand() > Keep)
			{
				continue;
			}
			UStaticMesh* Mesh = SpruceMeshes[Rand.RandRange(0, SpruceMeshes.Num() - 1)];
			const float Scale = Rand.FRandRange(0.8f, 1.2f);
			AddSingleMesh(Mesh, FVector(P.X * 100.f, P.Y * 100.f, 0.f), Rand.FRandRange(0.f, 360.f), FVector(Scale));
			++Placed;
		}

		// Daraxtlar orasidagi kichik archa nihollari.
		if (SmallSpruceMeshes.Num() > 0)
		{
			int32 Saplings = 0;
			for (int32 Try = 0; Try < 3000 && Saplings < 160; ++Try)
			{
				const FVector2D P(Rand.FRandRange(-170.f, 150.f), Rand.FRandRange(-160.f, 160.f));
				if (IsBlocked(P))
				{
					continue;
				}
				UStaticMesh* Mesh = SmallSpruceMeshes[Rand.RandRange(0, SmallSpruceMeshes.Num() - 1)];
				AddSingleMesh(Mesh, FVector(P.X * 100.f, P.Y * 100.f, 0.f), Rand.FRandRange(0.f, 360.f), FVector(Rand.FRandRange(0.8f, 1.4f)));
				++Saplings;
			}
		}

		// 300 m dan uzoqdagi daraxtlar chizilmaydi (tuman ortida baribir ko'rinmaydi).
		for (const TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : DressInstances)
		{
			if (Pair.Key.ToString().Contains(TEXT("spruce")) && Pair.Value)
			{
				Pair.Value->SetCullDistances(0, 30000);
			}
		}
	}
}
