// Burgut - 1-missiya: Norvegiya radar bazasining greybox maketi (oddiy kublardan).
// Tarkibi: yer, start tepaligi, sim to'siq (darvoza + yashirin teshik), qo'riqchi minoralari,
// radar minorasi, kazarma, garaj, yuk mashinasi, bosh bino ichida server xonasi, vertolyot maydonchasi.
// Missiya: server xonasiga kirib kodlarni olish, keyin vertolyot maydonchasiga yetish.
//
// O'lchamlar metrda yozilgan (1 m = 100 Unreal birligi). Shimol = +X.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BurgutGreybox.generated.h"

class ABurgutCharacter;
class ABurgutGuard;
struct FBurgutCheckpoint;
class UStaticMesh;
class UStaticMeshComponent;
class USpotLightComponent;
class UMaterialInterface;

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

	/** Dunyo nuqtasini bazaning mahalliy metr koordinatasiga aylantiradi. */
	FVector ToLocalMeters(const FVector& WorldPos) const;

	bool HasCodes() const { return bHasCodes; }
	bool IsMissionComplete() const { return bMissionComplete; }

	static FVector2D GetTerminalPosM() { return FVector2D(22.f, -10.f); }
	static FVector2D GetGeneratorPosM() { return FVector2D(-22.f, -31.f); }

	/** Nuqta yoritilganmi: projektor nuri yoki soqchi fonari ostida, to'siqsiz. Kunduzi doim true. */
	bool IsPointLit(const FVector& WorldPos, const AActor* IgnoreActor) const;

	/** Qor bo'ronida shamol qadam tovushini bosadi. */
	float GetNoiseMultiplier() const { return bSnowStorm ? 0.7f : 1.f; }

	bool IsNight() const { return bNight; }

	/** Saqlash: baza holatini yozib oladi / tiklaydi. */
	void CaptureCheckpoint(FBurgutCheckpoint& OutCheckpoint) const;
	void ApplyCheckpoint(const FBurgutCheckpoint& Checkpoint);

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
	static FVector2D GetHelipadPosM() { return FVector2D(55.f, -20.f); }

	/** O'yin boshlanganda soqchilarni joylashtirish. */
	UPROPERTY(EditAnywhere, Category = "Burgut")
	bool bSpawnGuards = true;

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* AddBox(const TCHAR* Name, const FVector& CenterM, const FVector& SizeM, float YawDeg = 0.f, const TCHAR* MapLabel = nullptr);
	void AddMapLabel(const TCHAR* Label, const FVector2D& PosM);
	void AddLight(const TCHAR* Name, const FVector& PosM, float Candelas);
	void AddProjector(const TCHAR* Name, const FVector& PosM, float YawDeg, float PitchDeg, bool bSweep);
	void ApplyEnvironment();
	void SetGeneratorOn(bool bOn, bool bNotifyGuards = true);
	bool IsHeroNear(const ABurgutCharacter* Hero, const FVector2D& PosM, float RadiusM) const;
	ABurgutGuard* SpawnGuard(const TArray<FVector>& PointsM);
	ABurgutGuard* SpawnPostGuard(const FVector& PosM, float ScanYawDeg, float ScanHalfAngleDeg, float SightRangeM, float DarkSightRangeM);
	void AddCamera(const TCHAR* Name, const FVector& PosM, float YawDeg, float PitchDeg);

	void UpdateCameras(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateRadioCheck(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateReinforcements(float DeltaSeconds, ABurgutCharacter* Hero);
	void UpdateMissionFlow(float DeltaSeconds, ABurgutCharacter* Hero);
	void FailMission(ABurgutCharacter* Hero, const FString& Reason);

	/** Mahalliy metr koordinatasini dunyo koordinatasiga (sm) aylantiradi. */
	FVector ToWorld(const FVector& PosM) const;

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
	float WipeTimer = -1.f;
	float SirenTimer = 0.f;

	// Trevogada kazarmadan qo'shimcha kuch
	bool bReinforcementsSent = false;
	float AlarmTimer = -1.f;

	bool bHasCodes = false;
	bool bMissionComplete = false;
};
