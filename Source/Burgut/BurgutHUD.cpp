#include "BurgutHUD.h"
#include "BurgutTeamSubsystem.h"
#include "BurgutText.h"

#include "AmmoComponent.h"
#include "BurgutCharacter.h"
#include "BurgutDrone.h"
#include "BurgutGreybox.h"
#include "BurgutGuard.h"
#include "BurgutMissionState.h"
#include "BurgutRadar.h"
#include "Engine/Canvas.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"

void ABurgutHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float CX = W * 0.5f;
	const float CY = H * 0.5f;

	ABurgutCharacter* Hero = Cast<ABurgutCharacter>(GetOwningPawn());

	// To'liq ekranli holatlar (brifing, o'lim, yakun) - qolgan interfeys chizilmaydi.
	if (DrawMissionScreens(Hero))
	{
		return;
	}

	// Nishon "+" (yugurganda, xarita ochiq bo'lsa yoki qurol almashtirilayotganda yo'qoladi).
	if (Hero && !Hero->IsDead() && !Hero->IsSprinting() && !Hero->IsMapOpen() && !Hero->IsSwitchingWeapon() && !Hero->IsUsingBinoculars() && !Hero->IsDroneActive())
	{
		// "+" ko'rinishidagi nishon: o'rtasi ochiq (nishonni yopmaydi), qorda ham ko'rinishi uchun to'q chegara bilan.
		const float Gap = 4.f, Len = 8.f, T = 2.f;
		auto Plus = [&](const FLinearColor& C, float Pad)
		{
			DrawRect(C, CX - T * 0.5f - Pad, CY - Gap - Len - Pad, T + Pad * 2.f, Len + Pad * 2.f);   // yuqori
			DrawRect(C, CX - T * 0.5f - Pad, CY + Gap - Pad, T + Pad * 2.f, Len + Pad * 2.f);         // pastki
			DrawRect(C, CX - Gap - Len - Pad, CY - T * 0.5f - Pad, Len + Pad * 2.f, T + Pad * 2.f);   // chap
			DrawRect(C, CX + Gap - Pad, CY - T * 0.5f - Pad, Len + Pad * 2.f, T + Pad * 2.f);         // o'ng
		};
		Plus(FLinearColor(0.f, 0.f, 0.f, 0.5f), 1.f);
		Plus(FLinearColor(1.f, 1.f, 1.f, 0.9f), 0.f);
	}

	if (Hero)
	{
		DrawTaggedGuards(Hero);
		UpdateGuardTrails();
		if (Hero->IsDroneActive())
		{
			DrawDroneOverlay(Hero);
		}
	}

	// --- Durbin: qora chetlar, nishon chiziqlari, masofa ---
	if (Hero && Hero->IsUsingBinoculars())
	{
		const float Radius = H * 0.42f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.92f), 0.f, 0.f, W, CY - Radius);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.92f), 0.f, CY + Radius, W, H - (CY + Radius));
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.92f), 0.f, CY - Radius, CX - Radius * 1.6f, Radius * 2.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.92f), CX + Radius * 1.6f, CY - Radius, W - (CX + Radius * 1.6f), Radius * 2.f);
		const FLinearColor Reticle(0.6f, 1.f, 0.6f, 0.7f);
		DrawLine(CX - 60.f, CY, CX - 10.f, CY, Reticle, 1.5f);
		DrawLine(CX + 10.f, CY, CX + 60.f, CY, Reticle, 1.5f);
		DrawLine(CX, CY - 60.f, CX, CY - 10.f, Reticle, 1.5f);
		DrawLine(CX, CY + 10.f, CX, CY + 60.f, Reticle, 1.5f);
		const float RangeM = Hero->GetBinocularRangeM();
		const FString RangeText = RangeM > 0.f ? BTF(TEXT("Masofa: %d m"), FMath::RoundToInt(RangeM)) : BT(TEXT("Masofa: ---"));
		DrawText(RangeText, Reticle, CX + 20.f, CY + 20.f, nullptr, 1.2f);
		DrawText(BT(TEXT("DURBIN x6   (B - yopish)")), Reticle, CX - Radius * 1.5f, CY - Radius + 10.f, nullptr, 1.1f);
	}

	if (Hero)
	{
		// --- Qurol paneli: o'ng past burchak ---
		const EBurgutWeapon Weapon = Hero->GetCurrentWeapon();
		const float PanelX = W - 380.f;

		if (Hero->IsSwitchingWeapon())
		{
			DrawText(BT(TEXT("Qurol almashtirilmoqda...")), FLinearColor(0.8f, 0.8f, 0.8f), PanelX, H - 175.f, nullptr, 1.2f);
		}
		else
		{
			DrawText(Hero->GetWeaponName(Weapon), FLinearColor(0.9f, 0.9f, 0.9f), PanelX, H - 175.f, nullptr, 1.2f);
		}

		if (UAmmoComponent* Ammo = Hero->GetAmmo())
		{
			const int32 InMag = Ammo->GetAmmoInMagazine();
			const FLinearColor AmmoColor = InMag > 0 ? FLinearColor::White : FLinearColor(1.f, 0.2f, 0.2f);
			DrawText(FString::Printf(TEXT("%d / %d"), InMag, Ammo->GetReserveAmmo()), AmmoColor, PanelX, H - 145.f, nullptr, 2.2f);
			DrawText(BTF(TEXT("Magazinlar: %d"), Ammo->GetSpareMagazineCount()), FLinearColor(0.75f, 0.75f, 0.75f), PanelX, H - 95.f, nullptr, 1.1f);
		}
		else if (Weapon == EBurgutWeapon::Grenade)
		{
			DrawText(FString::Printf(TEXT("x %d"), Hero->GetGrenadeCount()), FLinearColor::White, PanelX, H - 145.f, nullptr, 2.2f);
		}
		else
		{
			DrawText(BT(TEXT("Orqadan - ovozsiz")), FLinearColor(0.75f, 0.75f, 0.75f), PanelX, H - 140.f, nullptr, 1.2f);
		}

		// Uyalar ro'yxati: tanlangani oq, qolganlari kulrang.
		const EBurgutWeapon Slots[4] = { EBurgutWeapon::Rifle, EBurgutWeapon::Pistol, EBurgutWeapon::Knife, EBurgutWeapon::Grenade };
		for (int32 i = 0; i < 4; ++i)
		{
			FString SlotText = FString::Printf(TEXT("%d %s"), i + 1, *Hero->GetWeaponName(Slots[i]));
			if (Slots[i] == EBurgutWeapon::Grenade)
			{
				SlotText += FString::Printf(TEXT(" (%d)"), Hero->GetGrenadeCount());
			}
			const bool bSelected = Slots[i] == Weapon;
			const FLinearColor SlotColor = bSelected ? FLinearColor(1.f, 0.85f, 0.3f) : FLinearColor(0.55f, 0.55f, 0.55f);
			DrawText(SlotText, SlotColor, PanelX + (i % 2) * 140.f, H - 68.f + (i / 2) * 22.f, nullptr, 1.0f);
		}

		// --- Sog'liq va holat: chap past burchak ---
		const float Health = Hero->GetHealth();
		const FLinearColor HealthColor = Health > 50.f ? FLinearColor::White : FLinearColor(1.f, 0.35f, 0.25f);
		DrawText(BTF(TEXT("Sog'liq: %d"), FMath::RoundToInt(Health)), HealthColor, 40.f, H - 110.f, nullptr, 1.6f);

		FString Stance = BT(TEXT("Tik turgan"));
		if (Hero->bIsCrouched)
		{
			Stance = BT(TEXT("Cho'kkan (jim)"));
		}
		else if (Hero->IsSprinting())
		{
			Stance = BT(TEXT("Yugurmoqda (shovqinli)"));
		}
		DrawText(Stance, FLinearColor(0.75f, 0.75f, 0.75f), 40.f, H - 70.f, nullptr, 1.2f);

		// Yorug'lik ko'rsatkichi: qorong'ida soqchilar faqat yaqindan ko'radi.
		if (Hero->IsLit())
		{
			DrawText(BT(TEXT("YORUG'DA - ko'rinyapsiz!")), FLinearColor(1.f, 0.3f, 0.2f), 40.f, H - 150.f, nullptr, 1.2f);
		}
		else
		{
			DrawText(BT(TEXT("Qorong'ida - yashirin")), FLinearColor(0.4f, 0.8f, 0.5f), 40.f, H - 150.f, nullptr, 1.2f);
		}

		// Jarohatlar va tibbiy jihozlar.
		float LineY = H - 185.f;
		if (Hero->IsBleeding())
		{
			DrawText(BT(TEXT("Qon ketyapti! (H - bint)")), FLinearColor(1.f, 0.15f, 0.15f), 40.f, LineY, nullptr, 1.1f);
			LineY -= 24.f;
		}
		if (Hero->HasLegWound())
		{
			DrawText(BT(TEXT("Oyoq yarador - oqsoqlanyapsiz")), FLinearColor(1.f, 0.5f, 0.3f), 40.f, LineY, nullptr, 1.0f);
			LineY -= 22.f;
		}
		if (Hero->HasArmWound())
		{
			DrawText(BT(TEXT("Qo'l yarador - nishon titraydi")), FLinearColor(1.f, 0.5f, 0.3f), 40.f, LineY, nullptr, 1.0f);
			LineY -= 22.f;
		}
		DrawText(BTF(TEXT("Bint: %d (H)   Aptechka: %d (J)"), Hero->GetBandageCount(), Hero->GetMedkitCount()), FLinearColor(0.7f, 0.7f, 0.7f), 40.f, LineY, nullptr, 1.0f);
		if (const UBurgutMissionState* Mission = UBurgutMissionState::Get(this))
		{
			DrawText(BTF(TEXT("Saqlash: F5 (qoldi %d)"), Mission->GetSavesLeft()), FLinearColor(0.6f, 0.6f, 0.6f), 40.f, LineY - 22.f, nullptr, 1.0f);
		}

		// Trevogadan keyin kodlar o'chirilguncha qolgan vaqt.
		TActorIterator<ABurgutGreybox> WipeBase(GetWorld());
		if (WipeBase)
		{
			const float WipeLeft = WipeBase->GetWipeTimeLeft();
			if (WipeLeft > 0.f)
			{
				const FString WipeText = BTF(TEXT("Kodlar o'chirilishiga: %d soniya"), FMath::CeilToInt(WipeLeft));
				float WW = 0.f;
				float WH = 0.f;
				GetTextSize(WipeText, WW, WH, nullptr, 1.5f);
				DrawText(WipeText, FLinearColor(1.f, 0.3f, 0.2f), CX - WW * 0.5f, 130.f, nullptr, 1.5f);
			}

			// Kodlarni yuklash chizig'i (terminalda E bosib turilganda).
			const float Upload = WipeBase->GetUploadProgress();
			if (Upload > 0.f && !WipeBase->HasCodes())
			{
				const float BarW = 320.f;
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), CX - BarW * 0.5f, CY + 130.f, BarW, 10.f);
				DrawRect(FLinearColor(0.25f, 0.75f, 1.f, 0.95f), CX - BarW * 0.5f, CY + 130.f, BarW * Upload, 10.f);
				const FString UpText = BTF(TEXT("Kodlar yuklanmoqda: %d%%"), FMath::FloorToInt(Upload * 100.f));
				float UW = 0.f;
				float UH = 0.f;
				GetTextSize(UpText, UW, UH, nullptr, 1.1f);
				DrawText(UpText, FLinearColor(0.6f, 0.85f, 1.f), CX - UW * 0.5f, CY + 145.f, nullptr, 1.1f);
			}

			// Radarni o'chirish chizig'i (panelda E bosib turilganda).
			const float RadarProg = WipeBase->GetRadarProgress();
			if (RadarProg > 0.f)
			{
				const float BarW = 320.f;
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), CX - BarW * 0.5f, CY + 130.f, BarW, 10.f);
				DrawRect(FLinearColor(1.f, 0.55f, 0.15f, 0.95f), CX - BarW * 0.5f, CY + 130.f, BarW * RadarProg, 10.f);
				const FString RText = BTF(TEXT("Radar o'chirilmoqda: %d%%"), FMath::FloorToInt(RadarProg * 100.f));
				float RW = 0.f;
				float RH = 0.f;
				GetTextSize(RText, RW, RH, nullptr, 1.1f);
				DrawText(RText, FLinearColor(1.f, 0.75f, 0.45f), CX - RW * 0.5f, CY + 145.f, nullptr, 1.1f);
			}

			// Vertolyot kelishiga qolgan vaqt.
			const float EvacLeft = WipeBase->GetEvacTimeLeft();
			if (EvacLeft > 0.f)
			{
				const FString EvacText = BTF(TEXT("Vertolyot kelishiga: %d soniya"), FMath::CeilToInt(EvacLeft));
				float EW = 0.f;
				float EH = 0.f;
				GetTextSize(EvacText, EW, EH, nullptr, 1.5f);
				DrawText(EvacText, FLinearColor(0.5f, 0.85f, 1.f), CX - EW * 0.5f, 160.f, nullptr, 1.5f);
			}

			// Evakuatsiya nuqtasi belgisi: kodlar olingach ekranda (yoki ekran chetida) ko'rinadi.
			if (WipeBase->HasCodes() && !WipeBase->IsMissionComplete() && !Hero->IsMapOpen() && !Hero->IsDroneActive()
				&& !Hero->IsUsingBinoculars() && PlayerOwner && PlayerOwner->PlayerCameraManager)
			{
				// Radar hali ishlayotgan bo'lsa - avval radarga, keyin evakuatsiyaga.
				const ABurgutRadar* WayRadar = WipeBase->IsRadarDisabled() ? nullptr : WipeBase->GetRadar();
				const FVector Target = WayRadar ? WayRadar->GetPanelWorldLocation() + FVector(0.f, 0.f, 250.f)
					: WipeBase->GetEvacWorldLocation() + FVector(0.f, 0.f, 250.f);
				const FVector CamLoc = PlayerOwner->PlayerCameraManager->GetCameraLocation();
				const FVector CamFwd = PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector();
				const bool bInFront = FVector::DotProduct(Target - CamLoc, CamFwd) > 0.f;
				const FVector S = Project(Target, false);
				const float Margin = 40.f;
				FVector2D P(S.X, S.Y);
				if (!bInFront || S.X < Margin || S.X > W - Margin || S.Y < Margin || S.Y > H - Margin)
				{
					// Ekrandan tashqarida: ekran chetiga, yo'nalish bo'yicha.
					FVector2D Dir(S.X - CX, S.Y - CY);
					if (!bInFront)
					{
						Dir = -Dir;
					}
					if (Dir.IsNearlyZero())
					{
						Dir = FVector2D(0.f, 1.f);
					}
					Dir.Normalize();
					const float KX = (CX - Margin) / FMath::Max(FMath::Abs(Dir.X), 0.001f);
					const float KY = (CY - Margin) / FMath::Max(FMath::Abs(Dir.Y), 0.001f);
					P = FVector2D(CX, CY) + Dir * FMath::Min(KX, KY);
				}
				const FLinearColor Mark(1.f, 0.75f, 0.2f, 0.9f);
				const float R = 9.f;
				DrawLine(P.X, P.Y - R, P.X + R, P.Y, Mark, 2.f);
				DrawLine(P.X + R, P.Y, P.X, P.Y + R, Mark, 2.f);
				DrawLine(P.X, P.Y + R, P.X - R, P.Y, Mark, 2.f);
				DrawLine(P.X - R, P.Y, P.X, P.Y - R, Mark, 2.f);
				const int32 WayDistM = FMath::RoundToInt(FVector::Dist2D(Hero->GetActorLocation(), Target) / 100.f);
				const FString MarkText = WayRadar ? BTF(TEXT("Radar: %d m"), WayDistM) : BTF(TEXT("Evakuatsiya: %d m"), WayDistM);
				float MW = 0.f;
				float MH = 0.f;
				GetTextSize(MarkText, MW, MH, nullptr, 0.9f);
				DrawText(MarkText, Mark, FMath::Clamp(P.X - MW * 0.5f, 6.f, W - MW - 6.f), FMath::Clamp(P.Y + R + 4.f, 6.f, H - MH - 6.f), nullptr, 0.9f);
			}
		}

		// Davolanish jarayoni.
		if (Hero->IsHealing())
		{
			const float BarW = 240.f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), CX - BarW * 0.5f, CY + 40.f, BarW, 8.f);
			DrawRect(FLinearColor(0.3f, 0.9f, 0.4f, 0.9f), CX - BarW * 0.5f, CY + 40.f, BarW * Hero->GetHealProgress(), 8.f);
		}

		// --- Holat xabari va harakat maslahati: nishon ostida ---
		if (Hero->HasStatus())
		{
			const FString& Status = Hero->GetStatusText();
			float TextW = 0.f;
			float TextH = 0.f;
			GetTextSize(Status, TextW, TextH, nullptr, 1.4f);
			DrawText(Status, FLinearColor(1.f, 0.9f, 0.5f), CX - TextW * 0.5f, CY + 60.f, nullptr, 1.4f);
		}

		if (!Hero->IsMapOpen())
		{
			const FString Prompt = Hero->GetInteractPrompt();
			if (!Prompt.IsEmpty())
			{
				float PW = 0.f;
				float PH = 0.f;
				GetTextSize(Prompt, PW, PH, nullptr, 1.3f);
				DrawText(Prompt, FLinearColor::White, CX - PW * 0.5f, CY + 100.f, nullptr, 1.3f);
			}
		}

		if (Hero->IsMapOpen())
		{
			DrawTacticalMap(Hero);
		}
		else if (!Hero->IsDead() && !Hero->IsDroneActive())
		{
			// Sun'iy yo'ldosh baza ustida bo'lsa - eslatma: xaritani ochib soqchilarni ko'rish mumkin.
			float SatLeft = 0.f;
			if (GetSatellitePass(SatLeft))
			{
				const FString T = FString::Printf(TEXT("%s: %d s"), *BT(TEXT("[M] Sun'iy yo'ldosh ustida")), FMath::CeilToInt(SatLeft));
				float TW = 0.f, TH = 0.f;
				GetTextSize(T, TW, TH, nullptr, 1.0f);
				DrawText(T, FLinearColor(0.f, 0.f, 0.f, 0.8f), Canvas->ClipX - TW - 39.f, 41.f, nullptr, 1.0f);
				DrawText(T, FLinearColor(0.4f, 1.f, 0.5f), Canvas->ClipX - TW - 40.f, 40.f, nullptr, 1.0f);
			}
		}
	}

	// --- Soqchilar holati: eng yuqori shubha yoki trevoga ---
	float MaxSuspicion = 0.f;
	bool bAlert = false;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ABurgutGuard> It(World); It; ++It)
		{
			const ABurgutGuard* Guard = *It;
			if (Guard->GetGuardState() == EBurgutGuardState::Dead)
			{
				continue;
			}
			if (Guard->GetGuardState() == EBurgutGuardState::Alert)
			{
				bAlert = true;
			}
			MaxSuspicion = FMath::Max(MaxSuspicion, Guard->GetSuspicion());
		}
	}

	// Kuzatuv kamerasi ko'rayotgan bo'lsa - qizil chiziq.
	if (Hero && Hero->GetCameraDetect() > 0.01f && !bAlert)
	{
		const float BarW = 260.f;
		const float BarX = CX - BarW * 0.5f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), BarX, 100.f, BarW, 10.f);
		DrawRect(FLinearColor(1.f, 0.2f, 0.15f, 0.9f), BarX, 100.f, BarW * Hero->GetCameraDetect(), 10.f);
		DrawText(BT(TEXT("KAMERA sizni ko'ryapti!")), FLinearColor(1.f, 0.35f, 0.3f), BarX, 74.f, nullptr, 1.1f);
	}

	if (bAlert)
	{
		const FString Text = BT(TEXT("TREVOGA! Sizni topishdi"));
		float TextW = 0.f;
		float TextH = 0.f;
		GetTextSize(Text, TextW, TextH, nullptr, 1.8f);
		DrawText(Text, FLinearColor(1.f, 0.15f, 0.15f), CX - TextW * 0.5f, 50.f, nullptr, 1.8f);
	}
	else if (MaxSuspicion > 0.02f)
	{
		const float BarW = 260.f;
		const float BarX = CX - BarW * 0.5f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), BarX, 60.f, BarW, 10.f);
		DrawRect(FLinearColor(1.f, 0.8f, 0.1f, 0.9f), BarX, 60.f, BarW * MaxSuspicion, 10.f);
		DrawText(BT(TEXT("Shubha")), FLinearColor(1.f, 0.85f, 0.3f), BarX, 34.f, nullptr, 1.1f);
	}

	// Sinov rejimi yozuvi eng oxirida chiziladi - boshqa panellar ustidan ko'rinsin.
	if (UBurgutTeamSubsystem::bTestIgnoreHeroes)
	{
		const FString Text = BT(TEXT("SINOV REJIMI (F9): dushmanlar ko'rmaydi"));
		float TextW = 0.f, TextH = 0.f;
		GetTextSize(Text, TextW, TextH, nullptr, 1.2f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 30.f, 90.f, TextW + 20.f, TextH + 8.f);
		DrawText(Text, FLinearColor(1.f, 0.3f, 0.25f), 40.f, 94.f, nullptr, 1.2f);
	}
}

