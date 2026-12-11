# BUG TRACKER
BUG-001 HIGH [FIXED 2026-12-11, Claude]: AgentMind endi har qanday dushman pawnni ko'radi (IBurgutTeamMember + o'yinchi qahramoni = Heroes). Sinov: -BurgutShot -BurgutAgentTest.
BUG-002 MEDIUM: autonomy default false; verify role configuration.
BUG-003 HIGH [FIXED 2026-12-11, Claude]: BurgutAI.Build.cs ga ModuleDirectory/Agent qo'shildi; o'yin moduli BurgutAgentRoles.h ni ulaydi va yig'iladi.
BUG-004 MEDIUM: repeated actor scans in Guard/Greybox; profile B-070.
BUG-005 MEDIUM: Greybox timer lambdas capture this; lifetime test.
RISK-001 HIGH: dirty Git and untracked Plugins; backup B-004. All open, runtime unverified.
BUG-007 MEDIUM: HealthComponent finite inputs and delegate reentrancy; test.
BUG-008 MEDIUM: Perception profile and delta validation; test.
BUG-009 HIGH [FIXED 2026-12-11, Claude]: TeamSubsystem endi IBurgutTeamMember a'zolarini saqlaydi: ABurgutEnemyBase, ABurgutAgent va ABurgutGuard; ratsiya faqat o'z jamoasiga.
BUG-010 LOW: zero-vector location sentinel and negative alert radius; boundary tests.
BUG-011 HIGH [FIXED 2026-12-11, Claude]: Soqchi 2 m ichida agentni orqasida ham "ko'rardi" va 0,1 s da trevoga ko'tarardi - orqadan pichoq bilan sezdirmay zararsizlantirish imkonsiz edi (kamera xonasi o'yinchi sinovi). Endi ko'rish faqat oldinga; orqada 1,3 m ichida tik turgan agentni ~1 s da sezib o'giriladi, cho'kkanini sezmaydi. Sinov: -BurgutShot -BurgutKnifeTest=1 OK.
BUG-012 HIGH [FIXED 2026-12-11, Claude]: Kodlar har qanday trevogada (shovqin, jasad, yarador) o'chirila boshlardi. Endi faqat agent ko'rilib, soqchi 10 s tirik qolib ratsiyada xabar bersa yoki kamera qayd etsa. Sinov: -BurgutKnifeTest=2 (ko'rdi, 10 s ichida o'ldirildi -> kodlar joyida) OK.
BUG-013 MEDIUM [FIXED 2026-12-11, Claude]: Pichoq zarbasida qo'ldagi pichoq qimirlamasdi. Endi silash (0,45 s) va orqadan sanchish (0,65 s) harakati; zarar tig' yetganda beriladi.
BUG-014 LOW [TEKSHIRILMOQDA]: Juda yaqindan (1,1-1,3 m) qaralganda kamera xonasi operatorining pozasi g'alati (qo'llar yonga yoyilgan) ko'rindi; 4,5 m dan poza to'g'ri (miltiq yelkada). URO va LOD sabab emasligi sinab ko'rildi. Operator stol oldida o'tirmaydi (o'tirish animatsiyasi yo'q).
BUG-015 LOW [FIXED 2026-12-11, Claude]: Nishon nuqta edi - endi o'rtasi ochiq "+", qorda ko'rinishi uchun to'q chegarali.
BUG-016 MEDIUM [FIXED 2026-12-11, Claude]: M xaritasi - endi sun'iy yo'ldosh surati (bazani 400 m tepadan ortografik kamera bilan yorug'liksiz suratga oladi, 20 s da yangilanadi); bino chegaralari, ombor, yozuvlar (ustma-ust tushmaydi), maqsadlar va masofalar ustida. Ko'rinish barcha obyektlarga moslanadi. Sinov: -BurgutShot -BurgutMapShot -> Saved/MapShot_1..3.png.
BUG-017 LOW [FIXED 2026-12-11, Claude]: BP dushman ustidagi "Tinch 0%" sozlash yozuvi o'yinda va xarita ustida ko'rinardi - endi faqat -BurgutDebugAI bilan.
FEATURE 2026-12-11 [Claude]: Xaritada dron (T): signal doirasi (80 m), dron joyi va termal kamera sektori; dron belgilagan soqchilar - harakat izi, qaragan yo'nalishi, holat rangi (to'q sariq patrul, sariq shubha, qizil trevoga), belgi tugashida xiralashadi.
FEATURE 2026-12-11 [Claude]: Sun'iy yo'ldosh o'tishi: 35 s baza ustida (barcha tirik soqchilar xaritada jonli), 90 s yo'q; missiya boshida darhol. Xaritada qolgan vaqt, xarita yopiq bo'lsa o'ng tepada "[M] Sun'iy yo'ldosh ustida: N s".
FEATURE 2026-12-11 [Claude]: C yo'l - drenaj tunneli: tashqi og'iz panjaradan 20 m narida (qor jarligi, 2,4 m uyumlar), zanglagan panjara E bosib turib 5 s da kesiladi (checkpoint'ga saqlanadi), 23 m beton quvur (ichi 1,2 m - faqat cho'kib), ichkarida ombor sharqida chiqadi. Yer sathiga qarab BeginPlay'da quriladi. Sinov: -BurgutShot -BurgutDrainTest -BurgutNoGuards OK (to'sdi, kesildi, ichkariga o'tdi).
BUG-018 HIGH [FIXED 2026-12-11, Claude]: Bino ichida o'ldirilgan soqchining jasadi poldan o'tib ketardi (Norvegiya pollari murakkab to'qnashuvli - fizika tanalarini ushlamaydi), faqat qo'lqop/miltiq qolardi. Endi ragdoll ostiga ko'rinmas oddiy pol qo'yiladi. Sinov: -BurgutKnifeTest=2 -> jasad polda.
BUG-019 MEDIUM [FIXED 2026-12-11, Claude]: Tunnel ko'rinishi (o'yinchi skrinshotlari): kulrang katta bloklar o'rniga quvur ustida qiya qor uyumi, jarlik uyumlari qiya, qor va beton materiallari; etaklari yerga botadi.
BUG-020 LOW [OPEN]: Hovlida oq "manekin" ko'rinishidagi odam (o'yinchi skrinshoti) - qaysi aktyorligi aniqlanmoqda.
