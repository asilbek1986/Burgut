// Burgut - o'yin boshlanganda qahramonga AmmoComponent'ni avtomatik ulaydi.
// Sichqonchaning chap tugmasi: o'q sarflanadi. R: qayta o'qlash.
// O'q soni ekranning yuqori qismida ko'rinadi (vaqtinchalik, keyin HUD bilan almashtiriladi).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BurgutAmmoSubsystem.generated.h"

class APawn;
class UAmmoComponent;
class UInputComponent;

UCLASS()
class BURGUT_API UBurgutAmmoSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Har 0,5 soniyada qahramon paydo bo'lganini tekshiradi (qayta tug'ilganda ham). */
	void CheckPlayer();

	void OnFirePressed();
	void OnReloadPressed();

	UFUNCTION()
	void HandleAmmoChanged(int32 AmmoInMagazine, int32 ReserveAmmo, int32 SpareMagazineCount);

	UFUNCTION()
	void HandleReloadFinished();

	void ShowMessage(int32 Key, const FString& Text, const FColor& Color, float Seconds) const;

	UPROPERTY()
	TObjectPtr<UInputComponent> AmmoInput;

	TWeakObjectPtr<APawn> SetupPawn;
	TWeakObjectPtr<UAmmoComponent> Ammo;
	FTimerHandle CheckTimerHandle;
};
