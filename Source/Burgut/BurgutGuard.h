// Burgut - soqchi. Holatlar: patrul -> shubha -> trevoga, yoki o'lim.
// Ko'radi (ko'rish burchagi va masofasi, to'siqlar orqali ko'rmaydi), eshitadi (qadam va o'q ovozi),
// jasadni ko'rsa trevoga ko'taradi, ratsiya orqali yaqindagi sheriklarini ogohlantiradi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BurgutTeamMember.h"
#include "BurgutGuard.generated.h"

class ABurgutGreybox;
class UStaticMeshComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;
class UAnimSequence;

UENUM(BlueprintType)
enum class EBurgutGuardState : uint8
{
	Patrol,
	Suspicious,
	Alert,
	Dead
};

UCLASS()
class BURGUT_API ABurgutGuard : public ACharacter, public IBurgutTeamMember
{
	GENERATED_BODY()

public:
	// IBurgutTeamMember: 1-missiya soqchilari ham umumiy jamoa tizimida - yangi agentlar ularni dushman deb taniydi,
	// agentlar ratsiyasi ularga yetadi. Shovqinni soqchilar o'z tizimi (ABurgutGuard::ReportNoise) orqali eshitadi.
	virtual EBurgutTeam GetBurgutTeam() const override { return EBurgutTeam::Enemies; }
	virtual bool IsTeamMemberAlive() const override;
	virtual void OnTeamAlert(const FVector& Location) override { AlertTo(Location); }
	virtual bool GetLastThreatLocation(FVector& OutLocation) const override { OutLocation = LastKnownLocation; return !LastKnownLocation.IsZero(); }

public:
	ABurgutGuard();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Patrul nuqtalari (dunyo koordinatalarida). */
	void SetPatrolPoints(const TArray<FVector>& Points);

	/** Shovqin: o'q ovozi bo'lsa darhol trevoga, qadam tovushi bo'lsa shubha. */
	void HearNoise(const FVector& Location, bool bGunshot);

	/** Berilgan radiusdagi barcha tirik soqchilarga shovqin haqida xabar beradi. */
	static void ReportNoise(UWorld* World, const FVector& Location, float Radius, bool bGunshot, AActor* Instigator);

	/** Biror joyda g'alati narsa bo'ldi (masalan chiroq o'chdi) - borib tekshiradi. */
	void Investigate(const FVector& Location);

	/** Nuqta shu soqchining qo'l fonari nuri ichidami. */
	bool IsPointInFlashlight(const FVector& WorldPos, const AActor* IgnoreActor) const;

	/** Qo'zg'almas post (minora, kamera xonasi): joyida turib atrofni kuzatadi. */
	void SetStationary(float ScanYawDeg, float ScanHalfAngleDeg);
	bool IsStationary() const { return bStationary; }

	/** Navbatchi (kamera operatori): tinch paytda qurolsiz, miltiq stolda yotadi; trevogada miltiqni oladi. */
	void SetDeskWeapon(const FVector& WorldLocation, const FRotator& WorldRotation);
	/** Kresloda o'tiradi (Mixamo "Typing" animatsiyasi Swat qiyofasida); trevogada turadi. */
	void SetSeated(bool bInSeated);
	/** Sinov rejimi (F9) yoqilganda: trevoga va shubha tushiriladi. */
	void CalmDownForTest() { if (State == EBurgutGuardState::Alert || State == EBurgutGuardState::Suspicious) { State = EBurgutGuardState::Patrol; } Suspicion = 0.f; IntruderSpottedTime = -1.0; }

	/** Juft patrul: bAsFollower bo'lsa sherigining ortidan yuradi. Sherigi jim yo'qolsa, ~6 soniyada sezadi va borib tekshiradi. */
	void SetPartner(ABurgutGuard* Other, bool bAsFollower);
	bool HasPartner() const { return Partner.IsValid(); }

	/** Smena almashinuvi: kazarmaga kirib dam oladi, keyin patrulga qaytadi. Trevogada darhol to'xtatiladi. */
	void GoOnBreak(const FVector& DoorPoint, const FVector& RestPoint, float RestSeconds);
	bool IsOnBreak() const { return BreakPhase != 0; }