UTexture* ABurgutHUD::GetSatelliteImage(const ABurgutGreybox* Base, const FVector2D& CenterM, float HalfExtentM)
{
	// Joy yoki masshtab sezilarli o'zgarmagan bo'lsa - eski surat (har kadr suratga olish qimmat).
	// Kun/tun va o'zgarishlar (o'chgan chiroqlar) ko'rinishi uchun 20 soniyada bir yangilanadi.
	const double Now = GetWorld()->GetTimeSeconds();
	if (SatTarget && FVector2D::Distance(CenterM, SatCenterM) < 3.f && FMath::Abs(HalfExtentM - SatHalfM) < 3.f && Now - SatTime < 20.0)
	{
		return SatTarget;
	}
	if (!SatTarget)
	{
		SatTarget = NewObject<UTextureRenderTarget2D>(this);
		SatTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
		SatTarget->ClearColor = FLinearColor::Black;
		SatTarget->InitAutoFormat(1024, 1024);
		SatTarget->UpdateResourceImmediate(true);
	}
	if (!SatCapture)
	{
		SatCapture = NewObject<USceneCaptureComponent2D>(this, TEXT("SatelliteCapture"));
		SatCapture->ProjectionType = ECameraProjectionMode::Orthographic;
		SatCapture->bCaptureEveryFrame = false;
		SatCapture->bCaptureOnMovement = false;
		SatCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		SatCapture->TextureTarget = SatTarget;
		// Tun: suratni yorqinroq qilamiz (tungi kuzatuv sun'iy yo'ldoshi kabi), tuman va bulutsiz.
		SatCapture->PostProcessBlendWeight = 1.f;
		SatCapture->PostProcessSettings.bOverride_AutoExposureMethod = true;
		SatCapture->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
		SatCapture->PostProcessSettings.bOverride_AutoExposureBias = true;
		SatCapture->PostProcessSettings.AutoExposureBias = 0.f;
		SatCapture->PostProcessSettings.bOverride_VignetteIntensity = true;
		SatCapture->PostProcessSettings.VignetteIntensity = 0.f;
		SatCapture->ShowFlags.SetFog(false);
		SatCapture->ShowFlags.SetVolumetricFog(false);
		SatCapture->ShowFlags.SetMotionBlur(false);
		SatCapture->ShowFlags.SetBloom(false);
		// Yorug'liksiz (asl ranglar): tungi soya va Lumen shovqini bo'lmaydi, kunduzgi sun'iy yo'ldosh surati kabi tiniq.
		SatCapture->ShowFlags.SetLighting(false);
		SatCapture->ShowFlags.SetTemporalAA(false);
		SatCapture->ShowFlags.SetAntiAliasing(false);
		SatCapture->ShowFlags.SetGlobalIllumination(false);
		SatCapture->ShowFlags.SetLumenGlobalIllumination(false);
		SatCapture->ShowFlags.SetLumenReflections(false);
		SatCapture->ShowFlags.SetAtmosphere(false);
		SatCapture->ShowFlags.SetCloud(false);
		SatCapture->ShowFlags.SetParticles(false);
		SatCapture->ShowFlags.SetEyeAdaptation(false);
		SatCapture->RegisterComponent();
	}
	if (APawn* Pawn = GetOwningPawn())
	{
		SatCapture->HiddenActors = { Pawn };   // qahramon suratda ko'rinmasin (xaritada belgi bor)
	}

	SatCenterM = CenterM;
	SatHalfM = HalfExtentM;
	SatTime = Now;
	SatCapture->OrthoWidth = HalfExtentM * 2.f * 100.f;
	// Kamera 400 m balandda, pastga qaraydi; suratning "tepasi" - shimol (mahalliy +X), o'ng tomoni - sharq (+Y).
	const FVector Above = Base->MapToWorld(FVector(CenterM.X, CenterM.Y, 0.f)) + FVector(0.f, 0.f, 40000.f);
	SatCapture->SetWorldLocationAndRotation(Above, FRotator(-90.f, Base->GetActorRotation().Yaw, 0.f));
	SatCapture->CaptureScene();
	return SatTarget;
}

