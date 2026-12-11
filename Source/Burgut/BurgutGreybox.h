// Burgut - 1-missiya: Norvegiya radar bazasining greybox maketi (oddiy kublardan).
// Joylashuv Docs\Mission1_Map.png xaritasiga mos. Zonalar:
// 1 tepalik, 2 perimetr (A teshik, B darvoza, C quvur, shimoliy darvoza), 3 hovli (kazarma, generator,
// kamera xonasi, garaj, yashiklar), 4 bosh bino va server xonasi, 5 vertolyot maydonchasi.
// Missiya: server xonasiga kirib kodlarni olish, keyin vertolyot maydonchasiga yetish.
//
// O'lchamlar metrda yozilgan (1 m = 100 Unreal birligi). Shimol = +X.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "BurgutGreybox.generated.h"

class ABurgutCharacter;
class ABurgutGuard;
struct FBurgutCheckpoint;
class UStaticMesh;
class UStaticMeshComponent;
class USpotLightComponent;
class UMaterialInterface;
class UInstancedStaticMeshComponent;
class USkeletalMesh;

/** Greybox kubi haqida yozuv: haqiqiy model bilan almashtirish uchun. */
struct FGreyPiece
{
	FString Name;
	FVector CenterM = FVector::ZeroVector;
	FVector SizeM = FVector::ZeroVector;
	UStaticMeshComponent* Comp = nullptr;
};

/** Taktik xarita uchun bitta to'rtburchak (mahalliy metrlarda). O'lchami 0 bo'lsa - faqat yozuv. */
struct FBurgutMapRect
{
	FVector2D CenterM = FVector2D::ZeroVector;
	FVector2D SizeM = FVector2D::ZeroVector;
	FLinearColor Color = FLinearColor::Gray;
	FString Label;
};

UCLASS()
class BURGUT_API ABurgutGreybox : public AActor
{
	GENERATED_BODY()

public:
	ABurgutGreybox();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** O'yinchi tepalik ustida, bazaga qarab paydo bo'ladi. */
	FTransform GetPlayerSpawnTransform() const;

	/** Xarita uchun bazadagi barcha inshootlar. */
	const TArray<FBurgutMapRect>& GetMapRects() const { return MapRects; }
	/** Mahalliy metr -> dunyo koordinatasi (xarita va sun'iy yo'ldosh surati uchun). */
	FVector MapToWorld(const FVector& PosM) const { return ToWorld(PosM); }

	/** Dunyo nuqtasini bazaning mahalliy metr koordinatasiga aylantiradi. */
	FVector ToLocalMeters(const FVector& WorldPos) const;

	bool HasCodes() const { return bHasCodes; }
	bool HasPassword() const { return bHasPassword; }
	bool IsMissionComplete() const { return bMissionComplete; }

	static FVector2D GetTerminalPosM() { return FVector2D(24.f, 28.f); }
	/** Server paroli: kazarmadagi ofitser stoli. */
	static FVector2D GetPasswordPosM() { return FVector2D(6.5f, -56.5f); }
	static FVector2D GetGeneratorPosM() { return FVector2D(1.f, 0.f); }

	/** Nuqta yoritilganmi: projektor nuri yoki soqchi fonari ostida, to'siqsiz. Kunduzi doim true. */
	bool IsPointLit(const FVector& WorldPos, const AActor* IgnoreActor) const;

	/** Qor bo'ronida shamol qadam tovushini bosadi. */
	float GetNoiseMultiplier() const { return bSnowStorm ? 0.7f : 1.f; }

	bool IsNight() const { return bNight; }

	/** Saqlash: baza holatini yozib oladi / tiklaydi. */
	void CaptureCheckpoint(FBurgutCheckpoint& OutCheckpoint) const;
	void ApplyCheckpoint(const FBurgutCheckpoint& Checkpoint);

	/** Kodlarni yuklash jarayoni: 0..1 (terminalda E bosib turiladi). */
	float GetUploadProgress() const { return bHasCodes ? 1.f : UploadProgress; }

	/** Vertolyot kelishiga qolgan vaqt, soniya (-1 = chaqirilmagan yoki allaqachon qo'ngan). */
	float GetEvacTimeLeft() const { return (bEvacCalled && EvacTimer > 0.f && !bMissionComplete) ? EvacTimer : -1.f; }

