#include "BurgutTeamSubsystem.h"
#include "BurgutEnemyBase.h"
#include "BurgutTeamMember.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void UBurgutTeamSubsystem::RegisterMember(AActor* Member)
{
	if (Member && Member->Implements<UBurgutTeamMember>())
	{
		Members.AddUnique(Member);
	}
}

void UBurgutTeamSubsystem::UnregisterMember(AActor* Member)
{
	Members.RemoveAll([Member](const TWeakObjectPtr<AActor>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == Member;
	});
}

void UBurgutTeamSubsystem::RegisterEnemy(ABurgutEnemyBase* Enemy)
{
	RegisterMember(Enemy);
}

void UBurgutTeamSubsystem::UnregisterEnemy(ABurgutEnemyBase* Enemy)
{
	UnregisterMember(Enemy);
}

EBurgutTeam UBurgutTeamSubsystem::GetActorTeam(const AActor* Actor)
{
	if (const IBurgutTeamMember* Member = Cast<IBurgutTeamMember>(Actor))
	{
		return Member->GetBurgutTeam();
	}
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (Pawn->IsPlayerControlled())
		{
			return EBurgutTeam::Heroes;
		}
	}
	return EBurgutTeam::Neutral;
}

bool UBurgutTeamSubsystem::IsActorAlive(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}
	if (const IBurgutTeamMember* Member = Cast<IBurgutTeamMember>(Actor))
	{
		return Member->IsTeamMemberAlive();
	}
	return true;
}

bool UBurgutTeamSubsystem::bTestIgnoreHeroes = false;

bool UBurgutTeamSubsystem::AreHostile(const AActor* A, const AActor* B)
{
	const EBurgutTeam TA = GetActorTeam(A);
	const EBurgutTeam TB = GetActorTeam(B);
	if (bTestIgnoreHeroes && (TA == EBurgutTeam::Heroes || TB == EBurgutTeam::Heroes))
	{
		return false;
	}
	return TA != EBurgutTeam::Neutral && TB != EBurgutTeam::Neutral && TA != TB;
}

void UBurgutTeamSubsystem::ReportNoise(FVector Location, EBurgutNoiseType Type, AActor* NoiseInstigator)
{
	// Sherigimiz otayotgan bo'lsa, otishma joyiga emas, u nishonga olgan joyga yuguramiz.
	if (const IBurgutTeamMember* Shooter = Cast<IBurgutTeamMember>(NoiseInstigator))
	{
		FVector Target;
		if (Type == EBurgutNoiseType::Gunshot && Shooter->GetLastThreatLocation(Target))
		{
			Location = Target;
		}
	}

	// Nusxa: OnTeamNoise ichida ro'yxat o'zgarishi mumkin.
	const TArray<TWeakObjectPtr<AActor>> Snapshot = Members;
	for (const TWeakObjectPtr<AActor>& Ptr : Snapshot)
	{
		AActor* Actor = Ptr.Get();
		IBurgutTeamMember* Member = Cast<IBurgutTeamMember>(Actor);
		if (Member && Actor != NoiseInstigator && Member->IsTeamMemberAlive())
		{
			Member->OnTeamNoise(Location, Type);
		}
	}
}

void UBurgutTeamSubsystem::BroadcastAlert(AActor* Sender, const FVector& Location, float Radius)
{
	if (!Sender || Radius <= 0.f)
	{
		return;
	}
	const FVector Origin = Sender->GetActorLocation();
	const float RadiusSq = Radius * Radius;
	const EBurgutTeam SenderTeam = GetActorTeam(Sender);

	const TArray<TWeakObjectPtr<AActor>> Snapshot = Members;
	for (const TWeakObjectPtr<AActor>& Ptr : Snapshot)
	{
		AActor* Actor = Ptr.Get();
		IBurgutTeamMember* Member = Cast<IBurgutTeamMember>(Actor);
		if (!Member || Actor == Sender || !Member->IsTeamMemberAlive() || !Member->HasTeamRadio())
		{
			continue;
		}
		// Ratsiya faqat o'z jamoasiga eshitiladi.
		if (SenderTeam != EBurgutTeam::Neutral && Member->GetBurgutTeam() != SenderTeam)
		{
			continue;
		}
		const bool bInRange = FVector::DistSquared(Origin, Actor->GetActorLocation()) <= RadiusSq;
		UE_LOG(LogTemp, Verbose, TEXT("BurgutTeam ratsiya -> %s: masofa %.1f m, yetdi=%d"), *Actor->GetName(), FVector::Dist(Origin, Actor->GetActorLocation()) / 100.f, bInRange ? 1 : 0);
		if (bInRange)
		{
			Member->OnTeamAlert(Location);
		}
	}
}

int32 UBurgutTeamSubsystem::GetAliveEnemyCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Ptr : Members)
	{
		const IBurgutTeamMember* Member = Cast<IBurgutTeamMember>(Ptr.Get());
		if (Member && Member->IsTeamMemberAlive() && Member->GetBurgutTeam() == EBurgutTeam::Enemies)
		{
			++Count;
		}
	}
	return Count;
}

int32 UBurgutTeamSubsystem::GetAliveMemberCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AActor>& Ptr : Members)
	{
		const IBurgutTeamMember* Member = Cast<IBurgutTeamMember>(Ptr.Get());
		if (Member && Member->IsTeamMemberAlive())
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
