#include "BurgutHUD.h"
#include "BurgutText.h"

#include "AmmoComponent.h"
#include "BurgutCharacter.h"
#include "BurgutDrone.h"
#include "BurgutGreybox.h"
#include "BurgutGuard.h"
#include "BurgutMissionState.h"
#include "BurgutRadar.h"
#include "Engine/Canvas.h"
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

	// Kvadrat panel, ekran o'rtasida. Xarita 260 x 260 m maydonni ko'rsatadi, shimol tepada.
	const float Size = FMath::Min(W, H) * 0.82f;
	const float Left = (W - Size) * 0.5f;
	const float Top = (H - Size) * 0.5f;
	const float HalfExtentM = 130.f;
	const float PxPerM = Size / (HalfExtentM * 2.f);

	// Mahalliy metr (X = shimol, Y = sharq) -> ekran pikseli.
	auto ToScreen = [&](const FVector2D& PosM)
	{
		return FVector2D(Left + (PosM.Y + HalfExtentM) * PxPerM, Top + (HalfExtentM - PosM.X) * PxPerM);
	};

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, 0.f, W, H);
	DrawRect(FLinearColor(0.10f, 0.13f, 0.12f, 0.95f), Left, Top, Size, Size);

	// 20 m lik to'r.
	const FLinearColor GridColor(1.f, 1.f, 1.f, 0.06f);
	for (float M = -120.f; M <= 120.f; M += 20.f)
	{
		const FVector2D A = ToScreen(FVector2D(M, -HalfExtentM));
		const FVector2D B = ToScreen(FVector2D(M, HalfExtentM));
		DrawLine(A.X, A.Y, B.X, B.Y, GridColor, 1.f);
		const FVector2D C = ToScreen(FVector2D(-HalfExtentM, M));
		const FVector2D D = ToScreen(FVector2D(HalfExtentM, M));
		DrawLine(C.X, C.Y, D.X, D.Y, GridColor, 1.f);
	}

	// Inshootlar (xarita ustida X va Y almashadi: kenglik = Y o'lchami, balandlik = X o'lchami).
	for (const FBurgutMapRect& Rect : Base->GetMapRects())
	{
		if (Rect.SizeM.IsNearlyZero())
		{
			continue;
		}
		const FVector2D TopLeft = ToScreen(FVector2D(Rect.CenterM.X + Rect.SizeM.X * 0.5f, Rect.CenterM.Y - Rect.SizeM.Y * 0.5f));
		const float RectW = FMath::Max(Rect.SizeM.Y * PxPerM, 1.5f);
		const float RectH = FMath::Max(Rect.SizeM.X * PxPerM, 1.5f);
		DrawRect(Rect.Color, TopLeft.X, TopLeft.Y, RectW, RectH);
	}

	// Yozuvlar.
	for (const FBurgutMapRect& Rect : Base->GetMapRects())
	{
		if (Rect.Label.IsEmpty())
		{
			continue;
		}
		const FVector2D P = ToScreen(Rect.CenterM);
		float TW = 0.f;
		float TH = 0.f;
		const FString LabelText = BT(*Rect.Label);
		GetTextSize(LabelText, TW, TH, nullptr, 0.9f);
		DrawText(LabelText, FLinearColor(1.f, 1.f, 1.f, 0.9f), P.X - TW * 0.5f, P.Y + 6.f, nullptr, 0.9f);
	}

	// Maqsadlar.
	const FLinearColor TargetColor(1.f, 0.85f, 0.2f);
	const FLinearColor DoneColor(0.4f, 0.9f, 0.4f);
	// 1. Kuzatuv kameralari: generator o'chirilsa yoki kamera navbatchisi zararsizlantirilsa o'chadi.
	{
		const FVector2D P = ToScreen(FVector2D(3.3f, 46.f));   // kamera xonasi
		const bool bOff = !Base->AreCamerasActive();
		const FLinearColor C = bOff ? DoneColor : TargetColor;
		DrawRect(C, P.X - 5.f, P.Y - 5.f, 10.f, 10.f);
		DrawText(bOff ? BT(TEXT("1. Kameralar (o'chirildi)")) : BT(TEXT("1. Kameralar")), C, P.X + 9.f, P.Y - 22.f, nullptr, 1.0f);
	}
	{
		const FVector2D P = ToScreen(ABurgutGreybox::GetTerminalPosM());
		const FLinearColor C = Base->HasCodes() ? DoneColor : TargetColor;
		DrawRect(C, P.X - 5.f, P.Y - 5.f, 10.f, 10.f);
		DrawText(Base->HasCodes() ? BT(TEXT("2. Kodlar (olindi)")) : BT(TEXT("2. Kodlar")), C, P.X + 9.f, P.Y - 22.f, nullptr, 1.0f);
	}
	{
		// Evakuatsiya nuqtasi xaritadan tashqarida bo'lsa - xarita chetida, yo'nalishi va masofasi bilan.
		FVector2D EvM = Base->GetEvacPosM();
		const float Lim = HalfExtentM - 6.f;
		const float Far = FMath::Max(FMath::Abs(EvM.X), FMath::Abs(EvM.Y));
		const bool bOut = Far > Lim;
		if (bOut)
		{
			EvM *= Lim / Far;
		}
		const FVector2D P = ToScreen(EvM);
		const FLinearColor C = Base->IsMissionComplete() ? DoneColor : TargetColor;
		DrawRect(C, P.X - 5.f, P.Y - 5.f, 10.f, 10.f);
		if (bOut)
		{
			const FVector2D Center = ToScreen(FVector2D::ZeroVector);
			const FVector2D Dir = (P - Center).GetSafeNormal();
			DrawLine(P.X - Dir.X * 26.f, P.Y - Dir.Y * 26.f, P.X - Dir.X * 8.f, P.Y - Dir.Y * 8.f, C, 2.f);
		}
		const FString EvText = bOut ? BTF(TEXT("4. Evakuatsiya (%d m)"), FMath::RoundToInt(Base->GetEvacDistanceM(Hero->GetActorLocation()))) : BT(TEXT("4. Evakuatsiya"));
		float EW = 0.f;
		float EH = 0.f;
		GetTextSize(EvText, EW, EH, nullptr, 1.0f);
		const float TX = P.X + 9.f + EW > Left + Size ? P.X - EW - 9.f : P.X + 9.f;
		const float TY = P.Y - 22.f < Top ? P.Y + 8.f : P.Y - 22.f;
		DrawText(EvText, C, TX, TY, nullptr, 1.0f);
	}

	// Radar posti.
	if (const ABurgutRadar* MapRadar = Base->GetRadar())
	{
		const FVector RL = Base->ToLocalMeters(MapRadar->GetActorLocation());
		FVector2D RM(RL.X, RL.Y);
		const float RLim = HalfExtentM - 6.f;
		const float RFar = FMath::Max(FMath::Abs(RM.X), FMath::Abs(RM.Y));
		if (RFar > RLim)
		{
			RM *= RLim / RFar;
		}
		const FVector2D P = ToScreen(RM);
		const FLinearColor C = Base->IsRadarDisabled() ? DoneColor : TargetColor;
		DrawRect(C, P.X - 5.f, P.Y - 5.f, 10.f, 10.f);
		DrawText(Base->IsRadarDisabled() ? BT(TEXT("3. Radar (o'chirildi)")) : BT(TEXT("3. Radar")), C, P.X + 9.f, P.Y - 22.f, nullptr, 1.0f);
	}

	// Dron belgilagan soqchilar (faqat belgi amal qilayotganlar).
	for (TActorIterator<ABurgutGuard> GuardIt(World); GuardIt; ++GuardIt)
	{
		if (GuardIt->IsTagged())
		{
			const FVector GuardM = Base->ToLocalMeters(GuardIt->GetActorLocation());
			const FVector2D GuardPx = ToScreen(FVector2D(GuardM.X, GuardM.Y));
			DrawRect(FLinearColor(1.f, 0.2f, 0.15f), GuardPx.X - 4.f, GuardPx.Y - 4.f, 8.f, 8.f);
		}
	}

	// O'yinchi: nuqta va qarash yo'nalishi.
	const FVector LocalM = Base->ToLocalMeters(Hero->GetActorLocation());
	const FVector2D PlayerPx = ToScreen(FVector2D(LocalM.X, LocalM.Y));
	const float YawRad = FMath::DegreesToRadians(Hero->GetActorRotation().Yaw - Base->GetActorRotation().Yaw);
	const FVector2D Dir(FMath::Sin(YawRad), -FMath::Cos(YawRad));   // ekranda: o'ng = sharq, tepa = shimol
	const FVector2D Tip = PlayerPx + Dir * 18.f;
	const FLinearColor PlayerColor(0.3f, 0.8f, 1.f);
	DrawLine(PlayerPx.X, PlayerPx.Y, Tip.X, Tip.Y, PlayerColor, 3.f);
	DrawRect(PlayerColor, PlayerPx.X - 4.f, PlayerPx.Y - 4.f, 8.f, 8.f);
	DrawText(BT(TEXT("Siz")), PlayerColor, PlayerPx.X + 8.f, PlayerPx.Y + 4.f, nullptr, 0.9f);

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
	const float ScaleBar = 20.f * PxPerM;
	DrawLine(Left + 12.f, Top + Size - 14.f, Left + 12.f + ScaleBar, Top + Size - 14.f, FLinearColor::White, 2.f);
	DrawText(TEXT("20 m"), FLinearColor::White, Left + 16.f + ScaleBar, Top + Size - 24.f, nullptr, 0.9f);
	DrawText(BT(TEXT("Dushmanlar xaritada ko'rinmaydi - ularni o'zingiz kuzating.  Yopish: M")), FLinearColor(0.7f, 0.7f, 0.7f), Left, Top + Size + 10.f, nullptr, 0.9f);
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