	/** Ratsiya yoki kamera orqali trevoga: berilgan joyga qarab trevogaga o'tadi. */
	void AlertTo(const FVector& Location);
	FVector GetLastKnownLocation() const { return LastKnownLocation; }

	/** Dron termal kamerasi belgiladi: ekranda va xaritada ko'rinadi. */
	void Tag(float Seconds) { TaggedTime = FMath::Max(TaggedTime, Seconds); }
	bool IsTagged() const { return TaggedTime > 0.f && State != EBurgutGuardState::Dead; }
	/** Dron belgisi yana necha soniya amal qiladi. */
	float GetTaggedTime() const { return TaggedTime; }

	/** Orqadan pichoq bilan ovozsiz zararsizlantirish: hech kimga eshitilmaydi. */
	void SilentTakedown();

	/** Saqlangan o'yindan tiklash: soqchi o'sha joyda o'lik holda yotadi (statistikaga qo'shilmaydi). */
	void RestoreAsDead(const FVector& Location, const FRotator& Rotation, bool bWasLooted);

	bool IsLooted() const { return bLooted; }

		/** Jasadni tintish mumkinmi (o'lgan va hali tintilmagan). */
	bool CanBeLooted() const { return State == EBurgutGuardState::Dead && !bLooted; }
	void MarkLooted() { bLooted = true; }

	/** Jasadni sudrash: tana yelkasidan nishon nuqtaga tortiladi. */
	void DragTowards(const FVector& Target);

	EBurgutGuardState GetGuardState() const { return State; }

	/** Agentni o'z ko'zi bilan ko'rib, ratsiyada xabar berib ulgurdimi (ko'rgandan keyin ReportDelay soniya tirik qolsa). */
	bool HasReportedIntruder() const;
	/** Ko'rgandan keyin ratsiyada "begona agent!" deb xabar berishga ketadigan vaqt. Shu vaqt ichida o'ldirilsa - xabar bormaydi. */
	float ReportDelay = 10.f;
	float GetSuspicion() const { return Suspicion; }

	/** Ko'rish masofasi, sm (25 m). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float SightRange = 2500.f;

	/** Qorong'ida (qahramon yorug'likda bo'lmasa) ko'rish masofasi, sm (9 m). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float DarkSightRange = 900.f;

	/** Ko'rish burchagining yarmi, gradus. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float SightHalfAngle = 55.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float PatrolSpeed = 140.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float AlertSpeed = 380.f;

	/** Har bir patrul nuqtasida kutish, soniya. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float WaitAtPoint = 2.5f;

	/** Ratsiya orqali ogohlantirish radiusi, sm (50 m). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float RadioRange = 5000.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float ShotDamage = 12.f;

	/** O'yinchini ko'zdan yo'qotgach qancha soniya qidiradi, keyin tinchlanib postiga qaytadi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float SearchDuration = 20.f;

	/** Qidiruv radiusining eng kattasi, sm (18 m). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Guard")
	float SearchMaxRadius = 1800.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Visor;

	/** Ko'rinadigan tashqi qiyofa: Swat Guy (Mixamo). Manny ko'rinmas holda animatsiyani boshqaradi,
	 *  bu model esa IK Retargeter orqali uning pozasini real vaqtda takrorlaydi. */
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<USkeletalMeshComponent> Outfit;

	/** Qo'ldagi AK-47. */
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Rifle;

	/** Stolda yotgan miltiq (faqat navbatchida). */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DeskRifle;

	UPROPERTY()
	TSubclassOf<UAnimInstance> OutfitAnimClass;
	UPROPERTY()
	TObjectPtr<UAnimSequence> SeatedAnim;
	bool bSeatedOperator = false;
	bool bSeatedNow = false;
	void UpdateSeated();
	void UpdateDeskWeapon();

	/** Qo'l fonari (tunda yoqiladi). */
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<USpotLightComponent> Flashlight;

private:
	bool CanSee(const AActor* Target, float& OutDistance) const;
	void UpdateAwareness(float DeltaSeconds);
	void UpdateBehavior(float DeltaSeconds);
	void UpdateColor();