void ABurgutHUD::DrawTacticalMap(ABurgutCharacter* Hero)
{
	UWorld* World = GetWorld();
	TActorIterator<ABurgutGreybox> It(World);
	if (!It)
	{
		return;
	}
	const ABurgutGreybox* Base = *It;

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// Binolar (Norvegiya modellari bo'yicha, mahalliy metr): xaritada to'liq, to'ldirilgan tom ko'rinishida.
	struct FFoot { const TCHAR* Label; float MinX, MaxX, MinY, MaxY; FLinearColor Fill; };
	static const FFoot Foots[] = {
		{ TEXT("Bosh bino"),     22.3f,  41.3f, -31.5f,  31.5f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },
		{ nullptr,               22.3f,  32.0f,  15.0f,  31.5f, FLinearColor(0.22f, 0.05f, 0.05f, 1.f) },   // server xonasi
		{ TEXT("Kazarma"),       -6.15f,  8.15f, -58.5f, -28.5f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },
		{ TEXT("Generator"),     -6.15f,  8.15f, -12.75f, 12.75f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },
		{ TEXT("Kamera xonasi"), -6.3f,   8.15f,  28.5f,  58.5f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },
		{ TEXT("Garaj"),        -35.85f, -22.15f, -58.5f, -28.5f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },
		{ TEXT("Ombor"),        -36.2f, -22.15f,  29.5f,  57.5f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },
		{ nullptr,               34.8f,  37.8f, -69.0f, -66.0f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },   // shimoli-g'arbiy minora
		{ nullptr,               34.8f,  37.8f,  66.0f,  69.0f, FLinearColor(0.085f, 0.095f, 0.11f, 1.f) },   // shimoli-sharqiy minora
	};
	// Tom ranglari (Canvas chiziqli rangda: kichik qiymat - to'q). Har bino o'z tomi bilan farqlanadi.
	auto RoofColor = [](int32 Index)
	{
		static const FLinearColor Colors[] = {
			FLinearColor(0.035f, 0.045f, 0.06f, 0.94f),   // bosh bino - to'q ko'k-kulrang tunuka
			FLinearColor(0.f, 0.f, 0.f, 0.f),             // server xonasi (bosh bino tomi ostida)
			FLinearColor(0.06f, 0.035f, 0.025f, 0.94f),   // kazarma - jigarrang tunuka
			FLinearColor(0.03f, 0.05f, 0.03f, 0.94f),     // generator - yashil-kulrang
			FLinearColor(0.045f, 0.045f, 0.05f, 0.94f),   // kamera xonasi - kulrang
			FLinearColor(0.07f, 0.065f, 0.05f, 0.94f),    // garaj - och kulrang-qum
			FLinearColor(0.05f, 0.06f, 0.07f, 0.94f),     // ombor
			FLinearColor(0.02f, 0.02f, 0.02f, 0.94f),     // minoralar
			FLinearColor(0.02f, 0.02f, 0.02f, 0.94f) };
		return Colors[FMath::Clamp(Index, 0, 8)];
	};

	// Ko'rinish chegarasi: barcha inshootlar, binolar va o'yinchi sig'adi (+6 m chet). Kvadrat, shimol tepada.
	FVector2D MinM(1e6f, 1e6f), MaxM(-1e6f, -1e6f);
	auto Grow = [&](const FVector2D& P) { MinM.X = FMath::Min(MinM.X, P.X); MinM.Y = FMath::Min(MinM.Y, P.Y); MaxM.X = FMath::Max(MaxM.X, P.X); MaxM.Y = FMath::Max(MaxM.Y, P.Y); };
	for (const FBurgutMapRect& Rect : Base->GetMapRects())
	{
		Grow(Rect.CenterM - Rect.SizeM * 0.5f);
		Grow(Rect.CenterM + Rect.SizeM * 0.5f);
	}
	for (const FFoot& F : Foots)
	{
		Grow(FVector2D(F.MinX, F.MinY));
		Grow(FVector2D(F.MaxX, F.MaxY));
	}
	{
		const FVector HeroM = Base->ToLocalMeters(Hero->GetActorLocation());
		if (FMath::Abs(HeroM.X) < 200.f && FMath::Abs(HeroM.Y) < 200.f)
		{
			Grow(FVector2D(HeroM.X, HeroM.Y));
		}
	}
	// 5 m ga yaxlitlanadi: o'yinchi biroz yursa ham sun'iy yo'ldosh surati qayta olinmaydi.
	const FVector2D CenterM(FMath::GridSnap((MinM.X + MaxM.X) * 0.5f, 5.f), FMath::GridSnap((MinM.Y + MaxM.Y) * 0.5f, 5.f));
	const float HalfExtentM = FMath::GridSnap(FMath::Clamp(FMath::Max(MaxM.X - MinM.X, MaxM.Y - MinM.Y) * 0.5f + 8.f, 40.f, 200.f), 5.f);

	const float Size = FMath::Min(W, H) * 0.86f;
	const float Left = (W - Size) * 0.5f - FMath::Min(W, H) * 0.08f;   // o'ngda vazifalar ro'yxatiga joy
	const float Top = (H - Size) * 0.5f;
	const float PxPerM = Size / (HalfExtentM * 2.f);

	// Mahalliy metr (X = shimol, Y = sharq) -> ekran pikseli.
	auto ToScreen = [&](const FVector2D& PosM)
	{
		return FVector2D(Left + (PosM.Y - CenterM.Y + HalfExtentM) * PxPerM, Top + (HalfExtentM - (PosM.X - CenterM.X)) * PxPerM);
	};
	// Xarita chetidan tashqaridagi nuqtani chetga qisish (yo'nalish saqlanadi).
	auto ClampToMap = [&](FVector2D PosM, bool& bOut)
	{
		const FVector2D Rel = PosM - CenterM;
		const float Lim = HalfExtentM - 5.f;
		const float Far = FMath::Max(FMath::Abs(Rel.X), FMath::Abs(Rel.Y));
		bOut = Far > Lim;
		return bOut ? CenterM + Rel * (Lim / Far) : PosM;
	};

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 0.f, 0.f, W, H);
	DrawRect(FLinearColor(0.025f, 0.032f, 0.035f, 1.f), Left, Top, Size, Size);

	// Sun'iy yo'ldosh surati (bazaning tepadan haqiqiy ko'rinishi). Bo'lmasa - chizma xarita.
	UTexture* Sat = GetSatelliteImage(Base, CenterM, HalfExtentM);
	if (Sat)
	{
		DrawTexture(Sat, Left, Top, Size, Size, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, BLEND_Opaque);
	}

	// 10 m lik to'r.
	const FLinearColor GridColor(0.045f, 0.055f, 0.06f, 1.f);   // Canvas chiziqlari shaffoflikni hisobga olmaydi
	for (int32 Pass = 0; Pass < (Sat ? 0 : 1); ++Pass)
	for (float M = FMath::GridSnap(CenterM.X - HalfExtentM, 10.f); M <= CenterM.X + HalfExtentM; M += 10.f)
	{
		const FVector2D A = ToScreen(FVector2D(M, CenterM.Y - HalfExtentM));
		const FVector2D B = ToScreen(FVector2D(M, CenterM.Y + HalfExtentM));
		if (A.Y > Top && A.Y < Top + Size) DrawLine(A.X, A.Y, B.X, B.Y, GridColor, 1.f);
	}
	if (!Sat)
	for (float M = FMath::GridSnap(CenterM.Y - HalfExtentM, 10.f); M <= CenterM.Y + HalfExtentM; M += 10.f)
	{
		const FVector2D C = ToScreen(FVector2D(CenterM.X - HalfExtentM, M));
		const FVector2D D = ToScreen(FVector2D(CenterM.X + HalfExtentM, M));
		if (C.X > Left && C.X < Left + Size) DrawLine(C.X, C.Y, D.X, D.Y, GridColor, 1.f);
	}

	// Bino tomlari (to'ldirilgan) va chegara chizig'i.
	// Suratda: tepadan ko'rinish - soya (oy shimoli-g'arbdan), ikki nishabli tom (yorug' va soya tomoni), tizma, qor qoplagan chet.
	for (int32 FI = 0; FI < UE_ARRAY_COUNT(Foots); ++FI)
	{
		const FFoot& F = Foots[FI];
		const FVector2D TL = ToScreen(FVector2D(F.MaxX, F.MinY));
		const FVector2D BR = ToScreen(FVector2D(F.MinX, F.MaxY));
		const float RW = BR.X - TL.X;
		const float RH = BR.Y - TL.Y;
		if (!Sat)
		{
			DrawRect(F.Fill, TL.X, TL.Y, RW, RH);
		}
		else if (FI != 1)
		{
			const float Sh = FMath::Max(1.2f * PxPerM, 3.f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), TL.X + Sh, TL.Y + Sh, RW, RH);   // soya
			const FLinearColor Roof = RoofColor(FI);
			const FLinearColor Lit(Roof.R * 1.9f, Roof.G * 1.9f, Roof.B * 1.9f, Roof.A);
			const bool bTower = FI >= 7;
			if (bTower)
			{
				DrawRect(Roof, TL.X, TL.Y, RW, RH);
				DrawLine(TL.X, TL.Y, BR.X, BR.Y, Lit, 1.f);   // to'rt nishabli tom
				DrawLine(BR.X, TL.Y, TL.X, BR.Y, Lit, 1.f);
			}
			else if (RW >= RH)
			{
				// Tizma sharq-g'arb bo'ylab: shimoliy nishab yorug'roq.
				DrawRect(Lit, TL.X, TL.Y, RW, RH * 0.5f);
				DrawRect(Roof, TL.X, TL.Y + RH * 0.5f, RW, RH * 0.5f);
				DrawLine(TL.X, TL.Y + RH * 0.5f, BR.X, TL.Y + RH * 0.5f, FLinearColor(0.5f, 0.55f, 0.6f, 1.f), 1.5f);
				for (float X = TL.X + 6.f; X < BR.X - 2.f; X += 6.f)   // tunuka qovurg'alari
				{
					DrawLine(X, TL.Y + 1.f, X, BR.Y - 1.f, FLinearColor(0.f, 0.f, 0.f, 0.25f), 1.f);
				}
			}
			else
			{
				// Tizma shimol-janub bo'ylab: g'arbiy nishab yorug'roq.
				DrawRect(Lit, TL.X, TL.Y, RW * 0.5f, RH);
				DrawRect(Roof, TL.X + RW * 0.5f, TL.Y, RW * 0.5f, RH);
				DrawLine(TL.X + RW * 0.5f, TL.Y, TL.X + RW * 0.5f, BR.Y, FLinearColor(0.5f, 0.55f, 0.6f, 1.f), 1.5f);
				for (float Y = TL.Y + 6.f; Y < BR.Y - 2.f; Y += 6.f)
				{
					DrawLine(TL.X + 1.f, Y, BR.X - 1.f, Y, FLinearColor(0.f, 0.f, 0.f, 0.25f), 1.f);
				}
			}
		}
		// Suratda bino chegarasi ingichka chiziq bilan ajratiladi (server xonasi qizil).
		const FLinearColor Edge = FI != 1 ? FLinearColor(0.75f, 0.8f, 0.85f, 0.9f) : FLinearColor(0.9f, 0.25f, 0.2f, 1.f);
		DrawLine(TL.X, TL.Y, BR.X, TL.Y, Edge, 1.5f);
		DrawLine(BR.X, TL.Y, BR.X, BR.Y, Edge, 1.5f);
		DrawLine(BR.X, BR.Y, TL.X, BR.Y, Edge, 1.5f);
		DrawLine(TL.X, BR.Y, TL.X, TL.Y, Edge, 1.5f);
	}

	// Inshootlar (devorlar, panjara, yashiklar va h.k.; xaritada X va Y almashadi).
	for (const FBurgutMapRect& Rect : Base->GetMapRects())
	{
		if (Sat || Rect.SizeM.IsNearlyZero())   // suratda haqiqiy inshootlar ko'rinadi
		{
			continue;
		}
		const FVector2D TopLeft = ToScreen(FVector2D(Rect.CenterM.X + Rect.SizeM.X * 0.5f, Rect.CenterM.Y - Rect.SizeM.Y * 0.5f));
		const float RectW = FMath::Max(Rect.SizeM.Y * PxPerM, 2.f);
		const float RectH = FMath::Max(Rect.SizeM.X * PxPerM, 2.f);
		DrawRect(Rect.Color, TopLeft.X, TopLeft.Y, RectW, RectH);
	}

	// Yozuvlar bir-birining ustiga tushmasin: band joylar ro'yxati, kerak bo'lsa boshqa tomonga suriladi.
	TArray<FBox2D> Used;
	auto PlaceText = [&](const FString& Text, const FVector2D& Anchor, const FLinearColor& Color, float Scale, bool bCentered)
	{
		float TW = 0.f, TH = 0.f;
		GetTextSize(Text, TW, TH, nullptr, Scale);
		const FVector2D Offsets[] = {
			bCentered ? FVector2D(-TW * 0.5f, -TH * 0.5f) : FVector2D(10.f, -TH - 4.f),
			FVector2D(-TW * 0.5f, 8.f), FVector2D(-TW * 0.5f, -TH - 8.f),
			FVector2D(10.f, 4.f), FVector2D(-TW - 10.f, -TH * 0.5f), FVector2D(10.f, -TH * 0.5f),
			FVector2D(-TW * 0.5f, 22.f), FVector2D(-TW * 0.5f, -TH - 22.f) };
		FVector2D Pos = Anchor + Offsets[0];
		for (const FVector2D& Off : Offsets)
		{
			FVector2D P = Anchor + Off;
			P.X = FMath::Clamp(P.X, Left + 4.f, Left + Size - TW - 4.f);
			P.Y = FMath::Clamp(P.Y, Top + 4.f, Top + Size - TH - 4.f);
			const FBox2D Box(P - FVector2D(2.f, 1.f), P + FVector2D(TW + 2.f, TH + 1.f));
			bool bHit = false;
			for (const FBox2D& U : Used)
			{
				if (U.Intersect(Box)) { bHit = true; break; }
			}
			Pos = P;
			if (!bHit)
			{
				break;
			}
		}
		Used.Add(FBox2D(Pos - FVector2D(2.f, 1.f), Pos + FVector2D(TW + 2.f, TH + 1.f)));
		DrawText(Text, FLinearColor(0.f, 0.f, 0.f, 0.8f), Pos.X + 1.f, Pos.Y + 1.f, nullptr, Scale);   // soya
		DrawText(Text, Color, Pos.X, Pos.Y, nullptr, Scale);
	};

	// Bino nomlari - tom o'rtasida.
	for (const FFoot& F : Foots)
	{
		if (F.Label)
		{
			PlaceText(BT(F.Label), ToScreen(FVector2D(F.MaxX - 2.5f, (F.MinY + F.MaxY) * 0.5f)), FLinearColor(1.f, 1.f, 1.f, 0.95f), 1.0f, true);
		}
	}

	// Maqsadlar (yozuvlari ustunlikka ega - birinchi joylashtiriladi).
	const FLinearColor TargetColor(1.f, 0.85f, 0.2f);
	const FLinearColor DoneColor(0.4f, 0.9f, 0.4f);
	auto DrawGoal = [&](const FVector2D& GoalM, bool bDone, const FString& Name, bool bShowDistance)
	{
		bool bOut = false;
		const FVector2D PM = ClampToMap(GoalM, bOut);
		const FVector2D P = ToScreen(PM);
		const FLinearColor C = bDone ? DoneColor : TargetColor;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), P.X - 7.f, P.Y - 7.f, 14.f, 14.f);
		DrawRect(C, P.X - 5.f, P.Y - 5.f, 10.f, 10.f);
		FString Text = Name;
		if (bOut)
		{
			// Xaritadan tashqarida: chetda, markazdan chiqqan o'q va masofa bilan.
			const FVector2D Center = ToScreen(CenterM);
			const FVector2D Dir = (P - Center).GetSafeNormal();
			DrawLine(P.X - Dir.X * 28.f, P.Y - Dir.Y * 28.f, P.X - Dir.X * 9.f, P.Y - Dir.Y * 9.f, C, 2.f);
			if (bShowDistance)
			{
				const float DistM = FVector2D::Distance(GoalM, FVector2D(Base->ToLocalMeters(Hero->GetActorLocation())));
				Text += FString::Printf(TEXT(" (%d m)"), FMath::RoundToInt(DistM));
			}
		}
		PlaceText(Text, P, C, 1.0f, false);
	};
	DrawGoal(FVector2D(3.3f, 46.f), !Base->AreCamerasActive(), !Base->AreCamerasActive() ? BT(TEXT("1. Kameralar (o'chirildi)")) : BT(TEXT("1. Kameralar")), false);
	DrawGoal(ABurgutGreybox::GetTerminalPosM(), Base->HasCodes(), Base->HasCodes() ? BT(TEXT("2. Kodlar (olindi)")) : BT(TEXT("2. Kodlar")), false);
	if (const ABurgutRadar* MapRadar = Base->GetRadar())
	{
		const FVector RL = Base->ToLocalMeters(MapRadar->GetActorLocation());
		DrawGoal(FVector2D(RL.X, RL.Y), Base->IsRadarDisabled(), Base->IsRadarDisabled() ? BT(TEXT("3. Radar (o'chirildi)")) : BT(TEXT("3. Radar")), true);
	}
	DrawGoal(Base->GetEvacPosM(), Base->IsMissionComplete(), BT(TEXT("4. Evakuatsiya")), true);

	// Boshqa yozuvlar (darvozalar, minoralar, teshik, quvur...). Bino nomlari yuqorida chizilgan - takrorlanmaydi.
	for (const FBurgutMapRect& Rect : Base->GetMapRects())
	{
		if (Rect.Label.IsEmpty())
		{
			continue;
		}
		bool bDup = false;
		for (const FFoot& F : Foots)
		{
			if (F.Label && Rect.Label == F.Label) { bDup = true; break; }
		}
		if (bDup || Rect.Label == TEXT("Yashiklar"))
		{
			continue;
		}
		PlaceText(BT(*Rect.Label), ToScreen(Rect.CenterM) + FVector2D(0.f, 12.f), FLinearColor(0.85f, 0.88f, 0.9f, 0.9f), 0.85f, true);   // belgining ostida
	}

	// Dron: signal doirasi (qahramon atrofida), dronning joyi va termal kamera ko'rayotgan sektor.
	if (const ABurgutDrone* Drone = Hero->GetDrone())
	{
		auto Circle = [&](const FVector2D& CM, float RadiusM, const FLinearColor& C)
		{
			const int32 Seg = 48;
			for (int32 i = 0; i < Seg; i += 2)   // uzuq chiziq
			{
				const float A0 = 2.f * PI * i / Seg, A1 = 2.f * PI * (i + 1) / Seg;
				const FVector2D P0 = ToScreen(CM + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * RadiusM);
				const FVector2D P1 = ToScreen(CM + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * RadiusM);
				auto Inside = [&](const FVector2D& P) { return P.X > Left && P.X < Left + Size && P.Y > Top && P.Y < Top + Size; };
				if (Inside(P0) && Inside(P1))   // xarita chegarasidan tashqariga chiqmasin
				{
					DrawLine(P0.X, P0.Y, P1.X, P1.Y, C, 1.f);
				}
			}
		};
		const FVector HeroLM = Base->ToLocalMeters(Hero->GetActorLocation());
		Circle(FVector2D(HeroLM.X, HeroLM.Y), Drone->MaxRangeM, FLinearColor(0.3f, 0.8f, 1.f, 0.5f));

		const FVector DM = Base->ToLocalMeters(Drone->GetActorLocation());
		const FVector2D DPx = ToScreen(FVector2D(DM.X, DM.Y));
		const float Range = Drone->ThermalRange / 100.f;
		const float Yaw = Drone->GetViewYaw() - Base->GetActorRotation().Yaw;   // mahalliy: 0 = shimol (+X)
		const float Half = Drone->GetViewFov() * 0.5f;
		const FLinearColor ConeC(1.f, 0.55f, 0.15f, 0.8f);
		FVector2D Prev = DPx;
		for (int32 i = 0; i <= 12; ++i)
		{
			const float A = FMath::DegreesToRadians(Yaw - Half + 2.f * Half * i / 12.f);
			const FVector2D P = ToScreen(FVector2D(DM.X, DM.Y) + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Range);
			if (i == 0 || i == 12)
			{
				DrawLine(DPx.X, DPx.Y, P.X, P.Y, ConeC, 1.5f);
			}
			if (i > 0)
			{
				DrawLine(Prev.X, Prev.Y, P.X, P.Y, ConeC, 1.5f);
			}
			Prev = P;
		}
		// Dron belgisi: romb.
		const FLinearColor DC(0.3f, 0.9f, 1.f);
		DrawLine(DPx.X, DPx.Y - 7.f, DPx.X + 7.f, DPx.Y, DC, 2.f);
		DrawLine(DPx.X + 7.f, DPx.Y, DPx.X, DPx.Y + 7.f, DC, 2.f);
		DrawLine(DPx.X, DPx.Y + 7.f, DPx.X - 7.f, DPx.Y, DC, 2.f);
		DrawLine(DPx.X - 7.f, DPx.Y, DPx.X, DPx.Y - 7.f, DC, 2.f);
		PlaceText(FString::Printf(TEXT("%s %d%%"), *BT(TEXT("Dron")), FMath::RoundToInt(Drone->GetBattery01() * 100.f)), DPx, DC, 0.85f, false);
	}

	// Sun'iy yo'ldosh o'tishi: shu vaqtda barcha tirik soqchilar jonli ko'rinadi.
	float SatLeft = 0.f;
	const bool bSatPass = GetSatellitePass(SatLeft);
	{
		const FString SatText = bSatPass
			? FString::Printf(TEXT("%s: %d s"), *BT(TEXT("Sun'iy yo'ldosh ustida - soqchilar ko'rinadi")), FMath::CeilToInt(SatLeft))
			: FString::Printf(TEXT("%s: %d:%02d"), *BT(TEXT("Sun'iy yo'ldosh keyingi o'tishi")), FMath::FloorToInt(SatLeft) / 60, FMath::FloorToInt(SatLeft) % 60);
		const FLinearColor SatC = bSatPass ? FLinearColor(0.4f, 1.f, 0.5f) : FLinearColor(0.75f, 0.75f, 0.75f);
		DrawText(SatText, FLinearColor(0.f, 0.f, 0.f, 0.8f), Left + Size + 17.f, Top + 161.f, nullptr, 1.0f);
		DrawText(SatText, SatC, Left + Size + 16.f, Top + 160.f, nullptr, 1.0f);
	}

	// Dron belgilagan soqchilar: harakat izi, qaragan yo'nalishi va holati (rang). Belgi tugashiga 5 s qolganda xiralashadi.
	for (TActorIterator<ABurgutGuard> GuardIt(World); GuardIt; ++GuardIt)
	{
		const ABurgutGuard* G = *GuardIt;
		const bool bBySat = bSatPass && G->GetGuardState() != EBurgutGuardState::Dead;
		if (!G->IsTagged() && !bBySat)
		{
			continue;
		}
		{
			const FVector GM = Base->ToLocalMeters(G->GetActorLocation());
			const FVector2D GP = ToScreen(FVector2D(GM.X, GM.Y));
			if (GP.X < Left + 4.f || GP.X > Left + Size - 4.f || GP.Y < Top + 4.f || GP.Y > Top + Size - 4.f)
			{
				continue;   // xarita chegarasidan tashqarida (masalan, radar posti soqchilari)
			}
		}
		const float Fade = bBySat ? FMath::Clamp(SatLeft / 5.f, 0.25f, 1.f) : FMath::Clamp(G->GetTaggedTime() / 5.f, 0.25f, 1.f);
		FLinearColor C = FLinearColor(1.f, 0.6f, 0.15f);          // patrul
		if (G->GetGuardState() == EBurgutGuardState::Suspicious) C = FLinearColor(1.f, 0.95f, 0.2f);
		if (G->GetGuardState() == EBurgutGuardState::Alert)      C = FLinearColor(1.f, 0.15f, 0.1f);
		C.A = Fade;

		if (const TArray<FVector2D>* Trail = GuardTrails.Find(G))
		{
			for (int32 i = 1; i < Trail->Num(); ++i)
			{
				const FVector2D A = ToScreen((*Trail)[i - 1]);
				const FVector2D B = ToScreen((*Trail)[i]);
				FLinearColor TC = C;
				TC.A = Fade * (0.2f + 0.6f * i / Trail->Num());
				DrawLine(A.X, A.Y, B.X, B.Y, TC, 2.f);
			}
		}
		const FVector GuardM = Base->ToLocalMeters(G->GetActorLocation());
		const FVector2D GuardPx = ToScreen(FVector2D(GuardM.X, GuardM.Y));
		const float GYaw = FMath::DegreesToRadians(G->GetActorRotation().Yaw - Base->GetActorRotation().Yaw);
		const FVector2D Face(FMath::Sin(GYaw), -FMath::Cos(GYaw));   // ekranda: o'ng = sharq, tepa = shimol
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f * Fade), GuardPx.X - 6.f, GuardPx.Y - 6.f, 12.f, 12.f);
		DrawRect(C, GuardPx.X - 4.f, GuardPx.Y - 4.f, 8.f, 8.f);
		DrawLine(GuardPx.X, GuardPx.Y, GuardPx.X + Face.X * 16.f, GuardPx.Y + Face.Y * 16.f, C, 2.f);
	}

	// O'yinchi: nuqta va qarash yo'nalishi.
	const FVector LocalM = Base->ToLocalMeters(Hero->GetActorLocation());
	bool bHeroOut = false;
	const FVector2D PlayerPx = ToScreen(ClampToMap(FVector2D(LocalM.X, LocalM.Y), bHeroOut));
	const float YawRad = FMath::DegreesToRadians(Hero->GetActorRotation().Yaw - Base->GetActorRotation().Yaw);
	const FVector2D Dir(FMath::Sin(YawRad), -FMath::Cos(YawRad));   // ekranda: o'ng = sharq, tepa = shimol
	const FVector2D Tip = PlayerPx + Dir * 18.f;
	const FLinearColor PlayerColor(0.3f, 0.8f, 1.f);
	DrawLine(PlayerPx.X, PlayerPx.Y, Tip.X, Tip.Y, PlayerColor, 3.f);
	DrawRect(PlayerColor, PlayerPx.X - 4.f, PlayerPx.Y - 4.f, 8.f, 8.f);
	PlaceText(BT(TEXT("Siz")), PlayerPx, PlayerColor, 0.95f, false);

	// Vazifalar ro'yxati (xaritaning o'ng tomonida).
	{
		const bool bDone[4] = { !Base->AreCamerasActive(), Base->HasCodes(), Base->IsRadarDisabled(), Base->IsMissionComplete() };
		const TCHAR* Names[4] = { TEXT("1. Kameralarni o'chirish"), TEXT("2. Kodlarni olish"), TEXT("3. Radarni ishdan chiqarish"), TEXT("4. Evakuatsiya nuqtasiga yetish") };
		const float LX = Left + Size + 16.f;
		DrawText(BT(TEXT("VAZIFALAR")), FLinearColor::White, LX, Top + 4.f, nullptr, 1.1f);
		for (int32 i = 0; i < 4; ++i)
		{
			const FLinearColor C = bDone[i] ? DoneColor : TargetColor;
			DrawText(FString(bDone[i] ? TEXT("[x] ") : TEXT("[ ] ")) + BT(Names[i]), C, LX, Top + 34.f + i * 24.f, nullptr, 1.0f);
		}
	}

	// Sarlavha, shimol va masshtab.
	DrawText(BT(TEXT("1-MISSIYA: NORVEGIYA RADAR BAZASI")), FLinearColor::White, Left, Top - 34.f, nullptr, 1.3f);
	DrawText(BT(TEXT("N - Shimol")), FLinearColor(0.8f, 0.8f, 0.8f), Left + Size * 0.5f - 30.f, Top + 6.f, nullptr, 1.0f);
	const float ScaleBar = 10.f * PxPerM;
	DrawLine(Left + 12.f, Top + Size - 14.f, Left + 12.f + ScaleBar, Top + Size - 14.f, FLinearColor::White, 2.f);
	DrawText(TEXT("10 m"), FLinearColor::White, Left + 16.f + ScaleBar, Top + Size - 24.f, nullptr, 0.9f);
	DrawText(BT(TEXT("Soqchilar sun'iy yo'ldosh o'tganda yoki dron (T) belgilaganda ko'rinadi.  Yopish: M")), FLinearColor(0.7f, 0.7f, 0.7f), Left, Top + Size + 10.f, nullptr, 0.9f);
}