	/** Vertolyot maydonchaga qo'nganmi. */
	bool IsHelicopterLanded() const { return bEvacCalled && EvacTimer <= 0.f; }

	/** Kodlarni serverdan yuklash necha soniya davom etadi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Missiya")
	float UploadSeconds = 40.f;

	/** Shimoliy darvozadan chiqqandan keyin vertolyot necha soniyada keladi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Missiya")
	float EvacSeconds = 60.f;

	/** Trevogadan keyin kodlar o'chirilguncha qolgan vaqt, soniya (-1 = hisob yo'q). */
	float GetWipeTimeLeft() const { return (WipeTimer > 0.f && !bHasCodes) ? WipeTimer : -1.f; }

	/** Kameralar ishlaydimi: generator yoqilgan va kamera navbatchisi tirik. */
	bool AreCamerasActive() const;
	bool IsGeneratorOn() const { return bGeneratorOn; }

	/** E tugmasi: yaqindagi narsa bilan harakat (generator). */
	bool TryInteract(ABurgutCharacter* Hero);

	/** Ekranda ko'rsatiladigan maslahat ("[E] ..."), yaqinda hech narsa bo'lmasa bo'sh. */
	FString GetInteractPrompt(const ABurgutCharacter* Hero) const;

	/** Tun: quyosh botadi, oy nuri, projektorlar va fonarlar ishlaydi. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bNight = true;

	/** Qor bo'roni: quyuq tuman, shamol qadam tovushini bosadi. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bSnowStorm = true;
	/** Bazaning o'z (dushman) vertolyot maydonchasi: shimoliy darvoza ro'parasida. */
	static FVector2D GetHelipadPosM() { return FVector2D(55.f, 0.f); }

	/** Evakuatsiya nuqtasi (bazaning mahalliy metrlarida). Lvl_Norway da: fyord boshi, bazadan ~680 m uzoqda. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Evakuatsiya")
	FVector2D EvacPosM = FVector2D(555.8f, -395.f);

	/** Evakuatsiya nuqtasiga shu masofada vertolyot chaqiriladi, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Evakuatsiya")
	float EvacCallRadiusM = 40.f;

	/** Vertolyot qo'ngach, bortga chiqish uchun shu masofaga yetish kerak, metr. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Evakuatsiya")
	float EvacBoardRadiusM = 9.f;

	FVector2D GetEvacPosM() const { return EvacPosM; }

	/** Radar posti (darajada bo'lsa). U ishlab turganda vertolyot chaqirib bo'lmaydi. */
	class ABurgutRadar* GetRadar() const { return Radar.Get(); }

	/** Radar ishdan chiqarilganmi (radar bo'lmasa - true, shart yo'q). */
	bool IsRadarDisabled() const;

	/** Radarni o'chirish jarayoni: 0..1 (panelda E bosib turiladi). */
	float GetRadarProgress() const { return RadarProgress; }

	/** Radar panelida E necha soniya bosib turiladi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Missiya")
	float RadarSabotageSeconds = 10.f;

	/** Evakuatsiya nuqtasi dunyoda (yer sathida, agar topilgan bo'lsa). */
	FVector GetEvacWorldLocation() const;

	/** Qahramondan evakuatsiyagacha gorizontal masofa, metr. */
	float GetEvacDistanceM(const FVector& WorldPos) const;

	/** Darajada tayyor tog'-manzara (yer, osmon, o'rmon) bo'lsa: o'z yerimiz, tepaligimiz,
	 *  daraxtlarimiz va osmon sozlamalarimiz o'chiriladi. O'yinchi bazaning janubidan boshlaydi. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bUseLevelEnvironment = false;

	/** Tayyor manzarada o'yinchi bazadan qancha janubda (metr) boshlaydi. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	float StartDistanceM = 100.f;

	/** Yonib turgan derazalarning yorqinligi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Tun")
	float WindowGlowStrength = 6.f;

	/** Tungi ekspozitsiya (EV). Kattaroq son - yorug'roq tasvir. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Tun")
	float NightExposureEV = 1.5f;

	/** Oy nuri kuchi (lyuks). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Tun")
	float MoonLux = 0.6f;

	/** Osmon yorug'ligi kuchi (atrofga tarqaladigan nur). */
	UPROPERTY(EditAnywhere, Category = "Burgut|Tun")
	float SkyLightIntensity = 0.6f;

