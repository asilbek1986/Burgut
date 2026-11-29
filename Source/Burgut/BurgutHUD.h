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

	/** Ekran o'rtasida qatorlar (sarlavha katta). */
	void DrawCenteredLines(const TArray<FString>& Lines, float StartY, float Scale, const FLinearColor& Color);
};
