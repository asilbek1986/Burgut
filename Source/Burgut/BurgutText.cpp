#include "BurgutText.h"

#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	int32 CurrentLanguage = 0;
	bool bLoaded = false;
	TMap<FString, TArray<FString>> Table;   // o'zbekcha -> [uz, ru, en]

	/** Bitta CSV qatorini ustunlarga ajratadi ("..." ichidagi vergul va "" qo'shtirnoq bilan). */
	TArray<FString> ParseCsvLine(const FString& Line)
	{
		TArray<FString> Out;
		FString Cell;
		bool bQuoted = false;
		for (int32 i = 0; i < Line.Len(); ++i)
		{
			const TCHAR C = Line[i];
			if (bQuoted)
			{
				if (C == TEXT('"'))
				{
					if (i + 1 < Line.Len() && Line[i + 1] == TEXT('"'))
					{
						Cell.AppendChar(TEXT('"'));
						++i;
					}
					else
					{
						bQuoted = false;
					}
				}
				else
				{
					Cell.AppendChar(C);
				}
			}
			else if (C == TEXT('"'))
			{
				bQuoted = true;
			}
			else if (C == TEXT(',') || C == TEXT(';'))
			{
				Out.Add(Cell);
				Cell.Reset();
			}
			else
			{
				Cell.AppendChar(C);
			}
		}
		Out.Add(Cell);
		return Out;
	}

	void EnsureLoaded()
	{
		if (bLoaded)
		{
			return;
		}
		bLoaded = true;
		Table.Reset();

		const FString Path = FPaths::ProjectContentDir() / TEXT("Text/BurgutStrings.csv");
		TArray<FString> Lines;
		if (!FFileHelper::LoadFileToStringArray(Lines, *Path))
		{
			UE_LOG(LogTemp, Warning, TEXT("BurgutText: %s topilmadi - faqat o'zbekcha matn"), *Path);
			return;
		}
		for (int32 i = 1; i < Lines.Num(); ++i)   // 1-qator - sarlavha
		{
			if (Lines[i].TrimStartAndEnd().IsEmpty())
			{
				continue;
			}
			TArray<FString> Cells = ParseCsvLine(Lines[i]);
			if (Cells.Num() >= 1 && !Cells[0].IsEmpty())
			{
				Cells.SetNum(3);
				Table.Add(Cells[0], Cells);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("BurgutText: %d ta matn yuklandi"), Table.Num());
	}
}

int32 BurgutText::GetLanguage()
{
	return CurrentLanguage;
}

void BurgutText::SetLanguage(int32 Language)
{
	CurrentLanguage = FMath::Clamp(Language, 0, 2);
}

FString BurgutText::GetLanguageName(int32 Language)
{
	switch (Language)
	{
	case 1:  return TEXT("Русский");
	case 2:  return TEXT("English");
	default: return TEXT("O'zbekcha");
	}
}

int32 BurgutText::DetectSystemLanguage()
{
	const FString Lang = FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName();
	if (Lang == TEXT("ru"))
	{
		return 1;
	}
	if (Lang == TEXT("uz"))
	{
		return 0;
	}
	return 2;
}

void BurgutText::Reload()
{
	bLoaded = false;
	EnsureLoaded();
}

FString BurgutText::Tr(const TCHAR* Uz)
{
	if (!Uz)
	{
		return FString();
	}
	if (CurrentLanguage == 0)
	{
		return FString(Uz);
	}
	EnsureLoaded();
	if (const TArray<FString>* Row = Table.Find(FString(Uz)))
	{
		const FString& Translated = (*Row)[CurrentLanguage];
		if (!Translated.IsEmpty())
		{
			return Translated;
		}
	}
	return FString(Uz);
}

FString BurgutText::Fmt(const TCHAR* UzFormat, std::initializer_list<FStringFormatArg> Args)
{
	const FString Format = Tr(UzFormat);
	const FStringFormatArg* ArgIt = Args.begin();
	FString Out;
	Out.Reserve(Format.Len() + 16);

	for (int32 i = 0; i < Format.Len(); ++i)
	{
		const TCHAR C = Format[i];
		if (C != TEXT('%') || i + 1 >= Format.Len())
		{
			Out.AppendChar(C);
			continue;
		}
		if (Format[i + 1] == TEXT('%'))
		{
			Out.AppendChar(TEXT('%'));
			++i;
			continue;
		}

		// %[0][width][.precision](d|i|s|f)
		int32 j = i + 1;
		bool bZeroPad = false;
		int32 Width = 0;
		int32 Precision = -1;
		if (j < Format.Len() && Format[j] == TEXT('0'))
		{
			bZeroPad = true;
			++j;
		}
		while (j < Format.Len() && FChar::IsDigit(Format[j]))
		{
			Width = Width * 10 + (Format[j] - TEXT('0'));
			++j;
		}
		if (j < Format.Len() && Format[j] == TEXT('.'))
		{
			++j;
			Precision = 0;
			while (j < Format.Len() && FChar::IsDigit(Format[j]))
			{
				Precision = Precision * 10 + (Format[j] - TEXT('0'));
				++j;
			}
		}
		if (j >= Format.Len() || ArgIt == Args.end())
		{
			Out.AppendChar(C);
			continue;
		}

		FString Piece;
		const FStringFormatArg& Arg = *ArgIt++;
		switch (Arg.Type)
		{
		case FStringFormatArg::Int:      Piece = FString::Printf(TEXT("%lld"), Arg.IntValue); break;
		case FStringFormatArg::UInt:     Piece = FString::Printf(TEXT("%llu"), Arg.UIntValue); break;
		case FStringFormatArg::Double:   Piece = FString::Printf(TEXT("%.*f"), Precision >= 0 ? Precision : 2, Arg.DoubleValue); break;
		case FStringFormatArg::String:   Piece = Arg.StringValue; break;
		case FStringFormatArg::StringLiteralANSI: Piece = FString(Arg.StringLiteralANSIValue); break;
		case FStringFormatArg::StringLiteralWIDE: Piece = FString(Arg.StringLiteralWIDEValue); break;
		default: break;
		}
		while (Piece.Len() < Width)
		{
			Piece.InsertAt(0, bZeroPad ? TEXT('0') : TEXT(' '));
		}
		Out += Piece;
		i = j;   // tip harfini ham o'tkazib yuboramiz
	}
	return Out;
}
