# Burgut — 3D modellar navbati

## Ish tartibi
1. Claude shu faylga navbatdagi model uchun topshiriq yozadi.
2. **ChatGPT** (OpenAI) "1-so'rov" bo'yicha rasm chizadi: oq fon, bitta buyum, 3/4 burchakdan.
3. Shu rasm **Tripo** (yoki Meshy) saytida "Image to 3D" ga yuklanadi va 3D model yasaladi.
4. Model **GLB** yoki **FBX** formatida, teksturasi bilan yuklab olinadi va shu papkaga qo'yiladi:
   `E:\Unreal Engine\Burgut\Burgut\Docs\Models\<model_nomi>\`
   (rasmni ham shu papkaga qo'ying).
5. Claude'ga "tayyor: <model_nomi>" deb yoziladi. Claude modelni Unreal'ga import qiladi,
   o'lchamini moslaydi, kub o'rniga qo'yadi va o'yinda skrinshot bilan tekshiradi.

Qoidalar: logotip va yozuvlar bo'lmasin, real, xira (matoviy) ranglar, qor bilan.
Tripo'da sifat: o'rta (medium). Juda og'ir model 6 GB videokartani sekinlashtiradi.

---

## 1-to'plam: Hovli (3-zona)

### generator — Dizel generator (2 x 1,5 x 1,5 m)
1-so'rov (ChatGPT):
> Industrial diesel generator for a military base, olive green weathered metal, control panel with switches and gauges, exhaust pipe on top, light snow on the roof, realistic product photo, 3/4 front view, plain white background, single object, no text, no logos

### yashik_yogoch — Harbiy yog'och yashik (1,2 x 1,2 x 1,2 m)
> Military wooden supply crate, dark olive paint, metal corner reinforcements, rope handles, light snow on the lid, realistic product photo, 3/4 view, plain white background, single object, no text, no logos

### yashik_metall — Katta metall o'q-dori konteyneri (2 x 1,5 x 1,5 m)
> Large military metal ammunition container, dark green, heavy latches and side handles, scratches, light snow, realistic product photo, 3/4 view, plain white background, single object, no text, no logos

### bochka — Yoqilg'i bochkasi (0,6 x 0,6 x 0,9 m)
> Steel fuel drum barrel, faded dark blue paint, rust streaks, dented, light snow on top, realistic product photo, 3/4 view, plain white background, single object, no text, no logos

### server_shkaf — Server shkafi (1 x 0,7 x 2 m)
> Server rack cabinet, black metal with perforated glass door, blinking blue and green LEDs, cables, realistic product photo, 3/4 view, plain white background, single object, no text, no logos

---

## 2-to'plam: Perimetr (2-zona) — keyinroq
- qorovul_budka — qorovul budkasi (3 x 3 x 2,5 m)
- darvoza — surma metall darvoza (8 m)
- quvur — beton drenaj quvuri (1,6 m diametr, 6 m)
- kamera — devor kuzatuv kamerasi (0,5 m)

## 3-to'plam: Bosh bino ichi va vertolyot — keyinroq
