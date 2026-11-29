#include "BurgutSound.h"

#include "BurgutSettings.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace BurgutSoundInternal
{
	constexpr int32 SampleRate = 22050;

	float GetDuration(EBurgutSfx Sfx)
	{
		switch (Sfx)
		{
		case EBurgutSfx::RifleShot:  return 0.45f;
		case EBurgutSfx::PistolShot: return 0.18f;
		case EBurgutSfx::DryFire:    return 0.06f;
		case EBurgutSfx::Reload:     return 0.5f;
		case EBurgutSfx::Knife:      return 0.25f;
		case EBurgutSfx::Footstep:   return 0.14f;
		case EBurgutSfx::Explosion:  return 1.8f;
		case EBurgutSfx::Alarm:      return 1.2f;
		case EBurgutSfx::Hurt:       return 0.25f;
		case EBurgutSfx::DroneHum:   return 0.45f;
		default:                     return 0.1f;
		}
	}

	/** Yaqin (qadam, pichoq) yoki uzoq (o'q, portlash, sirena) eshitiladimi. */
	bool IsLoud(EBurgutSfx Sfx)
	{
		return Sfx == EBurgutSfx::RifleShot || Sfx == EBurgutSfx::Explosion || Sfx == EBurgutSfx::Alarm;
	}

	USoundAttenuation* GetAttenuation(bool bLoud)
	{
		static USoundAttenuation* Near = nullptr;
		static USoundAttenuation* Far = nullptr;
		USoundAttenuation*& Slot = bLoud ? Far : Near;
		if (!Slot)
		{
			Slot = NewObject<USoundAttenuation>(GetTransientPackage());
			Slot->AddToRoot();   // butun o'yin davomida yashaydi
			Slot->Attenuation.bAttenuate = true;
			Slot->Attenuation.bSpatialize = true;
			Slot->Attenuation.AttenuationShapeExtents = FVector(bLoud ? 400.f : 150.f, 0.f, 0.f);
			Slot->Attenuation.FalloffDistance = bLoud ? 9000.f : 1800.f;
		}
		return Slot;
	}
}

const TArray<uint8>& FBurgutSound::GetSamples(EBurgutSfx Sfx)
{
	static TArray<uint8> Cache[static_cast<int32>(EBurgutSfx::Count)];
	TArray<uint8>& Bytes = Cache[static_cast<int32>(Sfx)];
	if (Bytes.Num() == 0)
	{
		Generate(Sfx, Bytes);
	}
	return Bytes;
}

