// BurgutAI - jamoa: barcha jamoa a'zolari (eski dushmanlar va yangi agentlar), shovqin va ratsiya xabarlari.
// Xabar askardan askarga o'tadi: ratsiyani eshitgan askar trevogaga o'tsa, u ham o'z radiusiga uzatadi.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BurgutAgentTypes.h"
#include "BurgutTeamSubsystem.generated.h"

class ABurgutEnemyBase;

UCLASS()
class BURGUTAI_API UBurgutTeamSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Jamoa a'zosini ro'yxatga oladi (IBurgutTeamMember ni amalga oshirgan aktyor). */
	void RegisterMember(AActor* Member);
	void UnregisterMember(AActor* Member);

	/** Eski nomlar (ABurgutEnemyBase shu bilan chaqiradi). */
	void RegisterEnemy(ABurgutEnemyBase* Enemy);
	void UnregisterEnemy(ABurgutEnemyBase* Enemy);

	/** Shovqin: radiusdagi barcha tirik a'zolarga yetkaziladi, har biri o'zi qaror qiladi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Jamoa")
	void ReportNoise(FVector Location, EBurgutNoiseType Type, AActor* NoiseInstigator);

	/** Ratsiya orqali trevoga: Sender atrofidagi ratsiyali, o'sha jamoadagi sheriklar Location tomonga trevogaga o'tadi. */
	void BroadcastAlert(AActor* Sender, const FVector& Location, float Radius);

	/** Tirik dushmanlar soni (Enemies jamoasi). */
	UFUNCTION(BlueprintPure, Category = "Burgut|Jamoa")
	int32 GetAliveEnemyCount() const;

	/** Ro'yxatdagi tirik a'zolar soni (jamoasidan qat'i nazar). */
	UFUNCTION(BlueprintPure, Category = "Burgut|Jamoa")
	int32 GetAliveMemberCount() const;

	/** Aktyorning jamoasi: a'zo bo'lsa - o'zi aytadi, o'yinchi boshqarayotgan pawn - Heroes, qolgani - Neutral. */
	static EBurgutTeam GetActorTeam(const AActor* Actor);

	/** Aktyor tirikmi (a'zo bo'lmasa - true). */
	static bool IsActorAlive(const AActor* Actor);

	/** Ikki aktyor bir-biriga dushmanmi. */
	static bool AreHostile(const AActor* A, const AActor* B);

	/** Sinov rejimi (F9): dushmanlar qahramonlarni ko'rmaydi, eshitmaydi, hujum qilmaydi. */
	static bool bTestIgnoreHeroes;

	/** Qulay chaqiruv: dunyodan subsistemani olib, shovqin haqida xabar beradi. */
	static void ReportNoiseInWorld(UWorld* World, const FVector& Location, EBurgutNoiseType Type, AActor* NoiseInstigator);

private:
	TArray<TWeakObjectPtr<AActor>> Members;
};
