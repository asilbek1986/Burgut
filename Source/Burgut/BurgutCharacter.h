// Burgut - o'yinchi qahramoni (Bahodir "Burgut").
// Boshqaruv: WASD - yurish, sichqoncha - qarash, Shift - yugurish, C yoki Ctrl - cho'kish,
// Probel - sakrash, sichqoncha chap tugmasi - otish/hujum, R - qayta o'qlash, M - xarita,
// E - harakat (generator, jasadni tintish/sudrash), 1-4 yoki g'ildirak - qurol almashtirish,
// H - bint, J - aptechka, B - durbin, T - dron, F5 - saqlash (3 marta), Enter - tasdiqlash.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BurgutCharacter.generated.h"

class UCameraComponent;
class UAmmoComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;
class ABurgutGuard;
class ABurgutDrone;

/** Ekrandagi menyu. */
enum class EBurgutMenu : uint8
{
	None,
	Main,
	Pause,
	Settings
};

UENUM(BlueprintType)
enum class EBurgutWeapon : uint8
{
	Rifle,      // 1 - avtomat
	Pistol,     // 2 - ovoz o'chirgichli to'pponcha
	Knife,      // 3 - pichoq
	Grenade     // 4 - granata
};

/** O'qotar qurol xususiyatlari. */
USTRUCT(BlueprintType)
struct FBurgutGunStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Gun")
	FString Name;

	/** O'qlar orasidagi vaqt, soniya. */
	UPROPERTY(EditAnywhere, Category = "Gun")
	float FireInterval = 0.1f;

	/** true - tugma bosib turilsa ketma-ket otadi, false - har bosishda bitta o'q. */
	UPROPERTY(EditAnywhere, Category = "Gun")
	bool bAutomatic = true;

	UPROPERTY(EditAnywhere, Category = "Gun")
	float Damage = 34.f;

	/** Otish masofasi, sm. */
	UPROPERTY(EditAnywhere, Category = "Gun")
	float Range = 30000.f;

	UPROPERTY(EditAnywhere, Category = "Gun")
	float BaseSpreadDeg = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Gun")
	float MovingSpreadDeg = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Gun")
	float RecoilPitchDeg = 0.45f;

	/** O'q ovozi soqchilarga qancha masofaga eshitiladi, sm. */
	UPROPERTY(EditAnywhere, Category = "Gun")
	float HearingRadius = 6000.f;
};

