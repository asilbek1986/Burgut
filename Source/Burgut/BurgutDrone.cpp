#include "BurgutDrone.h"
#include "BurgutText.h"

#include "BurgutCharacter.h"
#include "BurgutGreybox.h"
#include "BurgutGuard.h"
#include "BurgutSound.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ABurgutDrone::ABurgutDrone()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(25.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	// Soqchilarning ko'rish nuri va o'yinchi o'qi dronga tegishi uchun.
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	RootComponent = Collision;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// Vaqtinchalik ko'rinish: korpus + 4 ta parrak. Keyin haqiqiy dron modeli qo'yiladi.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Collision);
	Body->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.08f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		Body->SetStaticMesh(CubeMesh.Object);
	}

	const FVector RotorOffsets[4] = { FVector(22.f, 22.f, 4.f), FVector(22.f, -22.f, 4.f), FVector(-22.f, 22.f, 4.f), FVector(-22.f, -22.f, 4.f) };
	for (int32 i = 0; i < 4; ++i)
	{
		UStaticMeshComponent* Rotor = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Rotor%d"), i));
		Rotor->SetupAttachment(Collision);
		Rotor->SetRelativeLocation(RotorOffsets[i]);
		Rotor->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.01f));
		Rotor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (CylinderMesh.Succeeded())
		{
			Rotor->SetStaticMesh(CylinderMesh.Object);
		}
		Rotors.Add(Rotor);
	}

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Collision);
	Camera->SetRelativeLocation(FVector(15.f, 0.f, -8.f));
	Camera->SetFieldOfView(80.f);

	// Kichik qizil chiroq - tunda soqchilar uni ko'rib qolishi mumkin.
	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(Collision);
	StatusLight->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	StatusLight->SetIntensity(30.f);
	StatusLight->SetAttenuationRadius(150.f);
	StatusLight->SetLightColor(FLinearColor(1.f, 0.1f, 0.05f));
	StatusLight->SetCastShadows(false);
}

void ABurgutDrone::Launch(ABurgutCharacter* InHero, float InBattery, float StartYaw)
{
	Hero = InHero;
	Battery = FMath::Clamp(InBattery, 0.f, MaxBattery);
	ViewRotation = FRotator(-25.f, StartYaw, 0.f);

	TActorIterator<ABurgutGreybox> Base(GetWorld());
	bStorm = Base && Base->GetNoiseMultiplier() < 1.f;   // qor bo'roni bormi

	if (UMaterialInstanceDynamic* Mat = Body->CreateAndSetMaterialInstanceDynamic(0))
	{
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.05f, 0.06f));
	}
}

void ABurgutDrone::SetMoveInput(float Forward, float Right, float Up)
{
	MoveInput = FVector(Forward, Right, Up);
}

void ABurgutDrone::AddLook(float YawDelta, float PitchDelta)
{
	ViewRotation.Yaw += YawDelta;
	ViewRotation.Pitch = FMath::Clamp(ViewRotation.Pitch + PitchDelta, -89.f, 20.f);
}

float ABurgutDrone::GetDistanceToHeroM() const
{
	const ABurgutCharacter* Pilot = Hero.Get();
	return Pilot ? FVector::Dist(Pilot->GetActorLocation(), GetActorLocation()) / 100.f : 0.f;
}

float ABurgutDrone::GetHeightM() const
{
	const ABurgutCharacter* Pilot = Hero.Get();
	return Pilot ? (GetActorLocation().Z - Pilot->GetActorLocation().Z) / 100.f + 0.9f : 0.f;
}

void ABurgutDrone::ShotDown()
{
	if (bDown)
	{
		return;
	}
	bDown = true;
	if (ABurgutCharacter* Pilot = Hero.Get())
	{
		Pilot->OnDroneLost(true);
	}
}

