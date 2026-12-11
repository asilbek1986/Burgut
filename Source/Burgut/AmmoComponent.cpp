#include "AmmoComponent.h"

#include "Engine/World.h"
#include "TimerManager.h"

UAmmoComponent::UAmmoComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAmmoComponent::BeginPlay()
{
	Super::BeginPlay();

	AmmoInMagazine = MagazineSize;

	SpareMagazines.Reset();
	for (int32 i = 0; i < StartingSpareMagazines; ++i)
	{
		SpareMagazines.Add(MagazineSize);
	}

	BroadcastAmmo();
}

bool UAmmoComponent::TryConsumeRound()
{
	if (bIsReloading || AmmoInMagazine <= 0)
	{
		return false;
	}

	--AmmoInMagazine;
	BroadcastAmmo();
	return true;
}

bool UAmmoComponent::StartReload()
{
	if (bIsReloading || FindBestSpareMagazine() == INDEX_NONE)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	bIsReloading = true;
	World->GetTimerManager().SetTimer(ReloadTimerHandle, this, &UAmmoComponent::FinishReload, ReloadTime, false);
	return true;
}

void UAmmoComponent::CancelReload()
{
	if (!bIsReloading)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}
	bIsReloading = false;
}

void UAmmoComponent::FinishReload()
{
	bIsReloading = false;

	const int32 Index = FindBestSpareMagazine();
	if (Index == INDEX_NONE)
	{
		BroadcastAmmo();
		return;
	}

	// Eski magazin xaltaga qaytadi; bo'sh bo'lsa tashlab yuboriladi.
	const int32 OldRounds = AmmoInMagazine;
	AmmoInMagazine = SpareMagazines[Index];

	if (OldRounds > 0)
	{
		SpareMagazines[Index] = OldRounds;
	}
	else
	{
		SpareMagazines.RemoveAt(Index);
	}

	BroadcastAmmo();
	OnReloadFinished.Broadcast();
}

void UAmmoComponent::AddMagazine(int32 Rounds)
{
	const int32 Clamped = FMath::Clamp(Rounds, 0, MagazineSize);
	if (Clamped > 0)
	{
		SpareMagazines.Add(Clamped);
		BroadcastAmmo();
	}
}

int32 UAmmoComponent::GetReserveAmmo() const
{
	int32 Total = 0;
	for (const int32 Rounds : SpareMagazines)
	{
		Total += Rounds;
	}
	return Total;
}

int32 UAmmoComponent::FindBestSpareMagazine() const
{
	int32 BestIndex = INDEX_NONE;
	int32 BestRounds = AmmoInMagazine;

	for (int32 i = 0; i < SpareMagazines.Num(); ++i)
	{
		if (SpareMagazines[i] > BestRounds)
		{
			BestRounds = SpareMagazines[i];
			BestIndex = i;
		}
	}
	return BestIndex;
}

void UAmmoComponent::BroadcastAmmo()
{
	OnAmmoChanged.Broadcast(AmmoInMagazine, GetReserveAmmo(), SpareMagazines.Num());
}

void UAmmoComponent::GetState(int32& OutAmmoInMagazine, TArray<int32>& OutSpareMagazines) const
{
	OutAmmoInMagazine = AmmoInMagazine;
	OutSpareMagazines = SpareMagazines;
}

void UAmmoComponent::SetState(int32 InAmmoInMagazine, const TArray<int32>& InSpareMagazines)
{
	CancelReload();
	AmmoInMagazine = FMath::Clamp(InAmmoInMagazine, 0, MagazineSize);
	// Saqlangan zaxira magazinlar ham tekshiriladi: manfiy yoki magazindan ko'p o'q bo'lmasin.
	SpareMagazines.Reset(InSpareMagazines.Num());
	for (const int32 Rounds : InSpareMagazines)
	{
		SpareMagazines.Add(FMath::Clamp(Rounds, 0, MagazineSize));
	}
	BroadcastAmmo();
}
