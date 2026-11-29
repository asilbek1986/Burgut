// Burgut - qo'l granatasi. Fizika bilan uchadi, sakraydi, 3,5 soniyadan keyin portlaydi.
// Portlash: radius bo'yicha zarar (devor orqasidagilarga tegmaydi), 80 m gacha eshitiladi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BurgutGrenade.generated.h"

class UStaticMeshComponent;

UCLASS()
class BURGUT_API ABurgutGrenade : public AActor
{
	GENERATED_BODY()

public:
	ABurgutGrenade();

	/** Otilgandan keyin boshlang'ich tezlik beradi. */
	void Throw(const FVector& Velocity);

	UPROPERTY(EditAnywhere, Category = "Burgut|Grenade")
	float FuseTime = 3.5f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Grenade")
	float MaxDamage = 200.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Grenade")
	float MinDamage = 10.f;

	/** To'liq zarar radiusi, sm. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Grenade")
	float InnerRadius = 300.f;

	/** Zarar yetadigan eng uzoq masofa, sm. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Grenade")
	float OuterRadius = 700.f;

	/** Portlash ovozi eshitiladigan masofa, sm. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Grenade")
	float HearingRadius = 8000.f;

protected:
	virtual void BeginPlay() override;

private:
	void Explode();

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Haqiqiy granata modeli (faqat ko'rinish). */
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UStaticMeshComponent> Visual;

	FTimerHandle FuseTimerHandle;
};