void FBurgutSound::Generate(EBurgutSfx Sfx, TArray<uint8>& OutBytes)
{
	using namespace BurgutSoundInternal;

	const float Duration = GetDuration(Sfx);
	const int32 NumSamples = FMath::Max(1, FMath::RoundToInt(Duration * SampleRate));
	OutBytes.SetNumZeroed(NumSamples * sizeof(int16));
	int16* Out = reinterpret_cast<int16*>(OutBytes.GetData());

	FRandomStream Rng(1234 + static_cast<int32>(Sfx));
	float Low = 0.f;      // past chastotali filtr holati
	float Prev = 0.f;     // yuqori chastotali filtr uchun

	for (int32 i = 0; i < NumSamples; ++i)
	{
		const float T = static_cast<float>(i) / SampleRate;
		const float Noise = Rng.FRandRange(-1.f, 1.f);
		float V = 0.f;

		switch (Sfx)
		{
		case EBurgutSfx::RifleShot:
			// Keskin portlash shovqini + past "gumburlash".
			Low += 0.35f * (Noise - Low);
			V = Low * FMath::Exp(-T * 16.f) * 1.2f + FMath::Sin(2.f * PI * 70.f * T) * FMath::Exp(-T * 22.f) * 0.8f;
			break;

		case EBurgutSfx::PistolShot:
			// Ovoz o'chirgich: bo'g'iq, qisqa "pt".
			Low += 0.12f * (Noise - Low);
			V = Low * FMath::Exp(-T * 40.f) * 1.6f;
			break;

		case EBurgutSfx::DryFire:
			V = (Noise - Prev) * FMath::Exp(-T * 200.f) * 0.6f;
			break;

		case EBurgutSfx::Reload:
		{
			// Ikki "chiq": magazin chiqadi va kiradi.
			const float T2 = T - 0.3f;
			V = (Noise - Prev) * (FMath::Exp(-T * 120.f) + (T2 > 0.f ? FMath::Exp(-T2 * 120.f) : 0.f)) * 0.5f;
			break;
		}

		case EBurgutSfx::Knife:
			// "Vjuh" - shovqin ko'tarilib pasayadi.
			Low += 0.3f * (Noise - Low);
			V = (Noise - Low) * FMath::Sin(PI * T / Duration) * 0.35f;
			break;

		case EBurgutSfx::Footstep:
			// Qorda qadam: bo'g'iq g'ijirlash.
			Low += 0.08f * (Noise - Low);
			V = (Low * 3.f + Noise * 0.15f) * FMath::Exp(-T * 30.f) * 0.7f;
			break;

		case EBurgutSfx::Explosion:
			Low += 0.04f * (Noise - Low);
			V = Low * 4.f * FMath::Exp(-T * 2.5f) + FMath::Sin(2.f * PI * 38.f * T) * FMath::Exp(-T * 3.5f) * 0.7f;
			break;

		case EBurgutSfx::Alarm:
		{
			// Sirena: 550 dan 950 Hz gacha ko'tariladi va qaytadi.
			const float Sweep = 0.5f - 0.5f * FMath::Cos(2.f * PI * T / Duration);
			const float Freq = 550.f + 400.f * Sweep;
			Low += 2.f * PI * Freq / SampleRate;
			V = (FMath::Sin(Low) > 0.f ? 0.35f : -0.35f) * 0.6f + FMath::Sin(Low) * 0.25f;
			break;
		}

		case EBurgutSfx::DroneHum:
		{
			// Dron parraklari: tebranuvchi g'uvillash, boshi va oxiri silliq.
			const float Env = FMath::Sin(PI * T / Duration);
			const float Wobble = 1.f + 0.03f * FMath::Sin(2.f * PI * 7.f * T);
			V = (FMath::Sin(2.f * PI * 190.f * Wobble * T) * 0.5f + FMath::Sin(2.f * PI * 380.f * Wobble * T) * 0.25f + Noise * 0.08f) * Env * 0.5f;
			break;
		}

		case EBurgutSfx::Hurt:
			// Zarba: past chastotali "gup".
			V = FMath::Sin(2.f * PI * (110.f - 60.f * T) * T) * FMath::Exp(-T * 14.f) * 0.8f;
			break;

		default:
			break;
		}

		Prev = Noise;
		Out[i] = static_cast<int16>(FMath::Clamp(V, -1.f, 1.f) * 30000.f);
	}
}

void FBurgutSound::Play(const UObject* WorldContext, EBurgutSfx Sfx, const FVector& Location, float Volume, bool b2D)
{
	using namespace BurgutSoundInternal;

	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const float FinalVolume = Volume * FBurgutSettings::Volume;
	if (!World || FinalVolume <= 0.01f || Sfx == EBurgutSfx::Count)
	{
		return;
	}

	const TArray<uint8>& Bytes = GetSamples(Sfx);
	const float Duration = GetDuration(Sfx);

	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = Duration;
	Wave->bLooping = false;
	Wave->QueueAudio(Bytes.GetData(), Bytes.Num());

	UAudioComponent* Comp = b2D
		? UGameplayStatics::SpawnSound2D(WorldContext, Wave, FinalVolume)
		: UGameplayStatics::SpawnSoundAtLocation(WorldContext, Wave, Location, FRotator::ZeroRotator, FinalVolume, 1.f, 0.f, GetAttenuation(IsLoud(Sfx)));

	// Sintez qilingan ovoz o'zi to'xtamasligi mumkin - vaqti tugagach to'xtatamiz.
	if (Comp)
	{
		FTimerHandle StopHandle;
		World->GetTimerManager().SetTimer(StopHandle, FTimerDelegate::CreateWeakLambda(Comp, [Comp]()
		{
			Comp->Stop();
		}), Duration + 0.05f, false);
	}
}
