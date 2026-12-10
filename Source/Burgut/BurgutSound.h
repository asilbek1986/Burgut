// Burgut - o'yin ovozlari. Avval loyihadagi haqiqiy ovoz fayli (Fab to'plamlari: FreeWeaponSFX va b.) qidiriladi,
// topilmasa (masalan, to'plam yuklanmagan kompyuterda) ovoz kod orqali sintez qilinadi (shovqin + to'lqin).

#pragma once

#include "CoreMinimal.h"

enum class EBurgutSfx : uint8
{
	RifleShot,
	PistolShot,
	DryFire,
	Reload,
	Knife,
	Footstep,
	Explosion,
	Alarm,
	Hurt,
	DroneHum,
	Count
};

struct BURGUT_API FBurgutSound
{
	/**
	 * Ovozni ijro etadi.
	 * @param b2D  true - qahramonning o'z ovozi (quloqqa to'g'ridan-to'g'ri), false - dunyodagi nuqtadan.
	 */
	static void Play(const UObject* WorldContext, EBurgutSfx Sfx, const FVector& Location, float Volume = 1.f, bool b2D = false);

private:
	/** Haqiqiy fayl bilan chaladi; fayl bo'lmasa false. */
	static bool PlayAsset(const UObject* WorldContext, EBurgutSfx Sfx, const FVector& Location, float Volume, bool b2D);
	static const TArray<uint8>& GetSamples(EBurgutSfx Sfx);
	static void Generate(EBurgutSfx Sfx, TArray<uint8>& OutBytes);
};
