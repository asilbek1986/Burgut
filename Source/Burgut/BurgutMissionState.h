// Burgut - missiya holati: daraja qayta yuklansa ham saqlanib qoladi (GameInstance ichida).
// Brifing ko'rsatildimi, missiya bosqichi, statistika va oxirgi saqlash (checkpoint).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BurgutMissionState.generated.h"

UENUM()
enum class EBurgutMissionPhase : uint8
{
	Briefing,
	Playing,
	Failed,
	Complete
};

/** Saqlangan paytdagi o'lik soqchi. */
struct FBurgutDeadGuard
{
	int32 Index = INDEX_NONE;
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	bool bLooted = false;
};

/** IGI uslubidagi saqlash: qahramon va baza holati. */
struct FBurgutCheckpoint
{
	bool bValid = false;

	// Qahramon
	FTransform PlayerTransform;
	float Health = 100.f;
	bool bLegWound = false;
	bool bArmWound = false;
	float BleedRate = 0.f;
	int32 Bandages = 0;
	int32 Medkits = 0;
	int32 Grenades = 0;
	uint8 Weapon = 0;
	int32 RifleMag = 0;
	TArray<int32> RifleSpares;
	int32 PistolMag = 0;
	TArray<int32> PistolSpares;

	// Baza
	bool bGeneratorOn = true;
	bool bHasCodes = false;
	bool bReinforcementsSent = false;
	TArray<FBurgutDeadGuard> DeadGuards;
	float WipeTimer = -1.f;
	float RadioTimer = 0.f;
	bool bEvacCalled = false;
	float EvacTimer = -1.f;
	bool bRadarDisabled = false;
	bool bHasPassword = false;
	bool bIntruderReported = false;
	bool bGrateCut = false;
};

struct FBurgutMissionStats
{
	float Time = 0.f;
	int32 Alarms = 0;
	int32 Kills = 0;
	int32 SilentKills = 0;
	int32 ShotsFired = 0;
	int32 ShotsHit = 0;
	int32 SavesUsed = 0;
};

UCLASS()
class BURGUT_API UBurgutMissionState : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBurgutMissionState* Get(const UObject* WorldContext);

	/** Missiyani boshidan boshlash: saqlash va statistika o'chiriladi. */
	void ResetForFreshStart();

	int32 GetSavesLeft() const { return FMath::Max(0, MaxSaves - Stats.SavesUsed); }

	EBurgutMissionPhase Phase = EBurgutMissionPhase::Briefing;
	bool bBriefingShown = false;
	bool bMainMenuShown = false;
	FString FailReason;

	FBurgutMissionStats Stats;
	FBurgutCheckpoint Checkpoint;

	/** Daraja saqlangan joydan davom ettirilmoqda (bir marta qo'llaniladi). */
	bool bRestorePending = false;

	/** Bitta missiyada necha marta saqlash mumkin. */
	int32 MaxSaves = 3;
};
