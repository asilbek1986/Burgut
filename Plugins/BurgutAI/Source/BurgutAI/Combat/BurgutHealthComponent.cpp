#include "BurgutHealthComponent.h"

UBurgutHealthComponent::UBurgutHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBurgutHealthComponent::InitHealth(float InMaxHealth)
{
	MaxHealth = FMath::Max(1.f, InMaxHealth);
	Health = MaxHealth;
}

float UBurgutHealthComponent::ApplyDamage(float Amount, AActor* Causer)
{
	if (IsDead() || Amount <= 0.f)
	{
		return 0.f;
	}

	const float Applied = FMath::Min(Amount, Health);
	Health -= Applied;
	OnDamaged.Broadcast(Applied, Causer);

	if (IsDead())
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
