#include "BurgutForest.h"

#include "BurgutGreybox.h"
#include "BurgutRadar.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Math/RandomStream.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum EForestKind : int32 { Big = 0, Mid = 1, Small = 2 };

	UStaticMesh* LoadMesh(const FString& Path)
	{
		ConstructorHelpers::FObjectFinder<UStaticMesh> Finder(*Path);
		return Finder.Succeeded() ? Finder.Object : nullptr;
	}

	float SegmentDistance(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D AB = B - A;
		const float Len2 = AB.SizeSquared();
		const float T = Len2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.f, 1.f) : 0.f;
		return FVector2D::Distance(P, A + AB * T);
	}
}

ABurgutForest::ABurgutForest()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);

	// Qishki (qor bosgan) qoraqarag'aylar. "low" versiyalar: 5 ta LOD, oxirgisi yassi rasm (impostor).
	const FString W = TEXT("/Game/PN_interactiveSpruceForest/ExampleContent/Winter/Meshes/");
	const TCHAR* BigNames[] = {
		TEXT("full/low/winter_spruce_full_01_low"), TEXT("full/low/winter_spruce_full_02_low"), TEXT("full/low/winter_spruce_full_03_low"),
		TEXT("half/low/winter_spruce_half_01_low"), TEXT("half/low/winter_spruce_half_02_low"), TEXT("half/low/winter_spruce_half_04_low"),
	};
	const TCHAR* MidNames[] = { TEXT("small/winter_spruce_small_05"), TEXT("small/winter_spruce_small_06"), TEXT("small/winter_spruce_small_07") };
	const TCHAR* SmallNames[] = { TEXT("small/winter_spruce_small_02"), TEXT("small/winter_spruce_small_03"), TEXT("small/winter_spruce_small_04") };

	auto Load = [&W](const TCHAR* Rel, TArray<TObjectPtr<UStaticMesh>>& Out)
	{
		const FString Name = FPaths::GetBaseFilename(Rel);
		if (UStaticMesh* Mesh = LoadMesh(W + Rel + TEXT(".") + Name))
		{
			Out.Add(Mesh);
		}
	};
	for (const TCHAR* N : BigNames) { Load(N, BigMeshes); }
	for (const TCHAR* N : MidNames) { Load(N, MidMeshes); }
	for (const TCHAR* N : SmallNames) { Load(N, SmallMeshes); }

	// Bazaning shimoliy darvozasidan fyord bo'yidagi evakuatsiya nuqtasigacha (Lvl_Norway uchun).
	RouteM = { FVector2D(-105.f, 40.f), FVector2D(-60.f, 150.f), FVector2D(10.f, 280.f), FVector2D(120.f, 420.f), FVector2D(230.f, 500.f), FVector2D(290.f, 530.f) };
	// 9 va 10-soqchilarning patrul yo'laklari (ABurgutGreybox::BeginPlay bilan bir xil).
	ClearLanesM = { FVector2D(-30.f, 250.f), FVector2D(90.f, 360.f), FVector2D(190.f, 460.f), FVector2D(250.f, 430.f) };
}

float ABurgutForest::Noise(float X, float Y) const
{
	// Ikki qatlamli Perlin shovqini: katta o'rmon to'dalari (110 m) va ularning notekis chetlari (40 m).
	const FVector2D Off(Seed * 0.731f, Seed * 0.417f);
	const float Large = FMath::PerlinNoise2D(FVector2D(X, Y) / 110.f + Off);
	const float Fine = FMath::PerlinNoise2D(FVector2D(X, Y) / 40.f + Off * 1.7f + FVector2D(37.1f, 91.7f));
	return 0.65f * Large * 1.6f + 0.35f * Fine * 1.6f;
}

float ABurgutForest::RouteDistance(const FVector2D& P) const
{
	float Best = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < RouteM.Num(); ++i)
	{
		Best = FMath::Min(Best, SegmentDistance(P, RouteM[i], RouteM[i + 1]));
	}
	return Best;
}

float ABurgutForest::LaneDistance(const FVector2D& P) const
{
	float Best = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < ClearLanesM.Num(); i += 2)
	{
		Best = FMath::Min(Best, SegmentDistance(P, ClearLanesM[i], ClearLanesM[i + 1]));
	}
	return Best;
}

bool ABurgutForest::TraceGround(const FVector2D& PM, FHitResult& OutHit) const
{
	const FVector Start(PM.X * 100.f, PM.Y * 100.f, 80000.f);
	const FVector End(PM.X * 100.f, PM.Y * 100.f, -20000.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BurgutForestTrace), false, this);
	if (!GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, Params))
	{
		return false;
	}
	// Yo'l, qoya, bino yoki boshqa daraxtga tushsa - bu joy yaramaydi.
	return !TerrainActor || OutHit.GetActor() == TerrainActor;
}

