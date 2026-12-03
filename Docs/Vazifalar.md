# Burgut — kutilayotgan vazifalar

Keyingi safar kod yozilganda shu ro'yxatdan qo'shiladi.

## 1-missiya: o'yin jarayoni

- [x] **Kodlarni yuklash 40 soniya.** (3-dekabr kechqurun: qilindi, HUD'da chiziq bor) Server terminalida [E] bosib turiladi, ekranda yuklash chizig'i chiqadi. Shu vaqt ichida server xonasi eshigi oldidan patrul o'tadi. Qahramon uzoqlashsa yoki o'q uzsa, yuklash to'xtaydi.
- [ ] **Server paroli kazarmada.** (kazarma endi ichi bo'sh, eshikli - stol va parol qoldi) Parol kazarmadagi ofitser stolida turadi ([E] bilan olinadi). Parolsiz terminal "Parol kerak" deydi. Kazarmaga eshik va ichida stol qo'shiladi.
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
