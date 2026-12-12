# RESUME — HARDCORE_EAT UNPACKER_LAB 30K koşusu

- **Komut:** `python3 gh_hardcore.py --phase run -o results/hardcore_unpacker --workers 24 --tag unpacker`
- **Havuz:** `results/hardcore_unpacker/pool_sample.txt` = 30.000 / 969.1K repo (seed=42, deterministik)
- **DURUM:** KOŞU SÜRÜYOR — 2026-12-12 (PID nohup'lu, log: `results/hardcore_unpacker/full_run.log`)
- **Resume kuralı (SUPERMOD §2):** kesilirse AYNI `-o` diziniyle `--phase run` yeniden
  başlatılır; `repos.ndjson` append-only olduğundan 0 repo yeniden indirilir.

## Ölçülen ara değerler (elle YAZILMADI — full_run.log'dan okundu)

| Nokta | repo/sn | MB/sn | dead | err |
|---|---|---|---|---|
| smoke 100 | 10,6 (ısınma) | 36,5 | 0 | 0 |
| smoke 200 | 12,7 | 35,8 | 0 | 0 |
| run 391/29.7K | 13,0 | 39,6 | 2 | 0 |

Band (§4.2): 12-16 repo/sn — 12,7 ve 13,0 band İÇİNDE.
