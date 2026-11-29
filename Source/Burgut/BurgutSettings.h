// Burgut - o'yinchi sozlamalari: sichqoncha sezgirligi, ovoz balandligi, teskari Y, qiyinlik.
// GameUserSettings.ini faylida saqlanadi, o'yin qayta ochilganda ham eslab qolinadi.

#pragma once

#include "CoreMinimal.h"

struct BURGUT_API FBurgutSettings
{
	/** Sichqoncha sezgirligi ko'paytuvchisi (0.2 .. 3.0). */
	static float MouseSensitivity;

	/** Umumiy ovoz balandligi (0 .. 1). */
	static float Volume;

	/** Sichqoncha Y o'qi teskari. */
	static bool bInvertY;

	/** 0 - Oson, 1 - O'rta, 2 - Qiyin. */
	static int32 Difficulty;

	/** O'yin tili: 0 - o'zbek, 1 - rus, 2 - ingliz. Birinchi ishga tushishda tizim tilidan aniqlanadi. */
	static int32 Language;

	static void Load();
	static void Save();

	static FString GetDifficultyName();

	/** Qiyinlikka qarab soqchilar ko'rish masofasi ko'paytuvchisi. */
	static float GuardSightMultiplier();

	/** Qiyinlikka qarab soqchilar o'qi zarari ko'paytuvchisi. */
	static float GuardDamageMultiplier();

private:
	static bool bLoaded;
};
