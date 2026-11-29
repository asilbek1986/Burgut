// Burgut - o'q-dori va magazin tizimi.
// Realizm: har bir magazin alohida hisoblanadi. Qayta o'qlaganda yarim
// magazin yo'qolmaydi - u xaltaga qaytadi va keyin yana ishlatilishi mumkin.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AmmoComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAmmoChanged, int32, AmmoInMagazine, int32, ReserveAmmo, int32, SpareMagazineCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnReloadFinished);

UCLASS(ClassGroup = (Burgut), meta = (BlueprintSpawnableComponent))
class BURGUT_API UAmmoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAmmoComponent();

	/** Bitta magazindagi o'qlar soni (masalan AK-74 uchun 30). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo", meta = (ClampMin = "1"))
	int32 MagazineSize = 30;

	/** O'yin boshida xaltadagi to'la zaxira magazinlar soni. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo", meta = (ClampMin = "0"))
	int32 StartingSpareMagazines = 3;

	/** Qayta o'qlash vaqti, soniyada. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo", meta = (ClampMin = "0.1"))
	float ReloadTime = 2.2f;

	/** Bitta o'q sarflaydi. Magazin bo'sh yoki qayta o'qlanayotgan bo'lsa false qaytaradi. */
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	bool TryConsumeRound();

	/** Qayta o'qlashni boshlaydi. Xaltada joriy magazindan to'laroq magazin bo'lmasa false. */
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	bool StartReload();

	/** Qayta o'qlashni to'xtatadi (masalan, qahramon yugurib ketsa). */
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	void CancelReload();

	/** Yerdan topilgan magazinni xaltaga qo'shadi. */
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	void AddMagazine(int32 Rounds);

	UFUNCTION(BlueprintPure, Category = "Ammo")
	int32 GetAmmoInMagazine() const { return AmmoInMagazine; }

	UFUNCTION(BlueprintPure, Category = "Ammo")
	int32 GetReserveAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Ammo")
	int32 GetSpareMagazineCount() const { return SpareMagazines.Num(); }

	UFUNCTION(BlueprintPure, Category = "Ammo")
	bool IsReloading() const { return bIsReloading; }

	/** Saqlash uchun: magazindagi o'q va xaltadagi magazinlar. */
	void GetState(int32& OutAmmoInMagazine, TArray<int32>& OutSpareMagazines) const;

	/** Saqlangan holatni tiklash (BeginPlay'dan keyin chaqiriladi). */
	void SetState(int32 InAmmoInMagazine, const TArray<int32>& InSpareMagazines);

	/** O'q soni o'zgarganda chaqiriladi - ekrandagi yozuv (HUD) uchun. */
	UPROPERTY(BlueprintAssignable, Category = "Ammo")
	FOnAmmoChanged OnAmmoChanged;

	/** Qayta o'qlash tugaganda chaqiriladi. */
	UPROPERTY(BlueprintAssignable, Category = "Ammo")
	FOnReloadFinished OnReloadFinished;

protected:
	virtual void BeginPlay() override;

private:
	void FinishReload();
	void BroadcastAmmo();

	/** Joriy magazindan ko'proq o'qi bor eng to'la zaxira magazin indeksi, yo'q bo'lsa INDEX_NONE. */
	int32 FindBestSpareMagazine() const;

	UPROPERTY(VisibleInstanceOnly, Category = "Ammo|Debug")
	int32 AmmoInMagazine = 0;

	/** Xaltadagi har bir magazindagi o'qlar soni. */
	UPROPERTY(VisibleInstanceOnly, Category = "Ammo|Debug")
	TArray<int32> SpareMagazines;

	bool bIsReloading = false;

	FTimerHandle ReloadTimerHandle;
};
