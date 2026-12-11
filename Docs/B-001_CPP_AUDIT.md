# B-001 C++ audit
Status: DONE (2026-12-11, Claude). ChatGPT 9-dekabrda boshlagan (inventar + qisman ko'rib chiqish), Claude yakunladi.

## Yakuniy natija (2026-12-11)
Ko'rib chiqildi: Source/Burgut (25 fayl, ~11 600 qator) va Plugins/BurgutAI (~3 200 qator); ChatGPT ro'yxatidagi har bir band kodda tekshirildi, xavfli naqshlar skan qilindi (xom [this] taymer lambdalari, Cast natijasini tekshirmasdan ishlatish, nolga bo'lish, bo'sh massiv indeksi).

| Band | Natija | Qanday |
|---|---|---|
| BUG-001, 003, 009 (agentlar jamoaga ulanmagan) | Tuzatildi 11-dek | IBurgutTeamMember, TeamSubsystem; -BurgutAgentTest 6/6 |
| BUG-002 (avtonomiya o'chiq) | Xato emas | 1-missiyada sheriklar yo'q; rol bo'yicha yoqiladi |
| BUG-004 (takroriy aktyor skani) | O'lchandi, muammo emas | 16 soqchi, FPS 61,8 |
| BUG-005 (taymer lambdalari) | Tuzatildi | oxirgi 4 ta xom lambda -> CreateWeakLambda |
| BUG-007 (Health) | Tuzatildi | NaN rad etiladi, OnDied bir marta |
| BUG-008 (Perception) | Tuzatildi | profil qiymatlari chegaralanadi, delta tekshiriladi |
| BUG-010 (0-vektor belgisi) | Tuzatildi | bHasLastKnownLocation |
| GameMode TargetPoint | Tuzatildi (BUG-021) | bitta nuqta qayta ishlatiladi |
| MissionState saqlash | Ataylab | checkpoint GameInstance'da (o'yin yopilsa yo'qoladi) - diskka saqlash keyingi bosqich (SaveGame) |
| AmmoSubsystem kiritish | Tegishli emas | faqat eski shablon qahramoni uchun; ABurgutCharacter'da ishlamaydi |
| AmmoComponent SetState | Tuzatildi (BUG-022) | zaxira magazinlar 0..MagazineSize |
| RISK-001 (Git) | Yopildi 9-dek | hammasi GitHub main'da |
| Hovlidagi oq manekin | Tuzatildi (BUG-020) | sinov dushmani faqat -BurgutAITest bilan |

Skan natijasi: Cast(...)-> zanjiri topilmadi; bo'lishlar (HealDuration, SprintSpeed, WalkSpeed, MaxSpeed, SightRange) konstruktor qiymatlari > 0; [0] indekslar oldidan Num() tekshiruvi bor.
Ochiq (audit doirasidan tashqari): BUG-014 (operator pozasi yaqindan), checkpointni diskka saqlash.
Regressiya: -BurgutRadarTest, -BurgutAgentTest, -BurgutWallTest, -BurgutKnifeTest=1/2, -BurgutDrainTest, -BurgutShot (natijalar 07_BUG_TRACKER.md va kommit tavsifida).

## Avvalgi qism (ChatGPT, 2026-12-09)

## Additional reviewed implementations
GameMode: restore path spawns TargetPoint each invocation; test repeated restart. MissionState: checkpoint stored in game instance; persistence across process restart not established. AmmoSubsystem: old input binding and delegates may remain on pawn/controller change; test lifecycle. AmmoComponent SetState clamps current count but copies spare array without per-entry validation.
Automated risk scan: 
E:\Unreal Engine\Burgut\Burgut\Docs\B-001_STATIC_SCAN_20261209_002953.md
Status remains PARTIAL: full semantic review not complete.

## AI component implementation review
HealthComponent: ApplyDamage lacks explicit finite-value validation; OnDamaged fires before death check, test delegate reentrancy. PerceptionComponent: profile values other than TimeToNotice are copied without explicit runtime validation; darkness state is external; verify invalid ranges and delta. TeamSubsystem: registry restricted to ABurgutEnemyBase; new Agent classes excluded. Zero-vector last-known-location sentinel conflates valid world origin with unknown. BroadcastAlert squares radius without validating sign. Weak references and snapshot iteration are positive design choices. EnemyProfile.cpp contains include only. Static findings, not runtime confirmed.
