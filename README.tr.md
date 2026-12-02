# hello-smk37

**[English](README.md)**

**M-VAVE SMK-37 Pro** firmware'i için bir başlangıç noktası: klavyenin **her kontrolünü** okuyup ekranda canlı
gösteren en küçük [fm1-base](https://github.com/charlesvestal/fm1-base) uygulaması. Kendi firmware'ine başlamak için
kopyala ya da bir port yaparken SMK-37 kontrollerinin referansı olarak yanında açık tut.

<img src="docs/img/screen.png" width="240" alt="ekran: düğmeler, knob'lar, faderler, tekerlekler, padler ve tuşlar">

- 37 hıza duyarlı tuş basit bir ses çalar ve USB MIDI'den çıkar
- K1 dB olarak MASTER (yavaş çevirişte ince, hızlıda büyük adım), K2–K8 iki KNOB BANK'ta
- 4 fader iki FADER BANK'ta, soft takeover ile
- 16 pad: hız, her birinin rengi, SCALE + pad ile kilit
- pitch ve mod tekerleği, 18 düğmenin hepsi ve ışıkları, ayarlar SMK'nın kayıt alanında

Tam liste: [CONTROLS.tr.md](CONTROLS.tr.md). Arkasındaki rehber:
[smk37-porting-guide](https://github.com/anilalperoner/smk37-porting-guide).

**Durum: 0.1, bilgisayarda test edildi** (simülatör senaryosu, kart katmanının flash testleri ve gerçek bir SMK-37
Pro'nun flash imajında güncelleme yükleyicisi). **Henüz bir klavyede çalıştırılmadı.** Denersen nasıl gittiğini bir
issue'da yaz.

## Şablon olarak kullan

1. GitHub'da **Use this template** (ya da klonla) ve adlarını değiştir: `app/app.h` içinde `APP_NAME`;
   `app/fm1.toml` içinde `name`, `usb_*`, `tagline`, `repo`, `author`, `description`, `install`, `site`;
   `build.sh` ve `tests/run.sh` içinde paket adı; `scripts/bootstrap.sh` içinde işaret dosyasının adı.
2. `app/app.c` içinde kontrollerin ne yaptığını değiştir: her kontrolün kendi küçük fonksiyonu var (`keys`, `knobs`,
   `faders`, `pads`, `wheels`, `buttons`), ses `app_render`, ekran `draw`.
3. Sesi platform çağrısı olmayan düz C dosyalarında tut (`fm1.toml` içinde `o2`'ye ekle), böylece bilgisayarda
   WAV'a çalabilirsin.
4. Bir kontrolü değiştirince `CONTROLS.md`'yi ve `tests/scenarios/smk37.txt` senaryosunu da değiştir.
5. Yeni ayarlar: `settings_t`'nin **sonuna ekle**; magic'i sadece eski kayıt artık okunamıyorsa değiştir.
   Kayıtlar `0x9D000–0xBAFFF` içinde kalır (`APP_STORE_MAP`).

## Derleme (Linux x86-64)

```sh
scripts/bootstrap.sh     # bir kez: fm1-base + felucca-bsp test edilmiş commit'lerde, patches/ ile (SMK-37 katmanı),
                         # JieLi araç zinciri, AC79 SDK'sından üç dosya
./build.sh               # app/build/hello-smk37-0.1.fwsc  (kimlik SMK-37 Pro_901)
./build.sh --host        # simülatör: app/build/host/hello-smk37_host tests/scenarios/smk37.txt ÇIKIŞ
tests/run.sh             # derleme, simülatörde kontroller, katmanın flash ve yükleyici testleri
```

`DUMP=yedegin.bin STOCK="SMK-37 Pro_016.fwsc" FM1=bir-fm1-paketi.fwsc tests/run.sh` yükleyiciyi kendi flash
imajında ve güncelleme testlerini de çalıştırır. Bu dosyalar senin, asla repoya girmez.

## Kurulum

**Önce: tam flash yedeği** ([smk37-first-backup](https://github.com/anilalperoner/smk37-first-backup)) ve klavye
stok **V016**'da. Sonra fm1-base'in kurulum aracıyla (bootstrap'tan sonra `base/tools/` içinde;
`pip install mido python-rtmidi` gerekir):

```sh
python3 base/tools/fm1_install.py app/build/hello-smk37-0.1.fwsc
python3 base/tools/fm1_install.py --info          # SMK-37 Pro_901 [running]
```

SMK'da klasik, bütün paket kurulumunu kullanır. **Neyi yazar:** uygulama alanı (`0x04000–0x9CFFF`), güncelleme
yükleyicisi (`0xBB000–0xBFFFF`) ve ayarlar (`0x9D000–0xA2FFF`). **Asla yazmaz:** `0x0–0x3FFF`,
`0xC0000–0xC1FFF` (Bluetooth eşleşmesi ve kalibrasyon), `0xF4000–0xFDFFF`, `0xFF000–`.

**Stoka dönüş:** M-VAVE'in `SMK-37 Pro_016.fwsc` paketini aynı şekilde yükle.

## Dosyalar

| Yol | Ne |
|---|---|
| `app/app.c` | uygulama: giriş, ses, ekran, kayıt |
| `app/app.h` | adı, blok boyu, kayıt nesneleri ve adresleri |
| `app/fm1.toml` | derleme ayarları, USB adları, `firmware.json` alanları |
| `tests/scenarios/smk37.txt` | simülatörde kontroller (ve ekran görüntüsü) |
| `tests/run.sh` | bütün testler |
| `patches/` | fm1-base ve felucca-bsp üzerinde SMK-37 kart katmanı (`BOARD=smk37`), YANKI'ninkiyle aynı |
| `scripts/bootstrap.sh` | fm1-base'i, araç zincirini ve SDK dosyalarını indirip yamar |
| `.github/workflows/build.yml` | her push'ta derler ve test eder |

## Emeği geçenler ve lisans

Anıl Öner ([aniloner.com](https://aniloner.com)). Charles Vestal'ın [fm1-base](https://github.com/charlesvestal/fm1-base)'i
(şablonu) ve Leo Kuroshita'nın [felucca-bsp](https://github.com/hugelton/felucca-bsp)'si üzerine kurulu; SMK-37 kart
katmanı genkigenki'nin [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) kitini izliyor.
Lisans: **MPL-2.0** ([LICENSE](LICENSE)). Resmi değildir, M-VAVE ile bağı yoktur, bu repoda M-VAVE'e ait hiçbir şey
yok. Flash'lamak senin sorumluluğunda.