	/** Kublar ustidan haqiqiy modellar (MOUT, Megascans, qarag'aylar). O'chirilsa - oddiy kulrang maket. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bRealModels = true;

	/** Perimetr chegaralari, bazaning mahalliy metrlarida (markazdan). Darajadagi binolarga moslash uchun. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Perimetr")
	float PerimeterNorthM = 40.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Perimetr")
	float PerimeterSouthM = 40.f;

	UPROPERTY(EditAnywhere, Category = "Burgut|Perimetr")
	float PerimeterHalfWidthM = 40.f;

	/** Shimoliy darvoza eni (m): vertolyot maydonchasi sig'ishi uchun kengaytirish mumkin. */
	UPROPERTY(EditAnywhere, Category = "Burgut|Perimetr")
	float NorthGateWidthM = 4.f;

	/** Faqat perimetr (beton devor, sim to'r, tikanli sim, quvur) ko'rinadi, qolgan maket yashiriladi.
	 *  Darajada binolar alohida (Norway_*) qurilgan bo'lsa ishlatiladi. To'qnashuv va o'yin mantig'i o'zgarmaydi. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bShowOnlyPerimeter = false;

	/** O'yin boshlanganda soqchilarni joylashtirish. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bSpawnGuards = true;

	/** BurgutAI sinovi: yangi umumiy AI'dagi dushmanni (BP_Dushman_Soqchi) hovliga qo'yadi. */
	UPROPERTY(EditAnywhere, Category = "Burgut|AI")
	bool bSpawnBurgutAITest = true;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* AddBox(const TCHAR* Name, const FVector& CenterM, const FVector& SizeM, float YawDeg = 0.f, const TCHAR* MapLabel = nullptr);
	UStaticMeshComponent* AddRamp(const TCHAR* Name, const FVector& CenterM, const FVector& SizeM, float YawDeg, float PitchDeg);
	void AddMapLabel(const TCHAR* Label, const FVector2D& PosM);
	void AddLight(const TCHAR* Name, const FVector& PosM, float Candelas);
	void AddProjector(const TCHAR* Name, const FVector& PosM, float YawDeg, float PitchDeg, bool bSweep);
	void ApplyEnvironment();
	void StartSelfShots();
	void StartRadarTest();
	void StartAgentTest();
	void StartWallTest();
	void StartKnifeTest(int32 Mode);
	void KnifeTestLog(const TCHAR* Step);
	/** Kamera xonasidagi monitorlar shitirlashi (SecurityCameras to'plami): kameralar ishlaganda eshitiladi. */
	UPROPERTY() TObjectPtr<class UAudioComponent> CctvAudio;
	bool bCctvMissing = false;
	void UpdateCctvAudio(bool bActive);
	/** Generator va server xonasi g'uvillashi (Radar to'plamidagi past g'uvillash, boshqa balandlikda). */
	UPROPERTY() TObjectPtr<class UAudioComponent> GeneratorAudio;
	UPROPERTY() TObjectPtr<class UAudioComponent> ServerAudio;
	bool bHumMissing = false;
	void UpdateMachineAudio();
	class UAudioComponent* MakeLoopAudio(const TCHAR* Name, class USoundBase* Sound, const FVector& PosM, float Volume, float Pitch, float FalloffCm);
	void StartFpsTest();
	void ApplyFpsConfig(int32 Id, bool bOn);
	bool bFpsSampling = false;
	double FpsAccum = 0.0;
	double FpsWorst = 0.0;
	int32 FpsFrames = 0;
	/** Sinov rejimi: qahramon shu yo'nalishda yuradi (nol - yurmaydi). */
	FVector TestMoveDir = FVector::ZeroVector;
	TWeakObjectPtr<ABurgutGuard> TestTargetGuard;
	int32 TestKnifeMode = 0;
	void TestTeleportHero(const FVector& WorldTarget, const FVector& LookAt);
	void TestLog(const TCHAR* Step);
	/** -BurgutRadarTest: E tugmasi bosib turilgandek. */
	bool bTestHoldE = false;
	void SetGeneratorOn(bool bOn, bool bNotifyGuards = true);
	bool IsHeroNear(const ABurgutCharacter* Hero, const FVector2D& PosM, float RadiusM) const;
	ABurgutGuard* SpawnGuard(const TArray<FVector>& PointsM);
	ABurgutGuard* SpawnPostGuard(const FVector& PosM, float ScanYawDeg, float ScanHalfAngleDeg, float SightRangeM, float DarkSightRangeM);
	void AddCamera(const TCHAR* Name, const FVector& PosM, float YawDeg, float PitchDeg);