void ABurgutDrone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ABurgutCharacter* Pilot = Hero.Get();
	if (!Pilot || bDown)
	{
		return;
	}

	// Batareya.
	Battery -= DeltaSeconds;
	if (Battery <= 0.f)
	{
		Battery = 0.f;
		Pilot->ShowStatus(BT(TEXT("Dron batareyasi tugadi - qaytdi")), 2.f);
		Pilot->RecallDrone();
		return;
	}

	// Signal masofasi: chegaradan chiqsa, dron o'zi qaytadi.
	if (GetDistanceToHeroM() > MaxRangeM)
	{
		Pilot->ShowStatus(BT(TEXT("Signal yo'qoldi - dron qaytdi")), 2.f);
		Pilot->RecallDrone();
		return;
	}

	// Harakat: kamera qaragan tomonga nisbatan, silliq tezlanish bilan.
	const FRotator YawOnly(0.f, ViewRotation.Yaw, 0.f);
	const FVector Desired = YawOnly.RotateVector(FVector(MoveInput.X, MoveInput.Y, 0.f)).GetClampedToMaxSize(1.f) * MaxSpeed
		+ FVector(0.f, 0.f, MoveInput.Z * VerticalSpeed);
	Velocity = FMath::VInterpTo(Velocity, Desired, DeltaSeconds, 2.5f);

	// Qor bo'ronida shamol dronni surib turadi.
	WindTime += DeltaSeconds;
	FVector Wind = FVector::ZeroVector;
	if (bStorm)
	{
		const float Gust = 0.6f + 0.6f * FMath::Sin(WindTime * 0.7f) + 0.3f * FMath::Sin(WindTime * 2.9f);
		Wind = FVector(90.f, 160.f, 0.f) * Gust;
	}

	FHitResult Hit;
	AddActorWorldOffset((Velocity + Wind) * DeltaSeconds, true, &Hit);
	if (Hit.bBlockingHit)
	{
		Velocity *= 0.3f;   // devorga urilsa sekinlashadi
	}

	// Balandlik chegarasi: qahramondan 40 m yuqori.
	const float MaxZ = Pilot->GetActorLocation().Z + 4000.f;
	if (GetActorLocation().Z > MaxZ)
	{
		FVector Loc = GetActorLocation();
		Loc.Z = MaxZ;
		SetActorLocation(Loc);
		Velocity.Z = FMath::Min(Velocity.Z, 0.f);
	}

	// Korpus egiladi (harakat tomonga), kamera esa barqaror.
	const FVector LocalVel = YawOnly.UnrotateVector(Velocity);
	SetActorRotation(FRotator(-LocalVel.X / MaxSpeed * 15.f, ViewRotation.Yaw, LocalVel.Y / MaxSpeed * 15.f));
	Camera->SetWorldRotation(ViewRotation);

	// Parraklar aylanadi.
	for (UStaticMeshComponent* Rotor : Rotors)
	{
		if (Rotor)
		{
			Rotor->AddLocalRotation(FRotator(0.f, 2000.f * DeltaSeconds, 0.f));
		}
	}

	// G'uvillash ovozi (soqchilar ham eshitadi - BurgutGuard ichida).
	HumTimer -= DeltaSeconds;
	if (HumTimer <= 0.f)
	{
		HumTimer = 0.4f;
		FBurgutSound::Play(this, EBurgutSfx::DroneHum, GetActorLocation(), 0.5f);
	}

	// Termal kamera: ko'ringan soqchilarni belgilash.
	TagTimer -= DeltaSeconds;
	if (TagTimer <= 0.f)
	{
		TagTimer = 0.25f;
		TagVisibleGuards();
	}
}

void ABurgutDrone::TagVisibleGuards()
{
	UWorld* World = GetWorld();
	const FVector CamPos = Camera->GetComponentLocation();
	const FVector CamDir = Camera->GetForwardVector();
	const float CosHalfFov = FMath::Cos(FMath::DegreesToRadians(Camera->FieldOfView * 0.5f));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DroneThermal), false, this);
	if (Hero.IsValid())
	{
		Params.AddIgnoredActor(Hero.Get());
	}

	for (TActorIterator<ABurgutGuard> It(World); It; ++It)
	{
		ABurgutGuard* Guard = *It;
		if (Guard->GetGuardState() == EBurgutGuardState::Dead)
		{
			continue;
		}

		const FVector ToGuard = Guard->GetActorLocation() - CamPos;
		const float Distance = ToGuard.Size();
		if (Distance > ThermalRange || FVector::DotProduct(CamDir, ToGuard / Distance) < CosHalfFov)
		{
			continue;
		}

		FHitResult Hit;
		const bool bBlocked = World->LineTraceSingleByChannel(Hit, CamPos, Guard->GetActorLocation(), ECC_Visibility, Params);
		if (!bBlocked || Hit.GetActor() == Guard)
		{
			Guard->Tag(TagDuration);
		}
	}
}

float ABurgutDrone::GetViewFov() const
{
	return Camera ? Camera->FieldOfView : 90.f;
}

float ABurgutDrone::GetViewYaw() const
{
	return Camera ? Camera->GetComponentRotation().Yaw : GetActorRotation().Yaw;
}
