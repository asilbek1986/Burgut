// BurgutAI - jamoa: barcha dushmanlar ro'yxati, shovqin va ratsiya xabarlari.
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
	void RegisterEnemy(ABurgutEnemyBase* Enemy);
	void UnregisterEnemy(ABurgutEnemyBase* Enemy);

	/** Shovqin: radiusdagi barcha tirik dushmanlarga yetkaziladi, har biri o'zi qaror qiladi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Jamoa")
	void ReportNoise(FVector Location, EBurgutNoiseType Type, AActor* NoiseInstigator);

	/** Ratsiya orqali trevoga: Sender atrofidagi ratsiyali sheriklar Location tomonga trevogaga o'tadi. */
	void BroadcastAlert(ABurgutEnemyBase* Sender, const FVector& Location, float Radius);

	/** Tirik dushmanlar soni. */
	UFUNCTION(BlueprintPure, Category = "Burgut|Jamoa")
	int32 GetAliveEnemyCount() const;

	/** Qulay chaqiruv: dunyodan subsistemani olib, shovqin haqida xabar beradi. */
	static void ReportNoiseInWorld(UWorld* World, const FVector& Location, EBurgutNoiseType Type, AActor* NoiseInstigator);

private:
	TArray<TWeakObjectPtr<ABurgutEnemyBase>> Enemies;
};
