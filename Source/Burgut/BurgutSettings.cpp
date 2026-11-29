#include "BurgutSettings.h"
#include "BurgutText.h"

#include "Misc/ConfigCacheIni.h"

float FBurgutSettings::MouseSensitivity = 1.f;
float FBurgutSettings::Volume = 0.8f;
bool FBurgutSettings::bInvertY = false;
int32 FBurgutSettings::Difficulty = 1;
int32 FBurgutSettings::Language = -1;
bool FBurgutSettings::bLoaded = false;

static const TCHAR* BurgutSettingsSection = TEXT("/Script/Burgut.PlayerSettings");

void FBurgutSettings::Load()
{
	if (bLoaded || !GConfig)
	{
		return;
	}
	bLoaded = true;

	GConfig->GetFloat(BurgutSettingsSection, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
	GConfig->GetFloat(BurgutSettingsSection, TEXT("Volume"), Volume, GGameUserSettingsIni);
	GConfig->GetBool(BurgutSettingsSection, TEXT("InvertY"), bInvertY, GGameUserSettingsIni);
	GConfig->GetInt(BurgutSettingsSection, TEXT("Difficulty"), Difficulty, GGameUserSettingsIni);
	GConfig->GetInt(BurgutSettingsSection, TEXT("Language"), Language, GGameUserSettingsIni);
	if (Language < 0 || Language > 2)
	{
		Language = BurgutText::DetectSystemLanguage();
	}
	BurgutText::SetLanguage(Language);

	MouseSensitivity = FMath::Clamp(MouseSensitivity, 0.2f, 3.f);
	Volume = FMath::Clamp(Volume, 0.f, 1.f);
	Difficulty = FMath::Clamp(Difficulty, 0, 2);
}

void FBurgutSettings::Save()
{
	if (!GConfig)
	{
		return;
	}
	GConfig->SetFloat(BurgutSettingsSection, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
	GConfig->SetFloat(BurgutSettingsSection, TEXT("Volume"), Volume, GGameUserSettingsIni);
	GConfig->SetBool(BurgutSettingsSection, TEXT("InvertY"), bInvertY, GGameUserSettingsIni);
	GConfig->SetInt(BurgutSettingsSection, TEXT("Difficulty"), Difficulty, GGameUserSettingsIni);
	GConfig->SetInt(BurgutSettingsSection, TEXT("Language"), Language, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

FString FBurgutSettings::GetDifficultyName()
{
	switch (Difficulty)
	{
	case 0:  return BT(TEXT("Oson"));
	case 2:  return BT(TEXT("Qiyin"));
	default: return BT(TEXT("O'rta"));
	}
}

float FBurgutSettings::GuardSightMultiplier()
{
	switch (Difficulty)
	{
	case 0:  return 0.75f;
	case 2:  return 1.2f;
	default: return 1.f;
	}
}

float FBurgutSettings::GuardDamageMultiplier()
{
	switch (Difficulty)
	{
	case 0:  return 0.6f;
	case 2:  return 1.4f;
	default: return 1.f;
	}
}
