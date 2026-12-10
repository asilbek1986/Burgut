# Burgut — ovozlar rejasi

## Ish tartibi (modellar bilan bir xil)
1. Ovozni yuklab oling: Fab (bepul audio), Sonniss GDC Game Audio Bundle yoki Freesound.org (faqat CC0 yoki CC-BY).
2. Faylni quyidagi jadvaldagi nom bilan `Docs\Ovozlar\<papka>\` ichiga qo'ying.
   Bir ovozning bir nechta varianti bo'lsa: `_01`, `_02`, `_03` ... (o'yin har gal tasodifiy birini chaladi).
3. Litsenziya va manbani `Docs\Ovozlar\manbalar.txt` ga bir qator qilib yozing (o'yin sotilganda kerak bo'ladi).
4. Claude'ga "tayyor: ovozlar" deb yozing. Claude ularni `Content\Burgut\Audio\` ga import qiladi va o'yinga ulaydi.
   Fayl hali yo'q ovozlar uchun hozirgi kod bilan sintez qilingan vaqtinchalik ovoz chalinaveradi.

Format: WAV, 44.1 yoki 48 kHz, 16-bit. Effektlar (o'q, qadam, eshik) — mono. Muhit va musiqa — stereo.

## Kerakli ovozlar

### Qurollar → `Docs\Ovozlar\Qurollar\`
| Fayl nomi | Nima | Variant |
|---|---|---|
| RifleShot_01.. | AK-47 o'q ovozi | 3-5 |
| PistolShot_01.. | Susturgichli M1911 | 3 |
| DryFire_01 | O'qi tugagan qurol "chiq" | 1-2 |
| Reload_01 | Magazin almashtirish | 1-2 |
| Knife_01.. | Pichoq "vjuh" | 2-3 |
| Explosion_01.. | Granata portlashi | 2 |
| ShellCasing_01.. | Gilza tushishi (yangi) | 3 |

### Qadamlar → `Docs\Ovozlar\Qadamlar\Qor|Beton|Metall\`
| Fayl nomi | Variant |
|---|---|
| Step_01 .. Step_06 | har bir sirt uchun 4-6 ta |

### Muhit → `Docs\Ovozlar\Muhit\`
| Fayl nomi | Nima |
|---|---|
| Wind_Loop | Norvegiya shamoli (uzun, takrorlanadigan) |
| Storm_Loop | Qor bo'roni |
| Generator_Loop | Dizel generator |
| ServerRoom_Loop | Server xonasi g'uvillashi |
| Indoor_Loop | Bino ichi: ventilyatsiya, lampalar |
| Alarm_Loop | Signalizatsiya sirenasi |
| DroneHum_Loop | Dron parraklari |
| Door_Open, Door_Close | Eshik |
| Camera_Servo, Camera_Off | Kamera aylanishi va o'chishi |
| Terminal_Beep, Terminal_Done | Server terminali |

### Soqchilar → `Docs\Ovozlar\Soqchilar\UZ|RU|EN\`
O'zingiz yoki tanishlaringiz yozib olishi mumkin (telefon yetadi, tinch xonada).
| Fayl nomi | Ibora (o'zbekcha namuna) |
|---|---|
| Suspicious_01.. | "Kim bor?", "Nima bu?" |
| Calm_01.. | "Hech narsa yo'q", "Shamol ekan" |
| Alert_01.. | "Trevoga!", "U yerda!" |
| Body_01 | "Odam o'ldirilgan!" |
| Radio_01 | "Markaz, shubhali harakat" |
| Hurt_01.., Death_01.. | Yaralanish, o'lim |

### Musiqa → `Docs\Ovozlar\Musiqa\`
| Fayl nomi | Qachon |
|---|---|
| Stealth_Loop | Sokin, hamma tinch |
| Tension_Loop | Kimdir shubhalanganda |
| Combat_Loop | Trevoga |
| Menu | Asosiy menyu |

### Interfeys → `Docs\Ovozlar\Interfeys\`
Click, Pickup, ObjectiveDone, MissionFail

## Holat (11-dekabr): loyihadagi tayyor ovozlar ulandi
O'yin avval loyihadagi haqiqiy faylni chaladi, topilmasa sintez ovoz (fayllar Fab to'plamlarida, GitHub'da yo'q).

| Ovoz | Hozir | Manba |
|---|---|---|
| Avtomat o'qi (qahramon va soqchilar) | Haqiqiy, 3 variant, pitch ±5% | FreeWeaponSFX / AssaultRifle / Gunshots |
| Qayta o'qlash | Haqiqiy ketma-ketlik: magazin chiqadi - kiradi - zatvor | FreeWeaponSFX / AssaultRifle / Reload |
| Granata portlashi | Haqiqiy | FreeWeaponSFX / GrenadeLauncher / explosion |
| O'qi tugagan qurol | Haqiqiy (to'pponcha "chiq") | FreeWeaponSFX / Handgun / Foley |
| Radar g'uvillashi | Haqiqiy, radar ishlaganda; o'chirilsa so'nadi | Radar / Audio / Cue_LowHum (+ ATT_Radar) |
| Radar paneli uchquni | Haqiqiy, o'chirilgan paytda | SecurityCameras / Wav_Electricity |
| Generator g'uvillashi | Haqiqiy (past g'uvillash, past ton), generator o'chsa 2 s da so'nadi | Radar / Cue_LowHum |
| Server xonasi g'uvillashi | Haqiqiy (o'sha g'uvillash, baland ton, sokin) | Radar / Cue_LowHum |
| Kamera xonasi monitorlari shitirlashi | Haqiqiy, kameralar ishlaganda | SecurityCameras / Wav_Static_CCTV |
| Susturgichli to'pponcha | Sintez (to'plamda susturgichli ovoz yo'q) | kerak: PistolShot_01.. |
| Pichoq, qadamlar, sirena, yaralanish, dron | Sintez | kerak: yuqoridagi jadval |
| Shamol, bo'ron, eshik, terminal, soqchi iboralari, musiqa | Yo'q | kerak: yuqoridagi jadval |

## Kod bosqichlari
- [ ] **A. Eshitish tizimi:** shovqin devor orqali so'nadi; masofaga qarab shubha asta-sekin oshadi; cho'kkalab yurish 1.5 m dan eshitiladi.
- [x] **B. Fayl + sintez qatlami (11-dek, qisman: sirt turlari hali yo'q):** `FBurgutSound::Play` avval `Content\Burgut\Audio` dagi faylni qidiradi (tasodifiy variant, pitch ±5%), yo'q bo'lsa sintez. Sirt turi (qor/beton/metall) bo'yicha qadam ovozi va shovqin masofasi.
- [ ] **C. Soqchi iboralari:** holat o'zgarganda (shubha, tinchlanish, trevoga, jasad) ibora; til sozlamasiga qarab UZ/RU/EN.
- [ ] **D. Muhit va musiqa:** tashqarida shamol (bo'ronda kuchliroq), ichkarida g'uvillash va aks-sado; musiqa eng xavotirli soqchi holatiga qarab almashadi.
- [ ] **E. Sozlamalar:** Musiqa / Effektlar / Ovozli gaplar alohida slayderlar.
