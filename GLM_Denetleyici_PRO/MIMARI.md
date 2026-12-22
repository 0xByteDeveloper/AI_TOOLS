# MİMARI — GLM_Denetleyici_PRO v2.0

## Modül haritası (paket edisyonu)

```
glm_denetci_pro/
├── config.py      sabitler: uçlar, UA, arşiv uzantıları, GH kara listesi,
│                  REDAKSÖN desenleri, döngü sinyal kataloğu
├── security.py    redact() · mask_token() · safe_name() · JWT çözümleme · chmod600
├── net.py         http() — retry/geri çekilme; 401/403/404 anında ApiError;
│                  gh_headers() (GITHUB_TOKEN kota havuzu)
├── auth.py        TokenStore (tazelik + refresh + state 0600)
│                  accounts.json yükleyici + hesap seçici (şema toleranslı)
├── zai_api.py     ZaiClient: chats listesi · ağaç · messages/batch (30'luk
│                  grup + tekil yedek) · storage files/file · workspace
│                  ls-tree + git log
├── tree.py        flatten_tree (aktif yol + alternatif dallar) · merge ·
│                  select_window (son N kuralı) · parse_chat_ref
├── render.py      TIP 1/TIP 2 render (reasoning/tool_calls TIP 2'de) ·
│                  plan/tasklist · redaksiyon render sonunda
├── loopdetect.py  DÖNGÜ-DEDEKTÖRÜ: 6 sinyal ailesi → LOOP_BULGULARI.md
├── deliverables.py storage tarama (pencere + önceki 5 tur) · --filter seçici
│                  indirme · ZIP testzip bütünlük + iç envanter
├── githublab.py   repo regex (kara listeli) · api varlık testi (403-kota
│                  ayrımı: "yok" sanma hatasına karşı) · klon zinciri:
│                  dev-guard → sparse → git-depth1 → codeload-zip
├── sparse.py      sparse_git_checkout (blob-filtre+cone reçetesi) +
│                  sparse_zip_carve (git'siz zip'den klasör oygu)
├── auditpack.py   denetim_girdisi.md (beynin ana girdisi)
├── report.py      ozet.json · --json · konsol özeti
└── cli.py         bayrak arayüzü (v1.0 uyumlu) + alt komutlar:
                   sparse · list-chats · doctor · version
```

## Veri akışı

```
--accounts/--token ──► TokenStore ──ensure()──► (bayatsa) auths/refresh
                                            + Cookie __Secure-owui_refresh
                                            + X-WebUI-CSRF: 1
        ┌─────────────────────────────────────────┘
        ▼
   ZaiClient.get_chat(id) ──► flatten_tree ──► batch_contents(30'luk)
        │                                       (düşen grup → tekil yedek)
        ▼
   merge_messages ──► select_window(--last) ──► render TIP 1/2
        │
        ├──► loopdetect.analyze_loop(window) ──► LOOP_BULGULARI.md
        ├──► deliverables.harvest_files ──► DOSYA_LISTESI.md + dosyalar/
        │       (testzip bütünlük + envanter; --filter seçici)
        ├──► githublab.harvest_github ──► REPO_LISTESI.md + repolar/
        │       (varlık testi → dev-guard → sparse → depth1 → zip)
        └──► auditpack.build_audit_input ──► denetim_girdisi.md
                                               (MOD yönlendirme + döngü özeti)
                                   ▼
                       report.build_summary → ozet.json / --json
```

## Ters mühendis API tablosu (Charles + canlı testle doğrulandı)