UCLASS()
class BURGUT_API ABurgutCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABurgutCharacter();

	/** Faqat avtomatik sinovlar uchun: pichoqni olib, zarba berish. */
	void TestKnifeAttack() { SelectKnife(); KnifeAttack(); }
	void TestSelectKnife() { SelectKnife(); }
	void TestToggleMap() { ToggleMap(); }
	void TestToggleDrone() { ToggleDrone(); }

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Hozirgi o'qotar qurolning o'q-dorisi (pichoq va granatada nullptr). */
	UAmmoComponent* GetAmmo() const;
	UAmmoComponent* GetRifleAmmo() const { return Ammo; }

	EBurgutWeapon GetCurrentWeapon() const { return CurrentWeapon; }
	bool IsSwitchingWeapon() const { return bSwitchingWeapon; }
	int32 GetGrenadeCount() const { return Grenades; }
	FString GetWeaponName(EBurgutWeapon Weapon) const;

	float GetHealth() const { return Health; }
	bool IsDead() const { return bDead; }
	bool IsSprinting() const;

	/** Qadam tovushi qancha masofaga eshitiladi (sm). Cho'kkanda va turganda 0. */
	float GetFootstepNoiseRadius() const;

	/** Ekran o'rtasida vaqtinchalik xabar ko'rsatish. */
	void ShowStatus(const FString& Text, float Seconds);
	const FString& GetStatusText() const { return StatusText; }
	bool HasStatus() const { return StatusTimeLeft > 0.f; }

	/** Qahramon yorug'likdami (projektor yoki soqchi fonari ostida). Greybox har lahzada yangilaydi. */
	void SetLit(bool bInLight) { bLit = bInLight; }
	bool IsLit() const { return bLit; }

	/** Kuzatuv kamerasi sizni qanchalik "ko'rib ulgurdi" (0..1). Greybox yangilaydi. */
	void SetCameraDetect(float Value) { CameraDetect = Value; }
	float GetCameraDetect() const { return CameraDetect; }

	/** Taktik xarita (M tugmasi) ochiqmi. */
	bool IsMapOpen() const { return bMapOpen; }

	/** E tugmasi uchun maslahat, yaqinda hech narsa bo'lmasa bo'sh. */
	FString GetInteractPrompt() const;

	// --- Jarohat va davolanish ---
	bool HasLegWound() const { return bLegWound; }
	bool HasArmWound() const { return bArmWound; }
	bool IsBleeding() const { return BleedRate > 0.f; }
	int32 GetBandageCount() const { return Bandages; }
	int32 GetMedkitCount() const { return Medkits; }
	bool IsHealing() const { return bHealing; }
	/** Davolanish jarayoni 0..1 (davolanmayotgan bo'lsa 0). */
	float GetHealProgress() const;

	// --- Durbin ---
	bool IsUsingBinoculars() const { return bBinoculars; }
	/** Durbin markazidagi nuqtagacha masofa, m (hech narsa bo'lmasa -1). */
	float GetBinocularRangeM() const { return BinocularRangeM; }

	bool IsDraggingBody() const { return DraggedBody.IsValid(); }

	// --- Dron ---
	bool IsDroneActive() const { return ActiveDrone.IsValid(); }
	ABurgutDrone* GetDrone() const { return ActiveDrone.Get(); }
	bool IsDroneLost() const { return bDroneLost; }
	float GetDroneBattery() const { return DroneBattery; }
	/** Dronni qaytarish (batareya tugasa yoki signal yo'qolsa dron o'zi chaqiradi). */
	void RecallDrone();
	/** Dron yo'qotildi (otib tushirildi). */
	void OnDroneLost(bool bShotDown);

	// --- Menyu (HUD chizadi) ---
	EBurgutMenu GetMenu() const { return Menu; }
	int32 GetMenuIndex() const { return MenuIndex; }
	FString GetMenuTitle() const;
	TArray<FString> GetMenuItems() const;

	/** Missiya tugadi (bajarildi yoki barbod bo'ldi): o'yin to'xtatiladi, ekranda natija. */
	void OnMissionEnded();

	// --- Harakat ---
	UPROPERTY(EditAnywhere, Category = "Burgut|Movement")
	float WalkSpeed = 350.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Movement")
	float SprintSpeed = 600.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Movement")
	float CrouchSpeed = 170.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Movement")
	float MouseSensitivity = 2.5f;

	// --- Qurollar ---
	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	FBurgutGunStats RifleStats;

	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	FBurgutGunStats PistolStats;

	/** Qurol almashtirish vaqti, soniya (qo'yish + olish). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	float WeaponSwitchTime = 0.8f;

	/** Pichoq bilan yetadigan masofa, sm. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	float KnifeRange = 170.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	float KnifeDamage = 50.f;

	/** Granata otish tezligi, sm/s. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	float GrenadeThrowSpeed = 1500.f;

	/** Bint bilan bog'lash vaqti, soniya. Qon to'xtaydi, jarohat oqibatlari ketadi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Medical")
	float BandageTime = 3.f;

	/** Aptechka ishlatish vaqti, soniya. +40 sog'liq. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Medical")
	float MedkitTime = 5.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Medical")
	float MedkitHeal = 40.f;

	/** Jasaddan olinadigan avtomat magazinlari soni. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Weapons")
	int32 MagazinesPerBody = 2;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UCameraComponent> Camera;

	/** Avtomat o'q-dorisi. */
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UAmmoComponent> Ammo;

	/** To'pponcha o'q-dorisi. */
	UPROPERTY(VisibleAnywhere, Category = "Burgut")
	TObjectPtr<UAmmoComponent> PistolAmmo;

	// --- Qo'ldagi qurol ko'rinishi (vaqtinchalik shakllar, keyin haqiqiy modellar) ---
	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<USceneComponent> ViewRoot;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UStaticMeshComponent> ViewRifle;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UStaticMeshComponent> ViewRifleMag;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UStaticMeshComponent> ViewPistol;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UStaticMeshComponent> ViewPistolSuppressor;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UStaticMeshComponent> ViewKnife;

	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UStaticMeshComponent> ViewGrenade;

	/** O'q uzilganda chaqnaydigan yorug'lik. */
	UPROPERTY(VisibleAnywhere, Category = "Burgut|View")
	TObjectPtr<UPointLightComponent> MuzzleFlash;

