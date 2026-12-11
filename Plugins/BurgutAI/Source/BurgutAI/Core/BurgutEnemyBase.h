// BurgutAI - BARCHA DUSHMANLARNING ASOSI.
// Soqchi, snayper, ofitser va boshqalar shu klassdan meros oladi va faqat Profile (Data Asset) bilan farqlanadi.
// Bu yerda: sog'liq, sezish, ogohlik holatlari, eshitish, ratsiya, gapirish.
// Yurish va otish kabi xatti-harakat bola klasslarda yoki StateTree'da bo'ladi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BurgutAgentTypes.h"
#include "BurgutTeamMember.h"
#include "BurgutEnemyBase.generated.h"

class UBurgutEnemyProfile;
class UBurgutHealthComponent;
class UBurgutPerceptionComponent;

UCLASS(Blueprintable)
class BURGUTAI_API ABurgutEnemyBase : public ACharacter, public IBurgutTeamMember
{
	GENERATED_BODY()

public:
	ABurgutEnemyBase();

	// IBurgutTeamMember: eski dushmanlar ham umumiy jamoa tizimida.
	virtual EBurgutTeam GetBurgutTeam() const override { return EBurgutTeam::Enemies; }
	virtual bool IsTeamMemberAlive() const override { return !IsDead(); }
	virtual bool HasTeamRadio() const override { return HasRadio(); }
	virtual void OnTeamNoise(const FVector& Location, EBurgutNoiseType Type) override { HearNoise(Location, Type); }
	virtual void OnTeamAlert(const FVector& Location) override { AlertTo(Location); }
	virtual bool GetLastThreatLocation(FVector& OutLocation) const override;

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Shu dushman turining sozlamalari. Bo'sh bo'lsa standart qiymatlar ishlatiladi. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burgut|AI")
	TObjectPtr<UBurgutEnemyProfile> Profile;

	/** Shovqin eshitdi. O'q yoki portlash - darhol trevoga, qadam - shubha. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|AI")
	virtual void HearNoise(FVector Location, EBurgutNoiseType Type);

	/** Ratsiya yoki kamera orqali trevoga: Location tomonga trevogaga o'tadi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|AI")
	virtual void AlertTo(FVector Location);

	/** G'alati narsa bo'ldi (chiroq o'chdi, eshik ochiq qoldi) - borib tekshiradi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|AI")
	virtual void Investigate(FVector Location);

	/** Patrul nuqtalari (dunyo koordinatalarida). Bo'sh bo'lsa joyida turadi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|AI")
	void SetPatrolPoints(const TArray<FVector>& Points);

	UFUNCTION(BlueprintPure, Category = "Burgut|AI")
	EBurgutAwareness GetAwareness() const { return Awareness; }

	UFUNCTION(BlueprintPure, Category = "Burgut|AI")
	bool IsDead() const { return Awareness == EBurgutAwareness::Dead; }

	UFUNCTION(BlueprintPure, Category = "Burgut|AI")
	bool HasRadio() const;

	/** Qahramon oxirgi marta qayerda ko'rilgan yoki eshitilgan. */
	UFUNCTION(BlueprintPure, Category = "Burgut|AI")
	FVector GetLastKnownLocation() const { return LastKnownLocation; }

	UFUNCTION(BlueprintPure, Category = "Burgut|AI")
	UBurgutHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "Burgut|AI")
	UBurgutPerceptionComponent* GetPerceptionComponent() const { return PerceptionComponent; }

	/** Sinov uchun: boshi ustida holat va shubha foizini yozib turadi. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Burgut|AI")
	bool bDebugShowAwareness = false;

	/** Profile bo'lmasa ham doim to'g'ri qiymat qaytaradi. */
	const UBurgutEnemyProfile* GetProfileOrDefault() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Burgut|AI")
	TObjectPtr<UBurgutHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Burgut|AI")
	TObjectPtr<UBurgutPerceptionComponent> PerceptionComponent;

	/** Holat o'zgardi. Bola klass yoki Blueprint shu yerda animatsiya, chiroq rangi va hokazoni almashtiradi. */
	UFUNCTION(BlueprintNativeEvent, Category = "Burgut|AI")
	void OnAwarenessChanged(EBurgutAwareness OldState, EBurgutAwareness NewState);
	virtual void OnAwarenessChanged_Implementation(EBurgutAwareness OldState, EBurgutAwareness NewState);

	/** Holatga mos ovoz satrini aytadi (Profile'dagi ro'yxatdan tasodifiy). */
	UFUNCTION(BlueprintCallable, Category = "Burgut|AI")
	void SpeakFor(EBurgutAwareness State);

	/** Profile'dagi model va animatsiyani qo'yadi (muharrirda ham ko'rinadi). */
	void ApplyProfileVisuals();

	void SetAwareness(EBurgutAwareness NewState);
	virtual void UpdateAwareness(float DeltaSeconds);

	UFUNCTION()
	virtual void HandleDeath(AActor* Killer);

	// ---- Xatti-harakat: patrul, tekshirish, jang, qidiruv ----

	/** Har kadr: holatga qarab yuradi, qaraydi, otadi. Bola klass to'liq almashtirishi mumkin. */
	virtual void UpdateBehavior(float DeltaSeconds);

	/** Nuqtaga yuradi (NavMesh bo'lsa yo'l topib, bo'lmasa to'g'ri). Yetib kelgan bo'lsa true. */
	bool MoveTo(const FVector& Destination, float AcceptRadius);
	void StopMoving();
	void FaceTowards(const FVector& Location, float DeltaSeconds);

	/** Nishonga bitta o'q uzadi. */
	virtual void ShootAt(AActor* Target);

	FVector PickSearchPoint() const;

	UPROPERTY(VisibleInstanceOnly, Category = "Burgut|AI")
	TArray<FVector> PatrolPoints;

	int32 PatrolIndex = 0;
	float WaitTimer = 0.f;
	float SuspiciousTime = 0.f;
	float ReactionLeft = 0.f;
	float FireCooldown = 0.f;

	FVector SearchPoint = FVector::ZeroVector;
	bool bHasSearchPoint = false;
	float SearchPointWait = 0.f;
	float SearchPointTime = 0.f;

	FVector LastMoveTarget = FVector(1.0e9f);
	bool bMoveRequested = false;
	bool bDirectMove = false;

	EBurgutAwareness Awareness = EBurgutAwareness::Calm;
	FVector LastKnownLocation = FVector::ZeroVector;
	/** LastKnownLocation haqiqiy qiymatmi (dunyo markazi (0,0,0) ham haqiqiy joy bo'lishi mumkin). */
	bool bHasLastKnownLocation = false;
	float SearchTimeLeft = 0.f;
	double LastVoiceTime = -1000.0;
};
