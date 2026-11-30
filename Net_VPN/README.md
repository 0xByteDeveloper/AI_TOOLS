# Net_VPN

IP/ASN teşhisi ve proxy testi — "bot sanılıyoruz çünkü IP datacenter"probleminin iki adımı.

## Dosyalar

| Dosya | Ne yapar |
|---|---|
| `ip_check.py` | IP / ASN / kuruluş / datacenter-proxy-mobil sınıflandırması (ip-api.com + ipwho.is yedeği) |
| `proxy_test.py` | Proxy listelerini paralel test eder: erişim + çıkış IP + ülke + DC işareti + gecikme |
| `VPN_GUIDE.md` | Bedava VPN/proxy dünyasının dürüst rehberi: WARP+wgcf, wireproxy, ProtonVPN, Hola uyarısı |
| `SKILL.md` | AI ajan talimatı |

## Hızlı kullanım

```bash
python3 ip_check.py                          # nerden çıkıyoruz? DC mi?
python3 ip_check.py --proxy socks5://127.0.0.1:1080   # proxy arkasından görünüm
python3 ip_check.py --json                   # yapılandırılmış

python3 proxy_test.py --file proxies.txt --top 10     # listede çalışanlar
python3 proxy_test.py http://1.2.3.4:8080 socks5://5.6.7.8:1080
python3 proxy_test.py --download p.txt --file p.txt   # bedava listeleri indir + test
python3 proxy_test.py --list                # bilinen liste kaynakları
```

## Örnek çıktı

```
=== IP / ÇIKIŞ GÖRÜNÜMÜ ===
IP        : 47.57.232.232
Konum     : Hong Kong / Hong Kong  (HK)
ASN       : AS45102 Alibaba (US) Technology Co., Ltd.
Datacenter: EVET
SONUÇ: DATACENTER (risk: yüksek)
```

```
=== ÇALIŞANLAR: 1/1 (gecikmeye göre) ===
  #     ms  PROXY                     ÇIKIŞ IP         ÜLKE  TİP
  1     83  http://127.0.0.1:8790     47.57.232.232   Hong  DC
```

## Testler

- `ip_check.py` canlı: Alibaba DC IP doğru teşhis; `--proxy` yolu canlı;
  socks hatası düzgün hata mesajı.
- `proxy_test.py`: canlı mini-proxy ile başarı yolu (1/1, çıkış IP + DC
  sınıflandırma), sahte proxy'lerde hata dağılımı, `--json`.
- 2026-12'de Alibaba DC IP'den 300 bedava proxy canlı test edildi: YouTube
  innertube'u geçen 0. (Gerçekçi beklenti: bedava proxy ≠ engel çözümü.)

## Ayrıca

- Engeli teşhis etmenin bütünü için: `../Net_Stealth/stealth_get.py --check`
- Kurulum rehberi: [`VPN_GUIDE.md`](VPN_GUIDE.md)
