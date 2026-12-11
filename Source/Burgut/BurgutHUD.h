// Burgut - vaqtinchalik ekran interfeysi: nishon nuqtasi, o'q-dori, sog'liq,
// holat xabarlari va soqchilar shubhasi ko'rsatkichi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BurgutHUD.generated.h"

UCLASS()
class BURGUT_API ABurgutHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** M tugmasi: bazaning tepadan ko'rinishi, o'yinchi va maqsadlar. Dushmanlar ko'rsatilmaydi. */
	void DrawTacticalMap(class ABurgutCharacter* Hero);

	/** Brifing, o'lim/muvaffaqiyatsizlik va yakun ekranlari. Biror ekran chizilsa true. */
	bool DrawMissionScreens(class ABurgutCharacter* Hero);

	/** Dron belgilagan soqchilar ustida belgi va masofa. */
	void DrawTaggedGuards(class ABurgutCharacter* Hero);

	/** Dron kamerasi interfeysi: batareya, signal, balandlik. */
	void DrawDroneOverlay(class ABurgutCharacter* Hero);

	/** Sun'iy yo'ldosh surati: bazani tepadan ortografik kamera bilan bir marta suratga oladi (joy/masshtab o'zgarsa qayta). */
	class UTexture* GetSatelliteImage(const class ABurgutGreybox* Base, const FVector2D& CenterM, float HalfExtentM);

	/** Dron belgilagan soqchilarning izi (mahalliy metr, har soniyada bir nuqta). */
	void UpdateGuardTrails();
	/** Sun'iy yo'ldosh baza ustidami (true) va holat tugashiga necha soniya qoldi. */
	bool GetSatellitePass(float& OutSecondsLeft) const;
	TMap<TWeakObjectPtr<class ABurgutGuard>, TArray<FVector2D>> GuardTrails;
	double LastTrailTime = -100.0;

	UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> SatCapture;
	UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> SatTarget;
	FVector2D SatCenterM = FVector2D::ZeroVector;
	float SatHalfM = -1.f;
	double SatTime = -100.0;

	/** Ekran o'rtasida qatorlar (sarlavha katta). */
	void DrawCenteredLines(const TArray<FString>& Lines, float StartY, float Scale, const FLinearColor& Color);
};
