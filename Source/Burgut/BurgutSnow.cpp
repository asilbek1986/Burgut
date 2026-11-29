#include "BurgutSnow.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ABurgutSnow::ABurgutSnow()
{
	PrimaryActorTick.bCanEverTick = true;

	Flakes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Flakes"));
	RootComponent = Flakes;
	Flakes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flakes->SetCastShadow(false);
	Flakes->SetMobility(EComponentMobility::Movable);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Flakes->SetStaticMesh(SphereMesh.Object);
	}
}

void ABurgutSnow::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Mat = Flakes->CreateAndSetMaterialInstanceDynamic(0))
	{
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.97f, 1.f));
	}

	FRandomStream Rng(777);
	Offsets.SetNum(FlakeCount);
	Speeds.SetNum(FlakeCount);
	Transforms.SetNum(FlakeCount);
	for (int32 i = 0; i < FlakeCount; ++i)
	{
		Offsets[i] = FVector(Rng.FRandRange(-AreaHalfSize, AreaHalfSize), Rng.FRandRange(-AreaHalfSize, AreaHalfSize), Rng.FRandRange(-300.f, 1500.f));
		Speeds[i] = Rng.FRandRange(0.7f, 1.3f);
		const float Size = Rng.FRandRange(0.012f, 0.025f);   // 1-2,5 sm
		Transforms[i] = FTransform(FQuat::Identity, Offsets[i], FVector(Size));
		Flakes->AddInstance(Transforms[i], true);
	}
}

void ABurgutSnow::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CameraManager || Offsets.Num() == 0)
	{
		return;
	}

	Time += DeltaSeconds;
	const FVector Center = CameraManager->GetCameraLocation();
	if (LastCenter.IsZero())
	{
		LastCenter = Center;
	}
	const FVector CameraMove = Center - LastCenter;
	LastCenter = Center;

	// Shamol kuchi vaqti-vaqti bilan o'zgarib turadi (bo'ron).
	const float Gust = 0.7f + 0.5f * FMath::Sin(Time * 0.6f) + 0.2f * FMath::Sin(Time * 2.3f);

	const float Size = AreaHalfSize * 2.f;
	for (int32 i = 0; i < Offsets.Num(); ++i)
	{
		FVector& Offset = Offsets[i];
		Offset += (Wind * Gust + FVector(0.f, 0.f, -FallSpeed)) * Speeds[i] * DeltaSeconds;
		Offset -= CameraMove;   // zarralar dunyoda turadi, kamera ular orasidan o'tadi

		// Kub chegarasidan chiqqanini qarama-qarshi tomonga o'tkazamiz.
		auto Wrap = [](float Value, float Min, float Range)
		{
			float Local = FMath::Fmod(Value - Min, Range);
			if (Local < 0.f)
			{
				Local += Range;
			}
			return Local + Min;
		};
		Offset.X = Wrap(Offset.X, -AreaHalfSize, Size);
		Offset.Y = Wrap(Offset.Y, -AreaHalfSize, Size);
		Offset.Z = Wrap(Offset.Z, -300.f, 1800.f);

		Transforms[i].SetLocation(Center + Offset);
	}

	Flakes->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}
