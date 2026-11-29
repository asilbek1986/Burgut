// Burgut - o'yin matnlari uch tilda: o'zbek, rus, ingliz.
// Kalit - o'zbekcha matnning o'zi. Tarjimalar Content/Text/BurgutStrings.csv da (Excel'da ochsa bo'ladi).
// Tarjima topilmasa, o'zbekcha matn chiqadi.

#pragma once

#include "CoreMinimal.h"

namespace BurgutText
{
	/** 0 - o'zbek, 1 - rus, 2 - ingliz. */
	BURGUT_API int32 GetLanguage();
	BURGUT_API void SetLanguage(int32 Language);
	BURGUT_API FString GetLanguageName(int32 Language);

	/** Tizim tiliga qarab boshlang'ich til: rus -> 1, o'zbek -> 0, qolgan hammasi -> 2. */
	BURGUT_API int32 DetectSystemLanguage();

	/** Oddiy matn tarjimasi. */
	BURGUT_API FString Tr(const TCHAR* Uz);

	/** printf uslubidagi matn tarjimasi (%d, %02d, %s, %.1f, %%), argumentlar tartib bilan. */
	BURGUT_API FString Fmt(const TCHAR* UzFormat, std::initializer_list<FStringFormatArg> Args);

	/** CSV faylni qayta o'qish (tarjimalar o'zgartirilganda). */
	BURGUT_API void Reload();
}

#define BT(Text) BurgutText::Tr(Text)
#define BTF(Format, ...) BurgutText::Fmt(Format, { __VA_ARGS__ })
