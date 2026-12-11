// Burgut - razvedka droni. T tugmasi bilan uchiriladi va qaytariladi.
// Boshqaruv: WASD - uchish, Probel - yuqoriga, Ctrl/C - pastga, sichqoncha - kamera.
// Termal kamera: ko'rilgan soqchilar 30 soniyaga belgilanadi (qorong'ida ham).
// Cheklovlar: batareya, signal masofasi, shamol; soqchilar g'uvillashni eshitadi va otib tushirishi mumkin.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BurgutDrone.generated.h"

class ABurgutCharacter;
class UCameraComponent;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class BURGUT_API ABurgutDrone : public AActor
{
	GENERATED_BODY()

public:
	ABurgutDrone();

	virtual void Tick(float DeltaSeconds) override;

	/** Uchirilganda: kim boshqaradi va qancha batareya bor. */
	void Launch(ABurgutCharacter* InHero, float InBattery, float StartYaw);

	/** Qahramon kiritgan boshqaruv: oldinga/yonga/yuqoriga (-1..1). */
	void SetMoveInput(float Forward, float Right, float Up);
	void AddLook(float YawDelta, float PitchDelta);

	/** Soqchi otib tushirdi. */
	void ShotDown();

	float GetBattery() const { return Battery; }
	float GetBattery01() const { return MaxBattery > 0.f ? Battery / MaxBattery : 0.f; }
	float GetDistanceToHeroM() const;
	float GetHeightM() const;
	/** Termal kamera ko'rish burchagi (gradus) - xaritadagi ko'rish sektori uchun. */
	float GetViewFov() const;
	/** Kamera qarab turgan gorizontal yo'nalish (dunyo yaw). */
	float GetViewYaw() const;
	bool IsSignalWeak() const { return GetDistanceToHeroM() > MaxRangeM * 0.85f; }

	UPROPERTY(EditAnywhere, Category = "Burgut|Drone")
	float MaxBattery = 60.f;

	/** Signal yetadigan masofa, m. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Drone")
	float MaxRangeM = 80.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Drone")
	float MaxSpeed = 900.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Drone")
	float VerticalSpeed = 400.f;

	/** Termal kamera soqchini ko'ra oladigan masofa, sm. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Drone")
	float ThermalRange = 6000.f;

	/** Belgilangan soqchi necha soniya ko'rinib turadi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Drone")
	float TagDuration = 30.f;

private:
	void TagVisibleGuards();

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TArray<TObjectPtr<UStaticMeshComponent>> Rotors;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UPointLightComponent> StatusLight;

	TWeakObjectPtr<ABurgutCharacter> Hero;
	FVector Velocity = FVector::ZeroVector;
	FVector MoveInput = FVector::ZeroVector;
	FRotator ViewRotation = FRotator(-20.f, 0.f, 0.f);
	float Battery = 60.f;
	float HumTimer = 0.f;
	float TagTimer = 0.f;
	float WindTime = 0.f;
	bool bStorm = false;
	bool bDown = false;
};
