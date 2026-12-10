# CLIENTLESS SNIPER — "her arayışta oyun çıkacak" kombinasyon rehberi

**Ne zaman:** 2026-12-09/10 · **Nasıl ölçüldü:** 40 sorgu GitHub kod aramasıyla
çıkarıldı (`gh_combo_probe.py` + `gh_frag_probe.py` — `text-match+json`
Accept başlığı vuruşun DOSYA İÇERİĞİNDEKİ bağlamını da getirir), **625 benzersiz
repo elle denetlendi** (`gh_combo_audit.py` + `results/manual_adjudication.json`
— oyun botu/emülatörü/private-sunucu = OYUN; wordle/sözlük/pentest/VPN/kurs =
GÜRÜLTÜ; kararsız = gürültü sayıldı → tablodaki yüdeler ALT SINIR).

**Sonuç dosyaları:**
- `results/clientless_GAMES_REPOS.txt` — **1.428 oyun repo'su, repo başına TEK
  satır:** `github.com/o/r | github.com/o/r/blob/<dal>/README.md | [S3 ★155] açıklama`
  (readme yolu + dalı raw CDN HEAD sondasıyla ÜCRETSİZ tespit edildi: 1.278/1.428)
- `results/clientless_GAMES_MASTER.txt` — dosya vuruşu düzeyinde birleşim (3.287)

---

## 1) TIER-A — ÖLÇÜLMÜŞ %100 OYUN SORGULARI

Bu sorguların denetlenen her sonucu bir oyun-ekosistem projesi çıktı.
**Tek arama at, çıkan her repo oyun.** Ortak ders: **belirsizliği olmayan
EKOSİSTEM TOKEN'I** (yayıncı adı, bot adı, kütüphane adı, sunucu-core adı)
kullanmak; genel İngilizce kelime asla.

| Sorgu | Evren | Denetlenen repo | Oyun | Kayıt dışı örnekler |
|---|---|---|---|---|
| `clientless silkroadsecurity` | 28 | 28 | **28 (%100)** | DarkEmu, SilkroadSecurityJS, EasySSA, xBot… |
| `clientless joymax` | 24 | 16 | **16 (%100)** | Joymax = Silkroad'ın yayıncısı — tek anlamlı |
| `clientless rsbot` | 147 | 9 | **9 (%100)** | RSBot = Silkroad bot çerçevesi ailesi |
| `clientless azerothcore` | 36 | 11 | **11 (%100)** | WoW 3.3.5a playerbot modülleri (mod-coa-playerbots, leeroy…) |
| `clientless filename:readme silkroad` | 8 | 8 | **8 (%100)** | README'de kendini tanıtan Silkroad projeleri |
| `clientless oasisbot` | 20 | 3 | **3 (%100)** | OasisBot = SDC'nin açık kaynak Silkroad botu |
| `clientless xigncode` | 4 | 2 | **2 (%100)** | XIGNCODE = oyun anti-cheat'i (OasisBot + Albion araştırması) |
| `clientless d2bs` | 13 | 2 | **2 (%100)** | D2BS = Diablo II Botting System |
| `clientless darkemu` | 1 | 1 | **1 (%100)** | DarkEmu = Silkroad emülatörü |
| **TOPLAM** | | **80** | **80 (%100)** | sıfır gürültü |

## 2) TIER-B — %90-95 (yine sniper filtresiyle mükemmel)

| Sorgu | Denetlenen | Oyun | Not |
|---|---|---|---|
| `clientless silkroad` | 35 | 33 (%94,3) | tek gürültü: expired-domain listesi |
| `clientless phbot` | 14 | 13 (%92,9) | phBot ekosistemi (pluginler, Wine ortamı) |

## 3) YÜKSEK AMA YANLIŞ OYUN — SS13 SELİ (dikkat!)

`tarkov` (%85) ve `ragnarok` (%86,8) OYUN döndürüyor ama **aradığın oyunu değil**:
uzay oyunu Space Station 13'ün binlerce fork'u içeriklerinde "tarkov"/"ragnarok"
kelimeleri geçtiği için eşleşiyor (ve "clientless AI eyes" SS13 kodunda gerçek bir
kavram). Oyun geldiginden "oyun kesinliği" yüksek, **hedef kesinliği düşük** (%3-10).

## 4) TUZAK TABLOSU — ÖLÇÜLMÜŞ ZEHİRLİ SORGULAR (bunları atma)

GitHub kod araması **dosya İÇERİĞİNDE alt dizgi** arar; oyun adı gibi görünen
kelimeler başka alanlarda yaşar:

