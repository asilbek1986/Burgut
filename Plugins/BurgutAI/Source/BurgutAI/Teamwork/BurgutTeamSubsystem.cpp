#include "BurgutTeamSubsystem.h"
#include "BurgutEnemyBase.h"
#include "Engine/World.h"

void UBurgutTeamSubsystem::RegisterEnemy(ABurgutEnemyBase* Enemy)
{
	if (Enemy)
	{
		Enemies.AddUnique(Enemy);
	}
}

void UBurgutTeamSubsystem::UnregisterEnemy(ABurgutEnemyBase* Enemy)
{
	Enemies.RemoveAll([Enemy](const TWeakObjectPtr<ABurgutEnemyBase>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == Enemy;
	});
}

void UBurgutTeamSubsystem::ReportNoise(FVector Location, EBurgutNoiseType Type, AActor* NoiseInstigator)
{
	// Sherigimiz otayotgan bo'lsa, otishma joyiga emas, u nishonga olgan joyga yuguramiz.
	if (const ABurgutEnemyBase* Shooter = Cast<ABurgutEnemyBase>(NoiseInstigator))
	{
		if (Type == EBurgutNoiseType::Gunshot && !Shooter->GetLastKnownLocation().IsZero())
		{
			Location = Shooter->GetLastKnownLocation();
		}
	}

	// Nusxa: HearNoise ichida ro'yxat o'zgarishi mumkin.
	const TArray<TWeakObjectPtr<ABurgutEnemyBase>> Snapshot = Enemies;
	for (const TWeakObjectPtr<ABurgutEnemyBase>& Ptr : Snapshot)
	{
		ABurgutEnemyBase* Enemy = Ptr.Get();
		if (Enemy && Enemy != NoiseInstigator && !Enemy->IsDead())
		{
			Enemy->HearNoise(Location, Type);
		}
	}
}

void UBurgutTeamSubsystem::BroadcastAlert(ABurgutEnemyBase* Sender, const FVector& Location, float Radius)
{
	if (!Sender)
	{
		return;
	}
	const FVector Origin = Sender->GetActorLocation();
	const float RadiusSq = Radius * Radius;

	const TArray<TWeakObjectPtr<ABurgutEnemyBase>> Snapshot = Enemies;
	for (const TWeakObjectPtr<ABurgutEnemyBase>& Ptr : Snapshot)
	{
		ABurgutEnemyBase* Enemy = Ptr.Get();
		if (!Enemy || Enemy == Sender || Enemy->IsDead() || !Enemy->HasRadio())
		{
			continue;
		}
		if (FVector::DistSquared(Origin, Enemy->GetActorLocation()) <= RadiusSq)
		{
			Enemy->AlertTo(Location);
		}
	}
}

int32 UBurgutTeamSubsystem::GetAliveEnemyCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ABurgutEnemyBase>& Ptr : Enemies)
	{
		if (Ptr.IsValid() && !Ptr->IsDead())
		{
			++Count;
		}
	}
	return Count;
}

void UBurgutTeamSubsystem::ReportNoiseInWorld(UWorld* World, const FVector& Location, EBurgutNoiseType Type, AActor* NoiseInstigator)
{
	if (World)
	{
		if (UBurgutTeamSubsystem* Team = World->GetSubsystem<UBurgutTeamSubsystem>())
		{
			Team->ReportNoise(Location, Type, NoiseInstigator);
		}
	}
}
