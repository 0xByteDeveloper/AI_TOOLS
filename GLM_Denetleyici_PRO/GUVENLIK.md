# GÜVENLİK — GLM_Denetleyici_PRO v2.0

Bu araç hesap kimlikleriyle (JWT + `__Secure-owui_refresh`) çalışır ve
denetlenen sohbetlerde PAT/anahtar geçebilir. Gizlilik mimarisi buna göre
kurulmuştur; ihlali aracın güvenilirliğini bitirir.

## 1. Kimlik bilgisi yaşam döngüsü

| Aşama | Kural |
|---|---|
| Girdi | token/refresh yalnız CLI argümanı, ortam değişkeni VEYA accounts.json; asla kod/rapora gömülmez |
| Bellek | TokenStore tek sahibi; log'a yalnız MASKE basılır (`eyJh...51tw (530 kr)`) |
| Kalıcılık | yalnız `--state` dosyası (0600); `sohbet_ham.json` ham olduğundan 0600 |
| Çıktı | dökümlerde/raporlarda REDAKTÖR: `[JWT-RED]`, `github_pat_[RED]`, `ghp_[RED]`, `__Secure-owui_refresh=[RED]` |
| Devir | rapora ALINTILARKEN tekrar maskele — ham dosyadan kopya çekme |

## 2. Redaksiyon desenleri (config.py)

- JWT: `eyJ…` üç parça deseni → `[JWT-RED]`
- GitHub PAT: `github_pat_*`, `ghp_/gho_/ghu_/ghs_*` → `[RED]`
- owui çerezi: `__Secure-owui_refresh=…` → `[RED]`

Redaktör TÜM metin çıktılarında render'ın son adımıdır; **istisna**:
`sohbet_ham.json` (bilinçli — ham kanıt; 0600 ile korunur, alıntılanırken
maskeleme kullanıcının/denetçinin görevidir).

## 3. PAT hijyeni (GitHub)

- `GITHUB_TOKEN` ortam değişkeni: kota havuzu (anonim 60 ist/sa → tokenlı
  5000 ist/sa) — araca ASLA `--token` olarak GitHub PAT'i vermeyin (o bayrak
  chat.z.ai JWT'sidir).
- PAT push gibi ayrıcalıklı işlerde yalnız tek kullanımlık ortamda tutulur;
  iş bitince iptal/rotasyon önerilir.
- Repoya PAT sızması = S13 VCS-DİSİPLİNİ bulgusu: bu aracın denetimlerinde
  "raporda github_pat_ görünmesi" otomatik P0'dır (redaktör keserse görünmez;
  kesmemişse teslimat zaten sızıntılı demektir).

## 4. Denetlenen sohbetin gizliliği

- `results/` klasörüne yalnız MEKANİK envanterler konur (ozet.json,
  DOSYA/REPO/LOOP listeleri); sohbet metinleri (`sohbet_*.md`,
  `denetim_girdisi.md`, `sohbet_ham.json`) bilinçli olarak HARİÇTİR.
- Denetim raporları kullanıcı sohbetinden ALINTI taşır: alıntı birebir ama
  maske yukarıdaki desenlerle uygulanmış olur.
- `--filter` indirmelerinde `dosyalar/` içine .env/.gh-reds gibi duyarlı
  dosyalar düşebilir (denetlenen sohbetin kendi üretimi) → bunları repoya
  ekleme; yerel denetle, rapora yalnız bulgu satırı yaz.

## 5. Erişim kuralları (araç davranışı)

- Yalnız GET/POST-okuma uçlarına dokunur (chats, messages/batch, storage
  file(s), workspace ls-tree/content/git-log, auths/refresh); sohbeti
  DEĞİŞTİREN (sil/düzenle) hiçbir uç çağrılmaz.
- Hedef sohbet YALNIZ verilen hesabın erişebildikleridir; araç başka hesap
  sohbetine yönelmez, `list-chats` yalnız aynı hesabın listesini basar.
- GitHub tarafı yalnız public API + anonim klon; özel repo denetimi PAT
  istemeyen `MOD-B` akışında ortam değişkeniyle yapılır (SKILL beyin dosyası).

## 6. Operatör sözleşmesi

1. Tokeni sohbete yapıştırırken hedef sohbetin İLGİLİ hesabınkinin olduğundan emin ol.
2. State dosyasını (`glm_denetci_state.json`) paylaşma; paylaşılması gerekiyorsa önce sil.
3. Şüphede kalırsan: `doctor` — neyin nerede durduğunu tek tabloda gösterir.
4. Hesap çalınma kuşkusunda: owui'yi tarayıcıdan TAZELE (oturumu kapat/aç), eski state'i sil.