| Sorgu | Ölçülen oyun % | Zehir kaynağı (ölçüldü) |
|---|---|---|
| `clientless l2` | **%0,6** | L2 = ağın **Layer-2**'si (squid, fastsocket…) |
| `clientless lineage` | %2,9 | veri **lineage**'ı (gözlemlenebilirlik) |
| `clientless cabal` | **%0** | Haskell **Cabal** derleme aracı + C sınav sözlükleri |
| `clientless rsps` | **%0** | HiOS anahtar model adı (RSP/RSPE/**RSPS**…) + Zscaler |
| `clientless hercules` | %1,8 | nuclei şablon parmak izi `hercules-logistics` aynaları |
| `clientless tibia` | %13 | **anatomi**: kaval kemiği (wordle sözlükleri, "iliotibial") |
| `clientless aion` | %4,5 | Yunan tanrısı + jenerik kelime |
| `clientless conquer` | %3 | "conquer" = İngilizce fiil (sözlük/sınav) |
| `clientless mu online` | %12 | "mu" + "online" ikisi de jenerik |
| `clientless oasis` | %6,9 | **OASIS** standartlar kuruluşu (STIX/UDDI) |
| `clientless edx` | %23,5 | **x86 EDX yazmacı** — her C dosyasında var! |
| `clientless albion` | %15,4 | **Dacapo** benchmark'ının "Albion" testi |
| `clientless wow` | %38,4 | "wow" ünlemi + kelime oyunu sözlükleri |
| `clientless world of warcraft` | %40 | "new world" tarzı genel öbekler |
| `clientless mmorpg` | %35,3 | oyun-bot ARAŞTIRMASI (makale veri kümeleri, MalKG) |
| `clientless runescape` | %45,5 | kelime oyunları + gürültü karışık |
| `clientless metin` | %20 | metin/arapça "metin" (yazı) + sözlükler |

**Kural:** sorguya giren her kelime tek anlamlı mı? "clientless sro" bile
(%62) — SRO başka kısaltmalarla çakışıyor. En garantisi TIER-A'daki gibi
**ekosistem-özgü adlar**.

## 5) EN GÜÇLÜ YÖNTEM-KOMBİNASYONU (ölçülmüş bileşenler)

```
KATMAN-1  TIER-A ekosistem bacakları (yukarıdaki %100 sorgular) — hız + saflık
KATMAN-2  TIER-B bacakları + `clientless sro/otclient/vsro` (%60-62, zengin)
KATMAN-3  readme kanalı: `clientless in:file filename:readme` (1.032 evren;
          dil kırılımıyla TAM çekilir — proje KENDİNİ tanıtır, ~%50+ oyun)
KATMAN-4  tavana takılan bacak → language: kırılımı (mod_9, 44 dil)
KATMAN-5  sniper filtresi (gh_sniper_filter.py) — VPN/RDP gürültüsünü ayır
KATMAN-6  zenginleştirme: gömülü açıklama (0 istek) + raw CDN README
          (0 kota) + yıldız (core havuzu)
```

**Ölçülmüş sonuç:** preset koşusu 3.899 repo / ~26 dk (**~2,5 repo/sn**);
tam evren derinliği 6.820 repo / ~2 sa; sniper birleşimi **1.428 oyun repo'su**
(2026-12-09). Bacak-kapsama kanıtı: bağlam bacağı `game` 4.824 vuruşun yalnız
%8'i (368) oyun bacaklarında olmayandı.

## 6) KESİNLİK ÖLÇÜM YÖNTEMİ (tekrarlanabilir)

```bash
# 1) adayları toplu ölç (toplam + isim-kanıtı kesinliği)
python3 gh_combo_probe.py
# 2) dosya-içerik bağlamını çek (elle denetim için)
python3 gh_frag_probe.py -q "clientless joymax" "clientless rsbot" ...
# 3) elle denetim kuralları + sonuç tablosu
python3 gh_combo_audit.py            # kanıt: results/combo_audit.json
```

Elle denetim listesi: `results/manual_adjudication.json` (625 repo, 226 oyun
kararı). Kesinlik tanımı: MMORPG/online-oyun botu, emülatörü, private sunucusu,
oyun-sunucu kodu (SS13 dahil) veya oyun aracı = OYUN; kelime oyunu sözlük
artefaktı, pentest/VPN/wordlist/kurs/araştırma = GÜRÜLTÜ; kararsız = gürültü
sayılır (tablo alt sınırdır).