	/** Nuqta tomon yuradi. Yetib kelgan bo'lsa true qaytaradi. */
	bool MoveTowards(const FVector& Target);
	void FaceTowards(const FVector& Target, float DeltaSeconds);
	void FollowPatrol(float DeltaSeconds);
	void ScanArea(float DeltaSeconds);
	void FollowPartner(float DeltaSeconds);
	void UpdateBreak(float DeltaSeconds);

	// Qidiruv: o'yinchi ko'zdan yo'qolganda soqchilar tarqalib, har biri boshqa joyni tekshiradi.
	void UpdateSearch(float DeltaSeconds);
	void PickSearchPoint();
	bool bSearching = false;
	FVector SearchCenter = FVector::ZeroVector;
	FVector SearchTarget = FVector::ZeroVector;
	TArray<FVector> SearchVisited;
	int32 SearchPointsDone = 0;
	float SearchPointTimer = 0.f;
	float SearchLookTimer = 0.f;
	float SearchLookTotal = 0.f;
	float SearchBaseYaw = 0.f;

	// Juft patrul
	TWeakObjectPtr<ABurgutGuard> Partner;
	bool bFollower = false;
	bool bPartnerLossHandled = false;
	float PartnerMissingTime = 0.f;

	// Smena: 0 - yo'q, 1 - eshikka boradi, 2 - ichkariga kiradi, 3 - dam oladi, 4 - eshikdan chiqadi
	int32 BreakPhase = 0;
	FVector BreakDoor = FVector::ZeroVector;
	FVector BreakRest = FVector::ZeroVector;
	float BreakTimer = 0.f;

	/** NavMesh bo'lsa yo'l quradi; bo'lmasa to'g'ri yo'nalish + to'siqni aylanib o'tish. */
	void RebuildPath(const FVector& Target);
	FVector AvoidObstacles(const FVector& Dir) const;

	void BecomeAlert(bool bUseRadio);
	void ShootAtPlayer();
	void Die();
	void EnterDeadState(bool bInstant);
	void StartRagdoll();
	void SyncActorToRagdoll();
	bool bRagdoll = false;
	FVector LastHitDirection = FVector::ZeroVector;
	FTimerHandle RagdollTimerHandle;

	EBurgutGuardState State = EBurgutGuardState::Patrol;
	EBurgutGuardState ShownState = EBurgutGuardState::Dead;

	TArray<FVector> PatrolPoints;
	int32 PatrolIndex = 0;
	float WaitTimer = 0.f;

	float Suspicion = 0.f;
	float Health = 100.f;
	float TimeSinceSeen = 100.f;
	float LastSeenDistance = 0.f;
	float ShootCooldown = 1.f;
	float LookAroundYaw = 0.f;
	bool bSeesPlayer = false;
	/** Agentni birinchi marta aniq ko'rgan vaqt (trevoga holatida). -1 = ko'rmagan. */
	double IntruderSpottedTime = -1.0;
	bool bBodyDiscovered = false;
	bool bLooted = false;

	// Qo'zg'almas post
	bool bStationary = false;
	float ScanYaw = 0.f;
	float ScanHalfAngle = 0.f;
	float ScanTime = 0.f;

	// Yo'l topish
	TArray<FVector> PathPoints;
	int32 PathIndex = 0;
	FVector PathTarget = FVector(1.0e9f);
	double LastPathTime = -100.0;
	float StuckTimer = 0.f;
	float SidestepTimer = 0.f;
	float AvoidSide = 1.f;
	float StepDistance = 0.f;
	float TaggedTime = 0.f;
	FVector LastKnownLocation = FVector::ZeroVector;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;

	/** Yiqilish animatsiyasi (Manny). */
	UPROPERTY()
	TObjectPtr<UAnimSequence> DeathAnim;

	/** Avtomatli turish, yurish, yugurish va o'q tegishi animatsiyalari. */
	UPROPERTY()
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> JogAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> HitAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> LoopAnim;

	float HitReactTime = 0.f;
	float PoseLogTimer = 0.f;

	void UpdateLocomotionAnim(float DeltaSeconds);

	TWeakObjectPtr<ABurgutGreybox> Base;
};
