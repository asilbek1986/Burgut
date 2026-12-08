// BurgutAI - dushman turi sozlamalari (Data Asset).
// Har bir dushman turi (soqchi, snayper, ofitser...) uchun bittadan yaratiladi:
// Content Browser -> o'ng tugma -> Miscellaneous -> Data Asset -> BurgutEnemyProfile.
// Kod bir xil qoladi, faqat shu raqamlar o'zgaradi.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BurgutEnemyProfile.generated.h"

class USoundBase;
class USkeletalMesh;
class UAnimInstance;

UCLASS(BlueprintType)
class BURGUTAI_API UBurgutEnemyProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Dushman turi nomi (masalan "Soqchi", "Snayper"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Asosiy")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Asosiy", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	/** Tashqi qiyofa (skelet modeli). Bo'sh bo'lsa Blueprint'dagi mesh qoladi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Asosiy")
	TSoftObjectPtr<USkeletalMesh> BodyMesh;

	/** Animatsiya Blueprint'i (turish, yurish, yugurish). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Asosiy")
	TSoftClassPtr<UAnimInstance> AnimClass;

	// ---- Ko'rish ----

	/** Ko'rish masofasi, sm (2500 = 25 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ko'rish", meta = (ClampMin = "0"))
	float SightRange = 2500.f;

	/** Qahramon qorong'ida bo'lsa ko'rish masofasi, sm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ko'rish", meta = (ClampMin = "0"))
	float DarkSightRange = 900.f;

	/** Ko'rish burchagining yarmi, gradus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ko'rish", meta = (ClampMin = "1", ClampMax = "180"))
	float SightHalfAngle = 55.f;

	/** Yaqin masofada qahramonni to'liq payqash uchun ketadigan vaqt, soniya. Kichik = ziyrakroq. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ko'rish", meta = (ClampMin = "0.05"))
	float TimeToNotice = 1.2f;

	/** Ko'rmay qolganda shubha qanchalik tez so'nadi (sekundiga). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ko'rish", meta = (ClampMin = "0"))
	float SuspicionDecay = 0.25f;

	// ---- Eshitish ----

	/** Qadam tovushini eshitish masofasi, sm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Eshitish", meta = (ClampMin = "0"))
	float FootstepHearingRange = 900.f;

	/** O'q va portlash ovozini eshitish masofasi, sm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Eshitish", meta = (ClampMin = "0"))
	float GunshotHearingRange = 6000.f;

	// ---- Harakat ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harakat", meta = (ClampMin = "0"))
	float PatrolSpeed = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harakat", meta = (ClampMin = "0"))
	float AlertSpeed = 380.f;

	/** Har bir patrul nuqtasida kutish, soniya. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harakat", meta = (ClampMin = "0"))
	float WaitAtPoint = 2.5f;

	// ---- Jang ----

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jang", meta = (ClampMin = "0"))
	float ShotDamage = 12.f;

	/** O'qlar orasidagi vaqt, soniya. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jang", meta = (ClampMin = "0.05"))
	float FireInterval = 1.f;

	/** Aniqlik: 0 - doim xato, 1 - doim tegadi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jang", meta = (ClampMin = "0", ClampMax = "1"))
	float Accuracy = 0.35f;

	/** Qahramonni ko'rgach birinchi o'qgacha bo'lgan reaksiya vaqti, soniya. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jang", meta = (ClampMin = "0"))
	float ReactionTime = 0.6f;

	/** O'q uzish ovozi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jang")
	TObjectPtr<USoundBase> ShotSound;

	/** Jangda turishni afzal ko'radigan masofa, sm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jang", meta = (ClampMin = "0"))
	float PreferredCombatRange = 1500.f;

	// ---- Jamoa ----

	/** Ratsiyasi bormi. Yo'q bo'lsa boshqalarga xabar bera olmaydi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jamoa")
	bool bHasRadio = true;

	/** Ratsiya orqali ogohlantirish radiusi, sm (5000 = 50 m). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Jamoa", meta = (ClampMin = "0"))
	float RadioRange = 5000.f;

	// ---- Qidiruv ----

	/** Qahramonni shuncha soniya ko'rmasa, trevogadan qidiruvga o'tadi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Qidiruv", meta = (ClampMin = "0"))
	float LoseTargetTime = 4.f;

	/** Qidiruv davomiyligi, soniya. Keyin tinchlanib postiga qaytadi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Qidiruv", meta = (ClampMin = "0"))
	float SearchDuration = 20.f;

	/** Qidiruv radiusining eng kattasi, sm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Qidiruv", meta = (ClampMin = "0"))
	float SearchMaxRadius = 1800.f;

	// ---- Gapirish ----

	/** "Kim bor?", "Nima bu?" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gapirish")
	TArray<TObjectPtr<USoundBase>> SuspiciousLines;

	/** "Uni ko'rdim!", "Trevoga!" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gapirish")
	TArray<TObjectPtr<USoundBase>> AlertLines;

	/** "Qayoqqa ketdi?", "Atrofni tekshiring!" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gapirish")
	TArray<TObjectPtr<USoundBase>> SearchLines;

	/** "Hech kim yo'q, joyimga qaytaman." */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gapirish")
	TArray<TObjectPtr<USoundBase>> CalmLines;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gapirish")
	TArray<TObjectPtr<USoundBase>> DeathLines;

	/** Ikki gap orasidagi eng kam vaqt, soniya. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gapirish", meta = (ClampMin = "0"))
	float VoiceCooldown = 3.f;
};