void ABurgutHUD::DrawCenteredLines(const TArray<FString>& Lines, float StartY, float Scale, const FLinearColor& Color)
{
	const float CX = Canvas->ClipX * 0.5f;
	float Y = StartY;
	for (const FString& Line : Lines)
	{
		if (!Line.IsEmpty())
		{
			float TW = 0.f;
			float TH = 0.f;
			GetTextSize(Line, TW, TH, nullptr, Scale);
			DrawText(Line, Color, CX - TW * 0.5f, Y, nullptr, Scale);
		}
		Y += 26.f * Scale;
	}
}

bool ABurgutHUD::DrawMissionScreens(ABurgutCharacter* Hero)
{
	const UBurgutMissionState* Mission = UBurgutMissionState::Get(this);
	if (!Mission)
	{
		return false;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Title(1.f, 0.85f, 0.35f);
	const FLinearColor Body(0.88f, 0.88f, 0.88f);
	const FLinearColor Hint(0.6f, 0.9f, 0.6f);

	const bool bDead = Hero && Hero->IsDead();

	// --- Menyular: bosh menyu, pauza, sozlamalar ---
	if (Hero && Hero->GetMenu() != EBurgutMenu::None)
	{
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.9f), 0.f, 0.f, W, H);
		DrawCenteredLines({ Hero->GetMenuTitle() }, H * 0.18f, 2.6f, Title);
		if (Hero->GetMenu() == EBurgutMenu::Main)
		{
			DrawCenteredLines({ BT(TEXT("IGI ruhidagi realistik stealth o'yin")) }, H * 0.28f, 1.2f, FLinearColor(0.6f, 0.6f, 0.6f));
		}

		const TArray<FString> Items = Hero->GetMenuItems();
		float Y = H * 0.40f;
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			const bool bSelected = i == Hero->GetMenuIndex();
			const FString Line = bSelected ? FString::Printf(TEXT(">  %s  <"), *Items[i]) : Items[i];
			DrawCenteredLines({ Line }, Y, 1.5f, bSelected ? FLinearColor(1.f, 0.9f, 0.4f) : Body);
			Y += 48.f;
		}

		DrawCenteredLines({ BT(TEXT("Yuqori/Pastga - tanlash   Enter - tasdiqlash   Chap/O'ng - qiymat   P (yoki Esc) - orqaga")) }, H * 0.88f, 1.0f, FLinearColor(0.55f, 0.55f, 0.55f));
		return true;
	}

	// --- Brifing ---
	if (Mission->Phase == EBurgutMissionPhase::Briefing)
	{
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.96f), 0.f, 0.f, W, H);
		DrawCenteredLines({ BT(TEXT("1-MISSIYA: NORVEGIYA RADAR BAZASI")) }, H * 0.10f, 2.0f, Title);
		DrawCenteredLines({
			BT(TEXT("Polkovnik Heyl: \"Burgut, vaqt yo'q.\"")),
			BT(TEXT("Kessler odamlari Arktikadagi eski radar bazasini egallab olgan.")),
			BT(TEXT("Ularning serverida o'g'irlangan sun'iy yo'ldosh kodlari bor.")),
			TEXT(""),
			BT(TEXT("VAZIFA:")),
			BT(TEXT("1. Bazaga sezdirmay kirib, kuzatuv kameralarini o'chir (generator yoki kamera navbatchisi).")),
			BT(TEXT("2. Bosh binodagi server xonasidan kodlarni nusxala.")),
			BT(TEXT("3. Radar postini ishdan chiqar - aks holda vertolyotimizni urib tushirishadi.")),
			BT(TEXT("4. Fyord bo'yidagi evakuatsiya nuqtasiga yet (bazadan ~680 m, xaritada - M).")),
			TEXT(""),
			BT(TEXT("Ogohlantirish: trevoga ko'tarilsa, ular kodlarni 90 soniyada o'chiradi.")),
			BT(TEXT("Tun va qor bo'roni - qorong'ilik sening do'sting. Kameralar generatordan quvvat oladi.")),
		}, H * 0.20f, 1.25f, Body);
		DrawCenteredLines({
			BT(TEXT("WASD - yurish   Shift - yugurish   C - cho'kish   Probel - sakrash")),
			BT(TEXT("Sichqoncha chap - otish   R - qayta o'qlash   1-4 - qurollar   E - harakat")),
			BT(TEXT("H - bint   J - aptechka   B - durbin   M - xarita   F5 - saqlash (3 marta)")),
		}, H * 0.72f, 1.0f, FLinearColor(0.65f, 0.65f, 0.65f));
		DrawCenteredLines({ BT(TEXT("ENTER - missiyani boshlash")) }, H * 0.88f, 1.5f, Hint);
		return true;
	}

	// --- O'lim yoki missiya barbod bo'ldi ---
	if (bDead || Mission->Phase == EBurgutMissionPhase::Failed)
	{
		DrawRect(FLinearColor(0.15f, 0.f, 0.f, 0.75f), 0.f, 0.f, W, H);
		DrawCenteredLines({ bDead ? BT(TEXT("SIZ HALOK BO'LDINGIZ")) : BT(TEXT("MISSIYA BARBOD BO'LDI")) }, H * 0.32f, 2.4f, FLinearColor(1.f, 0.3f, 0.25f));
		if (!bDead && !Mission->FailReason.IsEmpty())
		{
			DrawCenteredLines({ Mission->FailReason }, H * 0.44f, 1.3f, Body);
		}
		const FString ContinueText = Mission->Checkpoint.bValid
			? BT(TEXT("ENTER - oxirgi saqlangan joydan davom etish"))
			: BT(TEXT("ENTER - missiyani qayta boshlash"));
		DrawCenteredLines({ ContinueText, BT(TEXT("R - missiyani boshidan boshlash")) }, H * 0.56f, 1.4f, Hint);
		return true;
	}

	// --- Missiya bajarildi: statistika va baho ---
	if (Mission->Phase == EBurgutMissionPhase::Complete)
	{
		const FBurgutMissionStats& S = Mission->Stats;
		const int32 Minutes = FMath::FloorToInt(S.Time / 60.f);
		const int32 Seconds = FMath::FloorToInt(S.Time) % 60;
		const int32 Accuracy = S.ShotsFired > 0 ? FMath::RoundToInt(100.f * S.ShotsHit / S.ShotsFired) : 0;

		FString Rating = BT(TEXT("SHOVQINLI ASKAR"));
		if (S.Alarms == 0 && S.Kills == 0)
		{
			Rating = BT(TEXT("ARVOH - hech kim sizni ko'rmadi va hech kim halok bo'lmadi"));
		}
		else if (S.Alarms == 0)
		{
			Rating = BT(TEXT("SOYA - bitta ham trevoga ko'tarilmadi"));
		}
		else if (S.Alarms <= 2)
		{
			Rating = BT(TEXT("PROFESSIONAL"));
		}

		DrawRect(FLinearColor(0.02f, 0.05f, 0.03f, 0.92f), 0.f, 0.f, W, H);
		DrawCenteredLines({ BT(TEXT("MISSIYA BAJARILDI")) }, H * 0.14f, 2.6f, FLinearColor(0.45f, 1.f, 0.5f));
		DrawCenteredLines({ BT(TEXT("Kodlar qo'lga kiritildi. Burgut evakuatsiya qilindi.")) }, H * 0.26f, 1.3f, Body);
		DrawCenteredLines({
			BTF(TEXT("Vaqt: %d:%02d"), Minutes, Seconds),
			BTF(TEXT("Trevogalar: %d"), S.Alarms),
			BTF(TEXT("Zararsizlantirilgan: %d (shundan ovozsiz: %d)"), S.Kills, S.SilentKills),
			BTF(TEXT("Otilgan o'qlar: %d   Aniqlik: %d%%"), S.ShotsFired, Accuracy),
			BTF(TEXT("Saqlashlar: %d / %d"), S.SavesUsed, Mission->MaxSaves),
		}, H * 0.36f, 1.3f, Body);
		DrawCenteredLines({ BTF(TEXT("Baho: %s"), *Rating) }, H * 0.66f, 1.5f, Title);
		DrawCenteredLines({ BT(TEXT("ENTER - missiyani qaytadan o'ynash")) }, H * 0.82f, 1.3f, Hint);
		return true;
	}

	return false;
}

