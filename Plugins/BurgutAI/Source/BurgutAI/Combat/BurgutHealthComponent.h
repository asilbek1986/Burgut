// BurgutAI - sog'liq komponenti. Qahramonlar ham, dushmanlar ham ishlatadi.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BurgutHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBurgutOnDamaged, float, Damage, AActor*, Causer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBurgutOnDied, AActor*, Killer);

UCLASS(ClassGroup = (Burgut), meta = (BlueprintSpawnableComponent))
class BURGUTAI_API UBurgutHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBurgutHealthComponent();

	/** Sog'liqni to'liq qilib boshlaydi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Sog'liq")
	void InitHealth(float InMaxHealth);

	/** Zarar beradi. Haqiqatda ayirilgan miqdorni qaytaradi. */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Sog'liq")
	float ApplyDamage(float Amount, AActor* Causer);

	/** Darhol o'ldiradi (masalan orqadan pichoq bilan). */
	UFUNCTION(BlueprintCallable, Category = "Burgut|Sog'liq")
	void Kill(AActor* Causer);

	UFUNCTION(BlueprintPure, Category = "Burgut|Sog'liq")
	bool IsDead() const { return Health <= 0.f; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Sog'liq")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Burgut|Sog'liq")
	float GetMaxHealth() const { return MaxHealth; }

	UPROPERTY(BlueprintAssignable, Category = "Burgut|Sog'liq")
	FBurgutOnDamaged OnDamaged;

	UPROPERTY(BlueprintAssignable, Category = "Burgut|Sog'liq")
	FBurgutOnDied OnDied;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Burgut|Sog'liq")
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Burgut|Sog'liq")
	float Health = 100.f;

	/** OnDied allaqachon e'lon qilinganmi (qayta kirishda ikki marta ketmasin). */
	bool bDeathBroadcast = false;
};