| Amaç | Çağrı | Not |
|---|---|---|
| Sohbet listesi | `GET /api/v1/chats/?page=N&type=all&channel=zai-web&project_id=none` | Bearer; `--find-title` sayfa sayfa tarar |
| Sohbet ağacı | `GET /api/v1/chats/{id}` | `history.messages{}`: `id`/`parentId`/`currentId`; İÇERİK YOK |
| Mesaj İÇERİĞİ | `POST /api/v1/chats/{id}/messages/batch` gövde `{"ids":[...]}` (30'luk) | `content`, `content_blocks` (text/reasoning/tool_calls), `plan`, `tasklist`, `files` |
| Görev dosyaları | `GET /api/v1/storage/versions/{mesaj_id}/files?prefix=download` (boş prefix → tümü) | assistant mesaj id'si = versionId |
| Dosya indir | `GET /api/v1/storage/versions/{mesaj_id}/file?path=<enc>` | binary; `x-region: overseas` |
| Workspace ağacı | `POST /api/v1/web-dev/workspaces/files/ls-tree` `{"chatId":...}` | web-dev sohbetleri |
| Workspace içeriği | `POST /api/v1/web-dev/workspaces/files/content` `{"chatId","rev":"HEAD","filepath"}` | binary/metin |
| Workspace git | `GET /api/v1/web-dev/workspaces/git/log?chatId=&limit=` | commit listesi |
| **Token yenileme** | `POST /api/v1/auths/refresh` + `Cookie: __Secure-owui_refresh=...` + **`X-WebUI-CSRF: 1`** | yanıt `data.token`, ömür ~3600 sn; Aralık 2026 CSRF koruması |

Not: `X-WebUI-CSRF: 1` z.ai'nin Aralık 2026'da refresh ucuna eklediği
CSRF korumasını aşar (403 `CSRF_HEADER_REQUIRED` aşıldı — canlı doğrulandı;
aynı keşif GLM_Manager'da da belgelenmiştir).

## Tek-dosya üretim hattı

```
tools/build_single.py:
  MANIFEST = [config, security, net, auth, zai_api, tree, render,
              loopdetect, deliverables, githublab, sparse, auditpack,
              report, cli]        # bağımlılık sırası = tanım sırası
  1) modüller sırayla birleştirilir
  2) `from .x import y` paket-içi satırları SÖKÜLÜR (çok satırlı dahil)
     — birleşik dosyada tüm adlar tek küresel ad alanında; stdlib import
     tekrarları zararsızdır
  3) başlık (kullanım özetli docstring) + kuyruk (__main__) eklenir
  4) doğrulama: py_compile + --help + version + PAKET PARİTESİ
```

Kural: `glm_denetci.py` ELLE asla düzenlenmez; kaynak paket + build'dir.
(Modüller arası ad çakışması yasaktır; yeni modül MANIFEST'e sırasıyla girer.)

## Sağlamlık kararları

| Karar | Sebep (kanıt) |
|---|---|
| messages/batch 30'luk + tekil yedek | 30+ kimlikli gruplar ara sıra düşer; tekil retry giderir (canlı) |
| 401/403/404 anında fırlar (retry YOK) | 401 tazeleme fırsatı, 404 "sohbet yok" — kör retry bunları gizler |
| Diğer hatalar 1.2/2.4/3.6s geri çekilme | WAF/geçici darbeler (canlı) |
| ZIP indirme sonrası `testzip` | "indirildi" ≠ "sağlam" — MOD-A bütünlük kanıtı (canlı: 19/19 TEMİZ) |
| Dev-repo guard `--max-repo-mb 512` | 541MB AI_TOOLS + 1431MB reposeninicin klonu saate taşar (canlı: 500 sn'lik tıkanma ölçüldü, guard ile 62,8 sn'ye indi) |
| 403 rate-limit ≠ "repo yok" | Kota tükenmesi var-HAYIR bulgusu ÜRETMEZ; BELİRSİZ + token reçetesi (canlı: bu sandbox IP'si 0/60) |
| Klon zinciri sparse→depth1→codeload-zip | git engelliyse/bayatsa zip kurtarır; yarım klon çöpü temizlenir |
| sohbet_ham.json 0600 + döküm REDAKTÖR | ham veri token içerebilir (GUVENLIK.md) |
| Pencere kuralı yalnız analiz derinliğini sınırlar | TAM döküm her koşumda yazılır — kanıt kaybı yok |

## Performans (canlı, 2026-12-23)

| Koşum | Sonuç | Süre |
|---|---|---|
| Hesap 13: 32 mesaj, liste + 4 repo varlık + 2 klon (75+20 MB) | 2 klon, 2 dev-guard atlama | 62,8 sn |
| Hesap 9: 93 düğüm, liste + `--filter aegis` 24 indirme + 19 zip doğrulama | 19 TEMİZ / 0 BOZUK | 65,1 sn |
| sparse: AI_TOOLS'tan yalnız GLM_Manager | 43 dosya (blob-filtre) | ~9 sn |
| Ünite testleri (offline) | 34/34 PASS | <0,1 sn |
