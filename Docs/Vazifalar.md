# Burgut — kutilayotgan vazifalar

Keyingi safar kod yozilganda shu ro'yxatdan qo'shiladi.

## 1-missiya: o'yin jarayoni

- [x] **Kodlarni yuklash 40 soniya.** (3-dekabr kechqurun: qilindi, HUD'da chiziq bor) Server terminalida [E] bosib turiladi, ekranda yuklash chizig'i chiqadi. Shu vaqt ichida server xonasi eshigi oldidan patrul o'tadi. Qahramon uzoqlashsa yoki o'q uzsa, yuklash to'xtaydi.
- [x] **Server paroli kazarmada.** (9-dekabr: OfficerDesk, kazarma shimoli-g'arbiy burchagi; parolsiz terminal "Parol kerak" deydi; saqlashda ham yoziladi) (kazarma endi ichi bo'sh, eshikli - stol va parol qoldi) Parol kazarmadagi ofitser stolida turadi ([E] bilan olinadi). Parolsiz terminal "Parol kerak" deydi. Kazarmaga eshik va ichida stol qo'shiladi.
- [x] **Evakuatsiya 60 soniya.** (3-dekabr kechqurun: qilindi) Shimoliy darvozadan chiqqach, signal beriladi va vertolyot 60 soniyada keladi. Shu vaqt ichida yashirinib turish kerak.
- [ ] **Ixtiyoriy vazifalar (reyting uchun):** hech kimni o'ldirmaslik, yashirin hujjatni topish.

## 1-missiya: grafika

- [ ] Tunni qorong'i, ko'kish qilish (hozir tuman juda yorug').
- [ ] Fab modellari: binolar, devorlar, darvozalar, minoralar, qor, qoya, archalar.
- [ ] Tripo: generator, kamera, drenaj quvuri, server shkafi, yuk mashinasi, radar, dron.
- [ ] MetaHuman: soqchilar (2-3 xil yuz), kamera navbatchisi.

## 1-missiya: grafika - keyingi seans rejasi (2-dekabr tahlili)

- [x] **Tun.** (2-dekabr: qotirilgan ekspozitsiya, oy, hajmli tuman, projektor nurlari) Sabab: darajada kunduzgi osmon (SkyAtmosphere, SkyLight 1.0, VolumetricCloud) qolgan, avto-ekspozitsiya qorong'i sahnani yoritib yuboradi, tuman och kulrang. Yechim: ekspozitsiyani qotirish (PostProcess), SkyLight va bulutlarni pasaytirish, tumanni to'q ko'k qilish, oy nurini sozlash.
- [x] **Qorli yer.** (2-dekabr: M_Burgut_SnowFresh tashqarida, M_Burgut_SnowTrampled hovlida) Sabab: Megascans 3D skan bo'laklari takrorlanuvchi emas, orasida bo'shliq qoladi. Yechim: Megascans "Surface" (takrorlanuvchi) material - Fresh Windswept Snow (tashqarida) va Dirty Trampled Snow (baza ichida) - yerga va tepalikka world-aligned qilib qo'yish. Skan bo'laklarini olib tashlash.
- [x] **O'z-o'zini tekshirish.** O'yinni -BurgutShot bilan ishga tushirib, 20 soniyadan keyin skrinshot olib o'zi yopiladigan rejim - natijani foydalanuvchiga yuborishdan oldin Claude o'zi ko'radi.
- [x] Daraxtlar: Megaplants o'rniga Project Nature qoraqarag'aylari (48 ta). Shaderlar to'liq kompilyatsiya bo'lgach daraxtlarni tekshirish (skrinshotda "Preparing Shaders (31)" edi).
- [ ] Bahodir MetaHuman fayllarini "Burgut 5.8" nusxasidan asosiy loyihaga ko'chirish, keyin nusxani o'chirish masalasi.

## Grafika: qolgan ishlar
- [ ] **Boshlanish tepaligi haqiqiy tog'/tepalikka o'xshamaydi** (foydalanuvchi izohi, 2-dekabr). Kubdan yasalgan maydoncha va qiyaliklar o'rniga Landscape yoki katta Megascans qoyalari bilan tabiiy, notekis tepalik yasash; o'yinchi yuqoridan bazani ko'ra olishi saqlansin.
- [ ] Bugungi o'zgarishlarni GitHub'ga yuklash (foydalanuvchi so'rasa).
- [ ] Tripo modellari: generator, yashiklar, server shkaflari, darvoza budkalari, drenaj quvuri (hozir kulrang kublar).
- [ ] Toza qor tunda juda tekis va oppoq ko'rinadi: ekspozitsiyani (NightExposureEV) yoki qor tusini sozlash.
- [ ] Tepalik qiyaliklarining yon tomonlari: qor teksturasi cho'ziladi - qoyalar bilan yopish.
- [ ] -BurgutShot sinovida 1-skrinshot bir marta tepalikdan emas, pastdan olindi - qahramon boshlanish nuqtasini tekshirish.

## Mayda kamchiliklar

- [ ] Legendadagi takroriy "Minora (post)" qatorini xarita rasmidan olib tashlash.
- [ ] Missiya 4 daqiqada o'tildi, 15-25 daqiqaga mo'ljallangan: yuqoridagi vazifalardan keyin qayta sinash.

## Ovoz (3-dekabr rejasi — batafsil: Docs\Ovoz_rejasi.md)
- [ ] A. Eshitish tizimi: devor orqali so'nish, masofaga qarab shubha, cho'kkalab yurish 1.5 m.
- [ ] B. Haqiqiy ovoz fayllari + sintez zaxirasi, sirt turlari (qor/beton/metall).
- [ ] C. Soqchi iboralari (UZ/RU/EN).
- [ ] D. Muhit ovozlari va xavfga qarab o'zgaruvchi musiqa.
- [ ] E. Musiqa / Effektlar / Ovozli gaplar slayderlari.

## 3-dekabr kechqurungi tuzatishlar
- [x] Kazarma ichi bo'sh, janubda eshik; garaj, minora va yuk mashinasida ko'rinmas kub o'rniga modelning o'z to'qnashuvi.
- [x] Qor va saqlangan joydan tiklash endi bSpawnGuards'ga bog'liq emas.
- [x] Saqlashga kodlarni o'chirish, ratsiya va vertolyot taymerlari qo'shildi.
- [x] 5 ta M_Burgut materialiga "Instanced Static Meshes" belgisi qo'yildi (Tools/fix_ism_usage.py).
- [ ] /Game/Burgut/NorwayEnvironment/M_CourtyardMesh_20261203_230455_856289 materiali kompilyatsiya bo'lmayapti (o'yinda oddiy material chiqadi).
- [ ] -BurgutShot sinovida qahramon hovliga ko'chirilgach 8 soniyada halok bo'ldi: hovli skrinshoti uchun xavfsizroq nuqta tanlash.

## Perimetr devori (4-dekabr, tun)
- [x] Perimetr: 4 m beton devor, ustida 1,2 m sim to'r (ustunlar, gorizontal va X shaklidagi simlar) va tikanli sim spirali.
- [x] Devor ko'rinadigan Norway bazasi chegarasiga moslandi: PerimeterNorthM=54.5, PerimeterSouthM=52.9, PerimeterHalfWidthM=76.8, shimoliy darvoza 14 m (Tools/perimeter_wall.py).
- [x] Burgut_Base endi faqat perimetrini ko'rsatadi (bShowOnlyPerimeter); eski past to'siq Norway_Perimeter_Wire yashirildi (o'chirilmagan). Darajaning eski nusxasi: Docs/Zaxira_2026-12-03_kech/Lvl_Norway.umap
- [ ] MUHIM: o'yin mantig'i (terminal, generator, kamera xonasi, soqchi yo'llari) 80 x 80 m lik maket bo'yicha, ko'rinadigan Norway binolari esa boshqa joylarda. Ikkalasini bir-biriga moslash kerak.
- [ ] Janubiy darvozadagi Norway yog'och to'sig'i (to'siq panjarasi) darvozani yopib turibdi - tekshirish.

## Evakuatsiya nuqtasi (4-dekabr qarori)
- [ ] Evakuatsiya bazadan uzoqqa: shimolda taxminan 500-800 m, fyord qirg'og'i yoki o'rmondagi ochiq joy (aniq joy manzara o'lchamiga qarab tanlanadi).
- [ ] Bazadagi maydoncha dushmanniki bo'ladi (ustida dushman vertolyoti).
- [ ] Yo'l: shimoliy darvozadan o'rmon orqali; yo'lda 1-2 patrul, qoyalar, eski kulba yoki radar posti, tog' daryosi ustidan ko'prik.
- [ ] Vertolyot evakuatsiya nuqtasiga yetganda chaqiriladi, 60 soniya yashirinib kutish; trevoga bo'lsa quvib kelishadi.

## Tog'lar va atrofni qarag'ayzor qilish (4-dekabr qarori)
- [ ] Tog' yonbag'irlari va baza atrofini qarag'ay/archa bilan to'ldirish (PN_interactiveSpruceForest + Megaplants).
- [ ] PCG yoki Foliage bilan avtomatik ekish: tik qoyalarda daraxt yo'q, tog' cho'qqisiga yaqin siyraklashadi (daraxt chizig'i), pastda zich.
- [ ] Baza atrofida 30-50 m ochiq joy qoldirish (soqchilar ko'rishi uchun), evakuatsiya yo'li bo'ylab zichroq o'rmon (yashirinish uchun).
- [ ] Unumdorlik: Nanite / LOD, uzoqdagi daraxtlar uchun cull distance; RTX 3060 noutbukda FPS tekshirish.
- [ ] Daraxt LOD sozlamalari (4-dekabr qarori): 0-30 m to'liq sifat; 30-150 m soddalashgan LOD; 150 m dan nari impostor (yassi rasm); taxminan 400-600 m dan keyin chizilmaydi (cull distance), chegara tuman ichida qolsin. Nanite foliage'ni sinab ko'rish. Noutbukda FPS o'lchash.

## 4-dekabr kechqurun: o'rmon va evakuatsiya (qilindi)
- [x] **BurgutForest** (Source/Burgut/BurgutForest.*, darajada Burgut_Forest): qishki qoraqarag'aylar - ~16 800 katta, ~5 500 o'rta, ~5 500 nihol. Tik qiyalik (>34°), fyord, yo'l, qoya ustida yo'q; 150-230 m da siyraklashadi; baza atrofida 35 m ochiq, 35-70 m siyrak; evakuatsiya yo'li bo'ylab zich. LOD 5 bosqich, oxirgisi impostor; cull: katta 450-550 m, o'rta 250 m, nihol 90 m; shamol tebranishi 60 m gacha. Qayta ekish: Tools/place_forest.py (Seed o'zgartirsa boshqa o'rmon).
- [x] FPS (1600x900): tepalikda 82-94, o'rmon ichida ~50.
- [x] **Evakuatsiya nuqtasi**: fyord boshi, dunyo (290 m, 530 m), bazadan ~680 m (EvacPosM = 555.8, -395). 40 m ga yetganda vertolyot chaqiriladi (60 s), qo'ngach 9 m ga borish kerak. Qizil mash'ala (kodlar olingach), qo'nayotgan vertolyot projektori, ekranda va xaritada belgi + masofa. Bazadagi maydoncha endi "Dushman vertolyoti".
- [x] 9-10-soqchilar: evakuatsiya yo'lida patrul (yo'laklari daraxtsiz).
- [x] Sinov: -BurgutShot endi menyu/brifingsiz; -BurgutShotCodes (kodlar olingan holat); -BurgutAirTour (6 ta havo kamerasidan surat: Saved/BurgutTour_N.png).
- [ ] Vertolyot modeli yo'q (faqat projektor nuri) - Tripo/Fab dan vertolyot.
- [ ] Juda baland havodan (400 m+) qaralganda uzoq vodiy siyrak ko'rinadi (cull 550 m). O'yinchi yerda bo'lgani uchun muammo emas, kerak bo'lsa BigCullEndM ni oshirish.

## Binolar tahlili (4-dekabr, BurgutTour suratlari bo'yicha)
- [ ] Hamma binolar bir xil tekis tomli quti; eshik, zinapoya, shamollatish quvurlari kam. Har xil balandlik, nishabli tom, ayvon kerak.
- [ ] Derazalarning hammasi bir xil ko'k yonadi - bir qismi o'chiq, bir qismi sariq bo'lsin.
- [ ] Radar bazasida katta radar gumbazi/antenna ko'rinmaydi (bosh bino tomida faqat 2 ta kichik likopcha). Katta radar gumbazi + antenna machtasi.
- [ ] Hovli yeri dog'li "kamuflyaj" - tozalangan beton/shibbalangan qor bilan almashtirish.
- [ ] Baza tekis supada turibdi, janubiy devor tashqaridan juda baland qora plita bo'lib ko'rinadi; tashqi yon bag'ir bilan tabiiy ulash (qor uyumlari, qiyalik).
- [ ] Janubiy darvozada darvozaning o'zi yo'q (ochiq teshik) - surma darvoza + qorovul budkasi.
- [ ] Norway_Drift qor uyumlari qora chetli oq dog'lardek ko'rinadi (ayniqsa vertolyot maydonchasi atrofida) - olib tashlash yoki materialini tuzatish.
- [ ] Generator, yoqilg'i bochkalari, mashina, konteynerlar - hovlida hayot belgilari (Modellar_navbati.md 1-to'plam).
- [ ] Boshlanish nuqtasida qahramon qor qiyaligiga qarab turadi (bazani ko'rmaydi) - boshlanish joyi/yo'nalishini tuzatish.

## 1-missiya: 4 ta vazifa (4-dekabr kechqurun)
1. Kameralarni o'chirish - generatorni o'chirish yoki kamera navbatchisini zararsizlantirish (AreCamerasActive). Hozircha majburiy emas, xaritada belgilanadi.
2. Kodlarni olish - server terminali, 40 s.
3. Radarni ishdan chiqarish - radar barabanidagi boshqaruv panelida [E] 10 s bosib turiladi (o'q uzilsa yoki uzoqlashsa uziladi). Radar o'chgach: antenna to'xtaydi, chiroqlar so'nadi, paneldan uchqun chiqadi. Radar ishlab turganda evakuatsiya nuqtasida vertolyot chaqirilmaydi ("Radar ishlayapti - vertolyotni urib tushirishadi!"). Saqlashda radar holati ham saqlanadi.
4. Evakuatsiya nuqtasiga yetish.
- [x] 11-soqchi: radar paneli yonida turadi (baza tomonga qarab).
- [x] Xaritada (M) o'ng tomonda VAZIFALAR ro'yxati [x]/[ ], belgilar 1-4. Kodlar olingach ekrandagi belgi avval radarga, radar o'chgach evakuatsiyaga ko'rsatadi.
- [x] QAROR (9-dekabr): 1-vazifa majburiy emas, lekin server xonasiga kamera (Cam_ServerRoom) qo'yiladi - kameralar yoniq bo'lsa, terminaldagi 40 s yuklash signal chaqiradi (ma'lumot o'chira boshlaydi, qo'shimcha kuch keladi). Kameralarni o'chirgan o'yinchi reytingda bonus oladi.
- [x] Cam_ServerRoom: terminalga qaragan kamera qo'shildi (9-dekabr, 288f3d7).
- [ ] Panel va eshik materiali (M_Norway_WeatheredZinc) juda och - to'q metall material kerak.
