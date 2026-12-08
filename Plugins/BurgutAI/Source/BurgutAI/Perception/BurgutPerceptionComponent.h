// BurgutAI - sezish: ko'rish (masofa, burchak, to'siqlar orqali ko'rmaydi) va shubha o'lchagichi.
// Bu komponent o'zi tick qilmaydi: egasi (dushman) har kadrda UpdatePerception chaqiradi.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BurgutPerceptionComponent.generated.h"

class UBurgutEnemyProfile;

UCLASS(ClassGroup = (Burgut), meta = (BlueprintSpawnableComponent))
class BURGUTAI_API UBurgutPerceptionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBurgutPerceptionComponent();

	/** Ko'rish sozlamalarini Data Asset'dan oladi. */
	void ApplyProfile(const UBurgutEnemyProfile* Profile);

	UFUNCTION(BlueprintCallable, Category = "Burgut|Sezish")
	void SetTarget(AActor* NewTarget) { Target = NewTarget; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Sezish")
	AActor* GetTarget() const { return Target.Get(); }

	/** Har kadrda chaqiriladi: ko'ryaptimi, shubha o'sadimi yoki so'nadimi. */
	void UpdatePerception(float DeltaSeconds);

	/** Nishonni hozir ko'ra oladimi (masofa, burchak, to'siq). */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Sezish")
	bool CanSee(const AActor* Other, float& OutDistance) const;

	/** Shubhani qo'shadi (masalan qadam tovushi eshitilganda). 0..1 oralig'ida qoladi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Sezish")
	void AddSuspicion(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Burgut|Sezish")
	void ResetSuspicion() { Suspicion = 0.f; }

	/** 0 - hech narsa sezmagan, 1 - aniq payqadi. */
	UFUNCTION(BlueprintPure, Category = "Burgut|Sezish")
	float GetSuspicion() const { return Suspicion; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Sezish")
	bool SeesTarget() const { return bSeesTarget; }

	/** Nishonni oxirgi marta ko'rganidan beri o'tgan vaqt, soniya. */
	UFUNCTION(BlueprintPure, Category = "Burgut|Sezish")
	float GetTimeSinceSeen() const { return TimeSinceSeen; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Sezish")
	FVector GetLastSeenLocation() const { return LastSeenLocation; }

	/** O'yin tomonidan o'rnatiladi: qahramon qorong'idami (yorug'likda emasmi). */
	UPROPERTY(BlueprintReadWrite, Category = "Burgut|Sezish")
	bool bTargetInDarkness = false;

	/** Shu masofadan yaqin bo'lsa, ko'rish burchagidan tashqarida ham sezadi (yelkadan nafas), sm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burgut|Sezish")
	float CloseSenseRange = 150.f;

private:
	TWeakObjectPtr<AActor> Target;

	float SightRange = 2500.f;
	float DarkSightRange = 900.f;
	float SightHalfAngle = 55.f;
	float TimeToNotice = 1.2f;
	float SuspicionDecay = 0.25f;

	float Suspicion = 0.f;
	bool bSeesTarget = false;
	float TimeSinceSeen = 1000.f;
	FVector LastSeenLocation = FVector::ZeroVector;
};