void ABurgutHUD::DrawTaggedGuards(ABurgutCharacter* Hero)
{
	const FVector ViewLoc = Hero->IsDroneActive() && Hero->GetDrone() ? Hero->GetDrone()->GetActorLocation() : Hero->GetActorLocation();
	for (TActorIterator<ABurgutGuard> It(GetWorld()); It; ++It)
	{
		if (!It->IsTagged())
		{
			continue;
		}

		const FVector HeadPos = It->GetActorLocation() + FVector(0.f, 0.f, 110.f);
		const FVector Screen = Project(HeadPos);
		if (Screen.Z <= 0.f)
		{
			continue;   // kamera orqasida
		}

		const FLinearColor TagColor(1.f, 0.25f, 0.2f, 0.9f);
		DrawLine(Screen.X - 7.f, Screen.Y - 12.f, Screen.X, Screen.Y, TagColor, 2.f);
		DrawLine(Screen.X + 7.f, Screen.Y - 12.f, Screen.X, Screen.Y, TagColor, 2.f);
		DrawLine(Screen.X - 7.f, Screen.Y - 12.f, Screen.X + 7.f, Screen.Y - 12.f, TagColor, 2.f);
		const int32 DistanceM = FMath::RoundToInt(FVector::Dist(ViewLoc, It->GetActorLocation()) / 100.f);
		DrawText(FString::Printf(TEXT("%d m"), DistanceM), TagColor, Screen.X - 12.f, Screen.Y - 30.f, nullptr, 0.9f);
	}
}

