#include "BurgutGameMode.h"

#include "BurgutCharacter.h"
#include "BurgutGreybox.h"
#include "BurgutHUD.h"
#include "BurgutMissionState.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ABurgutGameMode::ABurgutGameMode()
{
	DefaultPawnClass = ABurgutCharacter::StaticClass();
	HUDClass = ABurgutHUD::StaticClass();
}

AActor* ABurgutGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Saqlangan joydan davom etilsa - o'yinchi o'sha joyda paydo bo'ladi.
	const UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (Mission && Mission->bRestorePending && Mission->Checkpoint.bValid)
	{
		FindOrSpawnGreybox();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FTransform SpawnTransform = Mission->Checkpoint.PlayerTransform;
		SpawnTransform.SetScale3D(FVector::OneVector);
		// Bitta nuqta yetadi: har chaqiruvda yangi TargetPoint yaratilmasin, faqat joyi yangilanadi.
		if (!RestoreStart)
		{
			RestoreStart = GetWorld()->SpawnActor<ATargetPoint>(ATargetPoint::StaticClass(), SpawnTransform, Params);
		}
		else
		{
			RestoreStart->SetActorTransform(SpawnTransform);
		}
		if (RestoreStart)
		{
			return RestoreStart;
		}
	}

	if (ABurgutGreybox* Base = FindOrSpawnGreybox())
	{
		if (!GreyboxStart)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			GreyboxStart = GetWorld()->SpawnActor<ATargetPoint>(ATargetPoint::StaticClass(), Base->GetPlayerSpawnTransform(), Params);
		}
		if (GreyboxStart)
		{
			return GreyboxStart;
		}
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}

ABurgutGreybox* ABurgutGameMode::FindOrSpawnGreybox()
{
	if (Greybox)
	{
		return Greybox;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// Darajaga qo'lda qo'yilgan greybox bo'lsa, o'shani ishlatamiz.
	TActorIterator<ABurgutGreybox> Existing(World);
	if (Existing)
	{
		Greybox = *Existing;
		return Greybox;
	}

	if (!bAutoSpawnGreybox)
	{
		return nullptr;
	}

	// Bo'lmasa - mavjud darajadan 2 km uzoqda quramiz.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Greybox = World->SpawnActor<ABurgutGreybox>(ABurgutGreybox::StaticClass(), FVector(200000.f, 0.f, 0.f), FRotator::ZeroRotator, Params);

	EnsureSunlight();
	return Greybox;
}

void ABurgutGameMode::EnsureSunlight()
{
	UWorld* World = GetWorld();
	TActorIterator<ADirectionalLight> ExistingSun(World);
	if (ExistingSun)
	{
		return;   // darajada quyosh bor
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector::ZeroVector, FRotator(-35.f, 40.f, 0.f), Params))
	{
		if (ULightComponent* LightComp = Sun->GetLightComponent())
		{
			LightComp->SetMobility(EComponentMobility::Movable);
		}
	}
}
