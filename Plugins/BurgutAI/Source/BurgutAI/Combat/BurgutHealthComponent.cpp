#include "BurgutHealthComponent.h"

UBurgutHealthComponent::UBurgutHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBurgutHealthComponent::InitHealth(float InMaxHealth)
{
	MaxHealth = FMath::IsFinite(InMaxHealth) ? FMath::Max(1.f, InMaxHealth) : 100.f;
	Health = MaxHealth;
	bDeathBroadcast = false;
}

float UBurgutHealthComponent::ApplyDamage(float Amount, AActor* Causer)
{
	// NaN/cheksiz yoki manfiy zarar - e'tiborsiz (aks holda Health NaN bo'lib, IsDead() hech qachon true bo'lmaydi).
	if (IsDead() || !FMath::IsFinite(Amount) || Amount <= 0.f)
	{
		return 0.f;
	}

	const float Applied = FMath::Min(Amount, Health);
	Health -= Applied;
	// O'lim shu chaqiruvda bir marta e'lon qilinadi: OnDamaged ichida yana ApplyDamage chaqirilsa ham OnDied ikki marta ketmaydi.
	const bool bDiedNow = IsDead() && !bDeathBroadcast;
	if (bDiedNow)
	{
		bDeathBroadcast = true;
	}
	OnDamaged.Broadcast(Applied, Causer);
	if (bDiedNow)
	{
		OnDied.Broadcast(Causer);
	}
	return Applied;
}

void UBurgutHealthComponent::Kill(AActor* Causer)
{
	if (!IsDead())
	{
		ApplyDamage(Health, Causer);
	}
}