private:
	void UpdateKeyboardMovement();
	void Turn(float Value);
	void LookUp(float Value);
	void AddLook(float YawDelta, float PitchDelta);

	// Qurol
	void StartFire();
	void StopFire();
	void FireShot();
	void KnifeAttack();
	/** Pichoq tig'i nishonga yetgan payt: zarba yoki ovozsiz zararsizlantirish. */
	void KnifeStrike();
	/** Ko'rinishdagi pichoq harakati (silash / sanchish). */
	void UpdateKnifeSwing(float DeltaSeconds);
	void ThrowGrenade();
	void Reload();
	const FBurgutGunStats* GetCurrentGunStats() const;

	// Almashtirish
	void SelectWeapon(EBurgutWeapon Weapon);
	void FinishWeaponSwitch();
	void SelectRifle();
	void SelectPistol();
	void SelectKnife();
	void SelectGrenade();
	void NextWeapon();
	void PrevWeapon();
	void CycleWeapon(int32 Direction);

	// Boshqa
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();
	void JumpPressed();
	void ToggleMap();
	/** F9: sinov rejimi - dushmanlar qahramonni ko'rmaydi (binolar ichini ko'rib chiqish uchun). */
	void ToggleTestPassive();
	void Interact();
	ABurgutGuard* FindBody(bool bUnlootedOnly) const;
	void UpdateDraggedBody();

	// Jarohat va davolanish
	void ApplyWound(float& InOutDamage, struct FDamageEvent const& DamageEvent);
	void UseBandage();
	void UseMedkit();
	void StartHealing(bool bMedkit);
	void FinishHealing();
	void CancelHealing();
	void HandleDeath();

	// Menyu
	void OpenMenu(EBurgutMenu NewMenu);
	void CloseMenu();
	void MenuUp();
	void MenuDown();
	void MenuLeft();
	void MenuRight();
	void MenuSelect();
	void BackOrPausePressed();
	void AdjustSetting(int32 Direction);
	void QuitGame();
	void UpdateFootsteps(float DeltaSeconds);
	void UpdateViewModel(float DeltaSeconds);
	UStaticMeshComponent* CreateViewPart(const TCHAR* Name, UStaticMesh* InMesh, const FVector& Location, const FVector& Scale);

	// Missiya oqimi
	void ShowBriefing();
	void ConfirmPressed();
	void SaveCheckpoint();
	void ApplyCheckpoint();
	void ContinueFromCheckpoint();
	void RestartMissionFresh();
	void PauseGame();
	bool IsInMenu() const;

	// Dron
	void ToggleDrone();

	// Durbin
	void ToggleBinoculars();
	void SetBinoculars(bool bOn);
	void RestartLevel();

	UFUNCTION()
	void HandleReloadFinished();

	float Health = 100.f;
	bool bDead = false;
	bool bWantsSprint = false;
	bool bFiring = false;
	bool bMapOpen = false;
	bool bLit = false;
	float CameraDetect = 0.f;
	double LastShotTime = -100.0;
	double LastMeleeTime = -100.0;
	/** Pichoq harakati: -1 = yo'q, aks holda o'tgan vaqt. */
	float KnifeSwingTime = -1.f;
	/** true - orqadan sanchish (zararsizlantirish), false - yon tomonga silash. */
	bool bKnifeStab = false;
	bool bKnifeBaseSet = false;
	FVector KnifeBasePos = FVector::ZeroVector;
	FRotator KnifeBaseRot = FRotator::ZeroRotator;
	FTimerHandle KnifeStrikeTimer;

	EBurgutWeapon CurrentWeapon = EBurgutWeapon::Rifle;
	EBurgutWeapon PendingWeapon = EBurgutWeapon::Rifle;
	bool bSwitchingWeapon = false;
	int32 Grenades = 2;

	// Jarohat
	bool bLegWound = false;
	bool bArmWound = false;
	float BleedRate = 0.f;          // sog'liq / soniya
	int32 Bandages = 3;
	int32 Medkits = 1;
	bool bHealing = false;
	bool bHealingWithMedkit = false;
	float HealDuration = 0.f;
	double HealStartTime = 0.0;
	FTimerHandle HealTimerHandle;

	// Durbin
	bool bBinoculars = false;
	float BinocularRangeM = -1.f;
	float ArmSwayTime = 0.f;

	TWeakObjectPtr<ABurgutGuard> DraggedBody;

	TWeakObjectPtr<ABurgutDrone> ActiveDrone;
	float DroneBattery = 60.f;
	bool bDroneLost = false;

	EBurgutMenu Menu = EBurgutMenu::None;
	EBurgutMenu MenuBeforeSettings = EBurgutMenu::None;
	int32 MenuIndex = 0;
	float StepDistance = 0.f;
	float BobTime = 0.f;
	float RecoilKick = 0.f;
	float MuzzleFlashTime = 0.f;

	/** Haqiqiy qurol modellari topildimi (aks holda kub shakllar). */
	bool bRealWeaponModels = false;

	/** Qurollarning kameraga nisbatan joyi (sm). */
	FVector RifleViewPos = FVector(12.f, 20.f, -22.f);
	FVector PistolViewPos = FVector(24.f, 13.f, -15.5f);

	FString StatusText;
	float StatusTimeLeft = 0.f;

	FTimerHandle FireTimerHandle;
	FTimerHandle SwitchTimerHandle;
	FTimerHandle RestartTimerHandle;
	FTimerHandle BriefingTimerHandle;
};