void ABurgutHUD::DrawDroneOverlay(ABurgutCharacter* Hero)
{
	const ABurgutDrone* Drone = Hero->GetDrone();
	if (!Drone)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Ui(0.6f, 1.f, 0.7f, 0.9f);

	// Kamera ramkasi burchaklari.
	const float M = 40.f;
	const float L = 60.f;
	DrawLine(M, M, M + L, M, Ui, 2.f);
	DrawLine(M, M, M, M + L, Ui, 2.f);
	DrawLine(W - M, M, W - M - L, M, Ui, 2.f);
	DrawLine(W - M, M, W - M, M + L, Ui, 2.f);
	DrawLine(M, H - M, M + L, H - M, Ui, 2.f);
	DrawLine(M, H - M, M, H - M - L, Ui, 2.f);
	DrawLine(W - M, H - M, W - M - L, H - M, Ui, 2.f);
	DrawLine(W - M, H - M, W - M, H - M - L, Ui, 2.f);

	// O'rtadagi nishon.
	DrawLine(W * 0.5f - 20.f, H * 0.5f, W * 0.5f + 20.f, H * 0.5f, Ui, 1.f);
	DrawLine(W * 0.5f, H * 0.5f - 20.f, W * 0.5f, H * 0.5f + 20.f, Ui, 1.f);

	DrawText(BT(TEXT("DRON  |  TERMAL KAMERA")), Ui, M + 20.f, M + 15.f, nullptr, 1.3f);

	// Batareya.
	const float Battery = Drone->GetBattery01();
	const FLinearColor BatteryColor = Battery > 0.25f ? Ui : FLinearColor(1.f, 0.3f, 0.2f);
	DrawText(BTF(TEXT("Batareya: %d s"), FMath::CeilToInt(Drone->GetBattery())), BatteryColor, M + 20.f, M + 50.f, nullptr, 1.1f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), M + 20.f, M + 78.f, 200.f, 8.f);
	DrawRect(BatteryColor, M + 20.f, M + 78.f, 200.f * Battery, 8.f);

	// Masofa, signal, balandlik.
	const FLinearColor SignalColor = Drone->IsSignalWeak() ? FLinearColor(1.f, 0.5f, 0.2f) : Ui;
	DrawText(BTF(TEXT("Masofa: %d / %d m%s"), FMath::RoundToInt(Drone->GetDistanceToHeroM()), FMath::RoundToInt(Drone->MaxRangeM),
		Drone->IsSignalWeak() ? BT(TEXT("  - SIGNAL ZAIF!")) : TEXT("")), SignalColor, M + 20.f, M + 95.f, nullptr, 1.1f);
	DrawText(BTF(TEXT("Balandlik: %d m"), FMath::RoundToInt(Drone->GetHeightM())), Ui, M + 20.f, M + 120.f, nullptr, 1.1f);

	DrawText(BT(TEXT("WASD - uchish   Probel/Ctrl - balandlik   T - qaytarish")), FLinearColor(0.7f, 0.7f, 0.7f), M + 20.f, H - M - 40.f, nullptr, 1.0f);
	DrawText(BT(TEXT("Ehtiyot bo'ling: soqchilar g'uvillashni 15 m dan eshitadi va dronni otib tushirishi mumkin")), FLinearColor(0.7f, 0.7f, 0.7f), M + 20.f, H - M - 65.f, nullptr, 0.9f);
}