	void UpdateCameras(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateRadioCheck(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateReinforcements(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateShiftChange(float DeltaSeconds);
	void UpdateMissionFlow(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateObjectives(float DeltaSeconds, ABurgutCharacter* Hero);
	bool ReplaceCollision(UStaticMeshComponent* GreyComp, const UStaticMesh* Mesh) const;
	void FailMission(ABurgutCharacter* Hero, const FString& Reason);

	/** Mahalliy metr koordinatasini dunyo koordinatasiga (sm) aylantiradi. */
	FVector ToWorld(const FVector& PosM) const;

	/** Dunyo metrlaridagi nuqtaning yer sathi, bazaning mahalliy metrlarida (+UpM). Topilmasa Z = UpM. */
	FVector GroundLocalM(float WorldXM, float WorldYM, float UpM) const;

	// Evakuatsiya nuqtasi: signal mash'alasi va qo'nayotgan vertolyot projektori.
	void BuildEvacMarker();

	/** C yo'l: sharqiy panjara ostidan o'tadigan drenaj tunneli (BeginPlay'da, yer sathiga qarab quriladi). */
	void BuildDrainTunnel();

	// Binolar ichi (BurgutInteriors.cpp).
	void DressCameraRoom();
	float InteriorFloorZ(float XM, float YM, float FromZM) const;
	UStaticMeshComponent* InteriorBlock(const TCHAR* Name, const FVector& BottomCenterM, const FVector& SizeM, const FLinearColor& Color, float YawDeg, bool bCollide);
	UStaticMeshComponent* InteriorProp(const TCHAR* MeshPath, const FVector& BottomCenterM, float YawDeg, float HeightM, bool bCollide = false);
	void InteriorText(const FString& Text, const FVector& PosM, float YawDeg, float SizeCm, const FColor& Color);
	void InteriorChair(const FVector& BottomM, float YawDeg);
	void InteriorShelf(const FVector& BottomM, float YawDeg, int32 Seed);
	void SetGrateCut(bool bCut);
	void StartDrainTest();
	/** Tunnelning tashqi og'zidagi panjara (E bosib turib 5 s da kesiladi). */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> GrateComp;
	FVector2D GratePosM = FVector2D::ZeroVector;
	float GrateProgress = 0.f;
	float GrateSoundTimer = 0.f;
	bool bGrateCut = false;
	void UpdateEvacMarker(float DeltaSeconds);
	UPROPERTY() TObjectPtr<class UPointLightComponent> EvacFlare;
	UPROPERTY() TObjectPtr<USpotLightComponent> EvacHeliLight;
	float EvacGroundZ = 0.f;
	bool bEvacGroundFound = false;
	float FlareTime = 0.f;

	// Radar posti
	TWeakObjectPtr<class ABurgutRadar> Radar;
	float RadarProgress = 0.f;
	float RadarNagTimer = 0.f;
	bool IsHeroNearRadarPanel(const ABurgutCharacter* Hero) const;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	// Prototip materiallari (LevelPrototyping): binolar, metall, yashiklar.
	UPROPERTY()
	TObjectPtr<UMaterialInterface> GridGrayMat;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GridGray2Mat;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GridDarkMat;

	void ApplyMaterial(UStaticMeshComponent* Comp, const FString& Name) const;

	// --- Haqiqiy modellar (BurgutGreyboxDress.cpp) ---
	void LoadDressAssets();
	void DressBase();
	void DressEnvironment();
	void DressWall(const FVector& CenterM, const FVector& SizeM, bool bWindows, bool bDoorInMiddle, float GlowOffsetM = 0.f);
	void DressSlab(const FVector& CenterM, const FVector& SizeM);
	void DressBarbedWire(const FVector& CenterM, const FVector& SizeM);
	void DressWireFence(const FVector& CenterM, const FVector& SizeM);
	UInstancedStaticMeshComponent* GetWireNetInstances(const TCHAR* KeyName, bool bShadows);
	void AddInstance(UStaticMesh* Mesh, const FTransform& LocalCm, bool bCollide = false, UMaterialInterface* Override = nullptr);
	class UPointLightComponent* AddAreaLight(const FVector& PosM, const FLinearColor& Color, float Candelas, float RadiusCm, bool bShadows, bool bCountsForStealth);
	void AddWallLamp(const FVector& PosM, float OutwardYawDeg);
	void AddPoleLamp(const FVector& PosM, float YawDeg);

	FRandomStream WindowRand;
	UPROPERTY() TObjectPtr<UMaterialInterface> WindowGlowMat;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GlowWarm;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GlowCool;
	UPROPERTY() TObjectPtr<UStaticMesh> WallLampMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> PoleLampMesh;
	/** Generatorga ulangan barcha bezak chiroqlar (deraza, eshik, ustun). */
	UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> AreaLights;
	/** Shulardan o'yinchini ko'rinadigan qiladiganlari (eshik va ustun chiroqlari). */
	UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> StealthLights;
	/** Yonib turgan derazalar qatlami (generator o'chsa so'nadi). */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> GlowInstances;
	void AddSingleMesh(UStaticMesh* Mesh, const FVector& PosCm, float YawDeg, const FVector& Scale, bool bCollide = false);
	void HideGreybox(UStaticMeshComponent* Comp);
	void FixBrokenMaterials(class UMeshComponent* Comp, UStaticMesh* Mesh) const;

	UPROPERTY() TObjectPtr<UMaterialInterface> BreezeBlockMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> ConcreteMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> SnowFreshMat;
	UPROPERTY() TObjectPtr<UMaterialInterface> SnowTrampledMat;

	TArray<FGreyPiece> GreyPieces;

	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> DressInstances;

	UPROPERTY() TObjectPtr<UStaticMesh> WallFullMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> WallHalfMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> WallWindowMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> WallDoorMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> FloorMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> HangarMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> GuardTowerMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> RadioTowerMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> MobileRadarMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SnowGroundMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SnowBankMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> RockySnowMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> LedgeRockMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> BoulderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> BarbedWireMesh;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> SpruceMeshes;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> SmallSpruceMeshes;

	TArray<FBurgutMapRect> MapRects;

	UPROPERTY()
	TArray<TObjectPtr<USpotLightComponent>> Projectors;

	TArray<float> ProjectorBaseYaw;
	TArray<bool> ProjectorSweeps;
	float SweepTime = 0.f;
	bool bGeneratorOn = true;

	// Kuzatuv kameralari
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Cameras;
	TArray<float> CameraBaseYaw;
	float CameraDetect = 0.f;
	float CameraSweepTime = 0.f;
	TWeakObjectPtr<ABurgutGuard> CameraOperator;

	// Ratsiya tekshiruvi (har 2 daqiqada)
	float RadioTimer = 0.f;
	TArray<TWeakObjectPtr<ABurgutGuard>> ReportedDead;

	// Boshlang'ich soqchilar (saqlash uchun tartib raqami muhim)
	TArray<TWeakObjectPtr<ABurgutGuard>> SpawnedGuards;
	bool bSpawningInitialGuards = false;
	bool bRestoreChecked = false;

	// Missiya oqimi
	bool bWasAlarm = false;
	/** Baza begona agent borligini aniq biladi (soqchi ko'rib ratsiyada xabar berdi yoki kamera qayd etdi). Shundan keyingina kodlar o'chiriladi. */
	bool bIntruderReported = false;
	float WipeTimer = -1.f;
	float SirenTimer = 0.f;

	// Trevogada kazarmadan qo'shimcha kuch
	bool bReinforcementsSent = false;
	float AlarmTimer = -1.f;

	// Smena almashinuvi: har ~2.5 daqiqada bitta patrul kazarmaga kirib 45 s dam oladi
	float ShiftTimer = 150.f;
	int32 ShiftCursor = 0;

	bool bHasCodes = false;
	bool bMissionComplete = false;

	// Server paroli (kazarmadagi stolda); parolsiz terminal kodlarni bermaydi
	bool bHasPassword = false;
	float PasswordNagTimer = 0.f;

	// Kodlarni yuklash (40 s) va evakuatsiya (60 s)
	float UploadProgress = 0.f;
	int32 LastShotsFired = -1;
	bool bEvacCalled = false;
	float EvacTimer = -1.f;
};
