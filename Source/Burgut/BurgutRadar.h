// Burgut - radar posti: oq radar gumbazi (radom) beton baraban ustida, panjarali antenna machtasi
// (tepasida aylanuvchi kuzatuv antennasi), katta likopcha antenna va ko'chma radar tirkamasi.
// Tunda: gumbaz pastdan projektorlar bilan yoritiladi, machta va gumbaz tepasida qizil
// to'siq chiroqlari milt-milt qiladi (samolyotlar uchun - haqiqiy radar postlaridagidek).
// Aktor yer sathida turadi; har bir qism o'z ostidagi yer balandligini nur bilan topadi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BurgutRadar.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;

UCLASS()
class BURGUT_API ABurgutRadar : public AActor
{
	GENERATED_BODY()

public:
	ABurgutRadar();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Radar gumbazining diametri, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	float DomeDiameterM = 18.f;

	/** Gumbaz ostidagi beton baraban: diametri va balandligi, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	float DrumDiameterM = 13.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	float DrumHeightM = 7.f;

	/** Antenna machtasi: nechta 9,5 m lik bo'lak ustma-ust (3 = ~28 m). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Radar", meta = (ClampMin = "1", ClampMax = "5"))
	int32 MastSegments = 3;

	/** Qismlarning gumbazga nisbatan joyi (aktorning mahalliy metrlarida). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	FVector2D MastOffsetM = FVector2D(4.f, 24.f);

	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	FVector2D DishOffsetM = FVector2D(-6.f, -22.f);

	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	FVector2D TrailerOffsetM = FVector2D(16.f, -8.f);

	/** Machta tepasidagi kuzatuv antennasining aylanish tezligi (gradus/soniya). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	float AntennaSpinDegPerSec = 60.f;

	/** Radar ishdan chiqarilganmi (boshqaruv paneli buzilgan). */
	bool IsDisabled() const { return bDisabled; }

	/** Radarni o'chiradi/yoqadi: antenna to'xtaydi, chiroqlar so'nadi, paneldan uchqun chiqadi. */
	void SetDisabled(bool bNewDisabled);

	/** Barabandagi boshqaruv paneli (eshik yonida) - dunyoda. */
	FVector GetPanelWorldLocation() const;

	/** Panel oldida qo'riqchi turadigan joy - dunyoda (yer sathida emas, aktor Z da). */
	FVector GetGuardPostWorldLocation() const;

	/** Radar atrofini aylanuvchi patrul yo'li - dunyoda (XY muhim, Z aktor sathida). */
	TArray<FVector> GetPatrolRouteWorld() const;

	/** Nuqta eshik chirog'i ostidami (chiroq butun va radar ishlayotgan bo'lsa). */
	bool IsPointLit(const FVector& WorldPos, const AActor* IgnoreActor) const;

	/** Eshik chirog'i otib sindirilganmi. */
	bool IsDoorLightBroken() const { return bDoorLightBroken; }

	/** O'q eshik chirog'iga tegsa - chiroq sinadi, yaqindagi soqchilar tekshirgani keladi. */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Atrofida daraxt ekilmaydigan radius (BurgutForest o'qiydi), metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Radar")
	float ClearRadiusM = 40.f;

private:
	UStaticMeshComponent* AddMesh(UStaticMesh* Mesh, const FVector& LocCm, const FRotator& Rot, const FVector& Scale, UMaterialInterface* Mat, bool bCollide);
	UPointLightComponent* AddLight(const FVector& LocCm, const FLinearColor& Color, float Candelas, float RadiusCm);
	void AddFlood(const FVector& LocCm, const FRotator& Rot);
	float GroundZ(const FVector2D& LocalM) const;
	void BreakDoorLight();

	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> MastMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> TrailerMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> RadomeMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> ConcreteMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> MetalMat;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> SpinAntenna;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> BeaconLights;
	UPROPERTY() TArray<TObjectPtr<class USpotLightComponent>> FloodLights;
	UPROPERTY() TObjectPtr<UPointLightComponent> DoorLight;
	/** Eshik chirog'ining lampasi - o'q tegishi uchun kichik shar. */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> DoorBulb;
	bool bDoorLightBroken = false;
	UPROPERTY() TObjectPtr<UPointLightComponent> SparkLight;

	/** Radar g'uvillashi (Radar to'plamidagi Cue_LowHum): ishlayotganda eshitiladi, o'chirilsa jim. */
	UPROPERTY() TObjectPtr<class UAudioComponent> HumAudio;
	void UpdateHumAudio();
	bool bHumMissing = false;
	FVector PanelLocalCm = FVector::ZeroVector;
	float BlinkTime = 0.f;
	float SparkTime = 0.f;
	bool bDisabled = false;
};