void ABurgutHUD::UpdateGuardTrails()
{
	UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (!World || Now - LastTrailTime < 1.0)
	{
		return;
	}
	LastTrailTime = Now;
	TActorIterator<ABurgutGreybox> BaseIt(World);
	if (!BaseIt)
	{
		return;
	}
	const ABurgutGreybox* Base = *BaseIt;
	float SatLeft = 0.f;
	const bool bSat = GetSatellitePass(SatLeft);
	auto Visible = [bSat](const ABurgutGuard* G) { return G->IsTagged() || (bSat && G->GetGuardState() != EBurgutGuardState::Dead); };
	for (auto It = GuardTrails.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid() || !Visible(It->Key.Get()))
		{
			It.RemoveCurrent();   // belgi tugadi - iz o'chadi
		}
	}
	for (TActorIterator<ABurgutGuard> It(World); It; ++It)
	{
		if (!Visible(*It))
		{
			continue;
		}
		const FVector L = Base->ToLocalMeters(It->GetActorLocation());
		TArray<FVector2D>& Trail = GuardTrails.FindOrAdd(*It);
		if (Trail.Num() == 0 || FVector2D::Distance(Trail.Last(), FVector2D(L.X, L.Y)) > 0.5f)
		{
			Trail.Add(FVector2D(L.X, L.Y));
			if (Trail.Num() > 12)
			{
				Trail.RemoveAt(0);
			}
		}
	}
}

bool ABurgutHUD::GetSatellitePass(float& OutSecondsLeft) const
{
	// Sun'iy yo'ldosh: 35 s baza ustida (soqchilar ko'rinadi), 90 s yo'q. Missiya boshida darhol o'tadi.
	const float PassSec = 35.f, GapSec = 90.f;
	const float T = GetWorld() ? FMath::Fmod(GetWorld()->GetTimeSeconds(), PassSec + GapSec) : 0.f;
	if (T < PassSec)
	{
		OutSecondsLeft = PassSec - T;
		return true;
	}
	OutSecondsLeft = PassSec + GapSec - T;
	return false;
}
