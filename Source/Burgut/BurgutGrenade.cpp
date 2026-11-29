#include "BurgutGrenade.h"

#include "BurgutGuard.h"
#include "BurgutSound.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ABurgutGrenade::ABurgutGrenade()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}
	Mesh->SetRelativeScale3D(FVector(0.08f));

	// Haqiqiy granata modeli: fizika sharning ichida, faqat ko'rinish uchun.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GrenadeAsset(TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67_Thrown.SM_G67_Thrown"));
	if (GrenadeAsset.Succeeded())
	{
		Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
		Visual->SetupAttachment(Mesh);
		Visual->SetStaticMesh(GrenadeAsset.Object);
		Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// Shar 0.08 ga kichraytirilgan, model esa haqiqiy o'lchamda bo'lishi kerak.
		Visual->SetRelativeScale3D(FVector(1.f / 0.08f));
		Visual->SetRelativeLocation(FVector(0.f, 0.f, -1.f / 0.08f));
		Mesh->SetVisibility(false);
		Visual->SetVisibility(true);
	}
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mesh->SetSimulatePhysics(true);
	Mesh->SetLinearDamping(0.3f);
	Mesh->SetAngularDamping(0.5f);
}

void ABurgutGrenade::BeginPlay()
{
	Super::BeginPlay();

	// O'zini otgan odamga urilmasin.
	if (AActor* Thrower = GetOwner())
	{
		Mesh->IgnoreActorWhenMoving(Thrower, true);
	}

	GetWorldTimerManager().SetTimer(FuseTimerHandle, this, &ABurgutGrenade::Explode, FuseTime, false);
}

void ABurgutGrenade::Throw(const FVector& Velocity)
{
	if (Mesh)
	{
		Mesh->SetPhysicsLinearVelocity(Velocity);
	}
}

void ABurgutGrenade::Explode()
{
	UWorld* World = GetWorld();
	const FVector Origin = GetActorLocation();

	UGameplayStatics::ApplyRadialDamageWithFalloff(
		this, MaxDamage, MinDamage, Origin, InnerRadius, OuterRadius, 1.f,
		UDamageType::StaticClass(), TArray<AActor*>(), this, GetInstigatorController());

	// Vaqtinchalik portlash ko'rinishi - keyin haqiqiy effekt bilan almashtiriladi.
	DrawDebugSphere(World, Origin, InnerRadius, 16, FColor(255, 160, 40), false, 0.6f, 0, 3.f);
	DrawDebugSphere(World, Origin, OuterRadius, 16, FColor(255, 80, 20), false, 0.6f, 0, 1.f);

	FBurgutSound::Play(this, EBurgutSfx::Explosion, Origin, 1.f);

	// Portlash ovozi (soqchilar uchun).
	ABurgutGuard::ReportNoise(World, Origin, HearingRadius, true, this);

	Destroy();
}
