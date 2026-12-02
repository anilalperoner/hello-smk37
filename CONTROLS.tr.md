# hello-smk37: kontroller

**[English](CONTROLS.md)** · [README](README.tr.md)

Her kontrol oynadığı anda ekranda görünür. Her birinin ne yaptığı ve onu okuyan `plat.h` çağrısı:

| Kontrol | Ne yapar | Okuyan çağrı |
|---|---|---|
| 37 tuş (C3–C6) | tek ses çalar (son basılan çalar), hız sesi belirler; USB MIDI nota aç / kapa, kanal 1 | `plat_smk_key_edges`, `plat_smk_keys`, `plat_key_vel` |
| K1 | MASTER dB olarak, −60 … 0 dB ve OFF; yavaş çevirişte 0,5 dB, hızlıda 3 dB; 0 dB'de durur | `plat_smk_enc(0)` → `plat_master_set` |
| K2 (bank A) | WAVE: sinüs / üçgen | `plat_smk_enc(1)` |
| K3–K8, bank B'de K2 | sayaçlar, her KNOB BANK'ın kendi seti | `plat_smk_enc(2..7)` |
| KNOB BANK | bank A / B (yanıyorsa B) | `plat_smk_button_edges` |
| fader 1–4 | FADER BANK başına değerler; A1 = ses seviyesi (LEVEL). Bank değişince fader ancak kayıtlı değerine ulaşınca kontrolü alır ("MOVE TO PICK UP") | `plat_smk_fader` |
| FADER BANK | bank A / B (yanıyorsa B) | `plat_smk_button_edges` |
| 16 pad | hız (pad'in üstünde yazar), her birinin rengi, basılıyken parlak; USB MIDI nota 36–51, kanal 10 | `plat_smk_pad_edges`, `plat_smk_pads`, `plat_smk_pad_vel`, `plat_smk_pad_rgb` |
| SCALE + pad | pad'i kilitler (yanık kalır) | |
| pitch tekerleği | ±2 yarım ses | `plat_smk_bend` |
| mod tekerleği | vibrato (6 Hz, en fazla ½ yarım ses) | `plat_smk_mod` |
| OCT− / OCT+ | oktav −2 … +2 | `plat_smk_button_edges` |
| REC | ayarları kaydeder (oktav, dalga, MASTER). Kaydedilmemiş bir şey varken yanar | `plat_store_save` |
| diğer her düğme | adını gösterir; basılıyken yanar | `plat_smk_buttons`, `plat_smk_leds` |

Gelen MIDI okunur ve atılır (çalmayı fm1-base'in şablonu gösteriyor).

## Açılışta basılı tutulan tuşlar (kart katmanından, bu uygulamadan değil)

| Açılışta basılı | |
|---|---|
| REC | çipin güncelleme modu (UBOOT): flash yedeği ya da kurtarma için (katmanın kodunda var; henüz bir cihazda denenmedi) |
| OCTAVE− + OCTAVE+ | düğme ayarı (panel kalibrasyonu) |

## Ekran

Yukarıdan aşağı: ad ve MASTER (ya da kısa bir mesaj) · 18 düğme · K1–K8 ve değerleri, KNOB BANK harfi · 4 fader
(değerini henüz yakalamamış bir faderin durduğu yerde beyaz bir çizgi), pitch ve mod tekerlekleri · 16 pad · 37 tuş,
oktav, çalan tuşun hızı, kaydedilmemiş bir şey varken "REC: SAVE".