UHierarchicalInstancedStaticMeshComponent* ABurgutForest::MakeHism(UStaticMesh* Mesh, int32 Kind)
{
	const FName Name = MakeUniqueObjectName(this, UHierarchicalInstancedStaticMeshComponent::StaticClass(), FName(*FString::Printf(TEXT("Forest_%s"), *Mesh->GetName())));
	UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, Name);
	Comp->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Comp->SetMobility(EComponentMobility::Static);
	Comp->SetStaticMesh(Mesh);
	Comp->SetupAttachment(RootComponent);

	const float CullEnd = Kind == Big ? BigCullEndM : (Kind == Mid ? MidCullEndM : SmallCullEndM);
	const float CullStart = Kind == Big ? BigCullStartM : CullEnd * 0.8f;
	Comp->SetCullDistances(FMath::RoundToInt(CullStart * 100.f), FMath::RoundToInt(CullEnd * 100.f));
	Comp->SetCastShadow(Kind != Small);
	Comp->bAffectDistanceFieldLighting = false;   // 20 mingdan ortiq daraxt uchun xotira tejaladi
	Comp->WorldPositionOffsetDisableDistance = FMath::RoundToInt(WindSwayDistanceM * 100.f);
	// Shamolda tebranayotgan daraxt virtual soya keshini har kadrda buzadi (o'rmonda ~45 FPS).
	// Soya keshi qotiriladi: daraxtlar tebranadi, soyasi joyida turadi (tunda sezilmaydi). O'lchov 11-dek: 45 -> 62 FPS.
	Comp->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Static;

	if (Kind == Big)
	{
		// Tana to'qnashuvi: qahramon daraxtdan o'tib ketmaydi, soqchi ko'zini to'sadi.
		Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Comp->SetCollisionResponseToAllChannels(ECR_Block);
		Comp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	else
	{
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Comp->RegisterComponent();
	return Comp;
}

void ABurgutForest::BeginPlay()
{
	Super::BeginPlay();

	// Darajada saqlangan daraxtlarga ham (OnConstruction qayta ishlamasa) soya keshi sozlamasi.
	TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Comps(this);
	for (UHierarchicalInstancedStaticMeshComponent* Comp : Comps)
	{
		if (Comp->ShadowCacheInvalidationBehavior != EShadowCacheInvalidationBehavior::Static)
		{
			Comp->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Static;
			Comp->MarkRenderStateDirty();
		}
	}
}

void ABurgutForest::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	PlacedBig = PlacedMid = PlacedSmall = 0;
	UWorld* World = GetWorld();
	if (!bGenerate || !World || BigMeshes.Num() == 0)
	{
		return;
	}

	// Baza va evakuatsiya nuqtasi (bo'lsa).
	const ABurgutGreybox* Base = nullptr;
	for (TActorIterator<ABurgutGreybox> It(World); It; ++It)
	{
		Base = *It;
		break;
	}
	FVector2D EvacM(TNumericLimits<float>::Max());
	if (Base)
	{
		const FVector Evac = Base->GetEvacWorldLocation();
		EvacM = FVector2D(Evac.X, Evac.Y) / 100.f;
	}

	// Radar postlari atrofi ochiq qoladi.
	TArray<FVector4f> RadarClear;   // X, Y (metr), radius
	for (TActorIterator<ABurgutRadar> It(World); It; ++It)
	{
		const FVector L = It->GetActorLocation() / 100.f;
		RadarClear.Add(FVector4f(float(L.X), float(L.Y), It->ClearRadiusM, 0.f));
	}

	// Har bir daraxt turi uchun alohida HISM, avval transformlarni yig'amiz, keyin birdaniga qo'shamiz.
	TArray<TArray<FTransform>> BigT, MidT, SmallT;
	BigT.SetNum(BigMeshes.Num());
	MidT.SetNum(MidMeshes.Num());
	SmallT.SetNum(SmallMeshes.Num());

	FRandomStream Rand(Seed);
	const float Step = SpacingM;
	const float MinZ = FMath::Cos(FMath::DegreesToRadians(MaxSlopeDeg));
	const FVector2D Min = AreaCenterM - AreaHalfSizeM;
	const FVector2D Max = AreaCenterM + AreaHalfSizeM;

	for (float GX = Min.X; GX < Max.X; GX += Step)
	{
		for (float GY = Min.Y; GY < Max.Y; GY += Step)
		{
			// Tasodif har nuqtada bir xil miqdorda olinadi: o'rmon shakli nur natijasiga bog'liq bo'lmaydi.
			const FVector2D P(GX + Rand.FRandRange(-0.45f, 0.45f) * Step, GY + Rand.FRandRange(-0.45f, 0.45f) * Step);
			const float RKeep = Rand.FRand();
			const float RLone = Rand.FRand();
			const float RKind = Rand.FRand();
			const float RMesh = Rand.FRand();
			const float RScale = Rand.FRand();
			const float RYaw = Rand.FRand();
			const float RSapling = Rand.FRand();
			const float RSapAngle = Rand.FRand();

			// --- 1. Arzon tekshiruvlar (nursiz) ---
			float Keep = 1.f;
			float Threshold = PatchThreshold;
			float BaseDist = TNumericLimits<float>::Max();
			if (Base)
			{
				const FVector L = Base->ToLocalMeters(FVector(P.X * 100.f, P.Y * 100.f, Base->GetActorLocation().Z));
				const float LX = float(L.X);
				const float LY = float(L.Y);
				const float DX = FMath::Max3(-Base->PerimeterSouthM - LX, 0.f, LX - (Base->PerimeterNorthM + 15.f));   // shimolda dushman vertolyot maydonchasi
				const float DY = FMath::Max(FMath::Abs(LY) - Base->PerimeterHalfWidthM, 0.f);
				BaseDist = FMath::Sqrt(DX * DX + DY * DY);
				if (BaseDist < BaseClearM)
				{
					continue;
				}
				if (BaseDist < BaseSparseM)
				{
					Keep *= 0.3f;
				}
			}
			const float EvacDist = FVector2D::Distance(P, EvacM);
			if (EvacDist < EvacClearM || LaneDistance(P) < LaneClearM)
			{
				continue;
			}
			bool bNearRadar = false;
			for (const FVector4f& RC : RadarClear)
			{
				bNearRadar |= FVector2D::Distance(P, FVector2D(RC.X, RC.Y)) < RC.Z;
			}
			if (bNearRadar)
			{
				continue;
			}
			if (RouteDistance(P) < RouteWidthM && BaseDist >= BaseSparseM)
			{
				Threshold = RouteThreshold;
			}
			if (EvacDist < EvacClearM + 50.f)
			{
				Threshold = EvacThreshold;
			}
			if (Noise(P.X, P.Y) < Threshold && RLone > LoneTreeChance)
			{
				continue;
			}

			// --- 2. Yer: balandlik, qiyalik, nima ustida ---
			FHitResult Hit;
			if (!TraceGround(P, Hit))
			{
				continue;
			}
			const float HeightM = float(Hit.ImpactPoint.Z) / 100.f;
			if (HeightM < MinHeightM || Hit.ImpactNormal.Z < MinZ)
			{
				continue;
			}
			if (HeightM > TreelineStartM)
			{
				Keep *= FMath::Clamp(1.f - (HeightM - TreelineStartM) / FMath::Max(1.f, TreelineEndM - TreelineStartM), 0.f, 1.f);
			}
			if (RKeep > Keep)
			{
				continue;
			}
			// Atrofdagi 4 nuqta ham yer bo'lishi kerak (yo'l chetiga, qoya yoniga, bino devoriga yopishmasin).
			bool bClear = true;
			const FVector2D Around[] = { FVector2D(3.f, 0.f), FVector2D(-3.f, 0.f), FVector2D(0.f, 3.f), FVector2D(0.f, -3.f) };
			for (const FVector2D& D : Around)
			{
				FHitResult Side;
				if (!TraceGround(P + D, Side))
				{
					bClear = false;
					break;
				}
			}
			if (!bClear)
			{
				continue;
			}

			// --- 3. Daraxt ---
			const bool bBig = RKind < 0.75f || MidMeshes.Num() == 0;
			const float Scale = bBig ? FMath::Lerp(0.75f, 1.35f, RScale) : FMath::Lerp(0.8f, 1.3f, RScale);
			const FVector Loc = Hit.ImpactPoint - FVector(0.f, 0.f, 25.f);   // tanasi qorga sal botib turadi
			const FTransform T(FRotator(0.f, RYaw * 360.f, 0.f), Loc, FVector(Scale));
			if (bBig)
			{
				BigT[FMath::Min(int32(RMesh * BigMeshes.Num()), BigMeshes.Num() - 1)].Add(T);
				++PlacedBig;
			}
			else
			{
				MidT[FMath::Min(int32(RMesh * MidMeshes.Num()), MidMeshes.Num() - 1)].Add(T);
				++PlacedMid;
			}

			// Har to'rtinchi daraxt tagida nihol.
			if (SmallMeshes.Num() > 0 && RSapling < 0.25f)
			{
				const float A = RSapAngle * 2.f * PI;
				const FVector2D SP = P + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 3.f;
				FHitResult SHit;
				if (TraceGround(SP, SHit))
				{
					const FTransform ST(FRotator(0.f, RYaw * 720.f, 0.f), SHit.ImpactPoint - FVector(0.f, 0.f, 5.f), FVector(FMath::Lerp(0.8f, 1.5f, RScale)));
					SmallT[FMath::Min(int32(RMesh * SmallMeshes.Num()), SmallMeshes.Num() - 1)].Add(ST);
					++PlacedSmall;
				}
			}
		}
	}

	auto Flush = [this](const TArray<TObjectPtr<UStaticMesh>>& Meshes, const TArray<TArray<FTransform>>& Lists, int32 Kind)
	{
		for (int32 i = 0; i < Meshes.Num(); ++i)
		{
			if (Lists[i].Num() > 0 && Meshes[i])
			{
				MakeHism(Meshes[i], Kind)->AddInstances(Lists[i], false, true);
			}
		}
	};
	Flush(BigMeshes, BigT, Big);
	Flush(MidMeshes, MidT, Mid);
	Flush(SmallMeshes, SmallT, Small);

	UE_LOG(LogTemp, Display, TEXT("BURGUT_FOREST big=%d mid=%d small=%d base=%d"), PlacedBig, PlacedMid, PlacedSmall, Base ? 1 : 0);
}
