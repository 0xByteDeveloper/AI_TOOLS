#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
human_behavior.py — Katman 7 (davranış) aracı.

PROBLEM
-------
Bot tespitcileri fare yoluna bakar: düz çizgi + aniden hedefe oturma +
milisaniyelik tıklama = klasik otomasyon sinyali (Cloudflare Turnstile,
PerimeterX, DataDome davranış skorlamanın büyük kısmını buradan alır).

ÇÖZÜM (bu modül — ghost-cursor + WindMouse fikirlerinin saf-python portu)
-----------------------------------------------------------------------
  human_move(page, x, y)   : 3-nokta bezier eğrisi + overshoot + mikro titreme
  human_click(page, el)    : hamle → tam isabet yerine hafif kayma → tık
  human_type(page, el, s)  : ritimli tuş (bazen duraklama, bazen geri silme)
  human_scroll(page, dy)   : hızlanan/yavaşlayan kaydırma + ara okuma durakları
  human_pause(a, b)        : iki insan eylemi arası rastgele bekleme

Kullanım:
    from human_behavior import humanize_navigate, human_click, human_type
    page = ctx.new_page()
    humanize_navigate(page, "https://site.com", proxy=None)  # git+settle
    human_click(page, page.locator("button.start"))
    human_type(page, page.locator("input.q"), "merhaba dünya")

Bağımsız test:
    python3 human_behavior.py demo    # bezier yolu oluştur, SVG çiz

NOT: Bu modül hiçbir motor bağımlılığı yoktur (sadece playwright Page API).
patchright/camoufox da aynı Page arayüzünü verir → hepsinde çalışır.
"""

import asyncio
import math
import random
import sys

__all__ = [
    "bezier_path", "human_move", "human_click", "human_type",
    "human_scroll", "human_pause", "humanize_navigate", "human_move_to",
]


# --------------------------------------------------------------------------
# Geometri — bezier yolları
# --------------------------------------------------------------------------

def bezier_path(x0, y0, x1, y1, *, n=None, curvature=0.35, jitter=2.0):
    """İnsan fare yolu: 3 kontrol noktalı bezier + overshoot + mikro titreme.

    ghost-cursor'ın "fitts law + overshoot" yaklaşımının saf hali:
      - orta kontrol noktası hedefe dik sapma ile yerleştirilir
      - hız profili ease-out (insan fare yavaşlayarak hedefe oturur)
      - hedefi %60 ihtimalle 3-8px önce aşar (overshoot), sonra geri gelir
    """
    dist = math.hypot(x1 - x0, y1 - y0)
    if n is None:
        n = max(10, min(60, int(dist / 12)))
    n = max(n, 8)

    # overshoot: hedefin arkasına taş, sonra geri dön
    do_over = random.random() < 0.6 and dist > 60
    end_x, end_y = x1, y1
    if do_over:
        ang = math.atan2(y1 - y0, x1 - x0)
        over = random.uniform(4, 10)
        x1, y1 = x1 + math.cos(ang) * over, y1 + math.sin(ang) * over

    # kontrol noktası: dik yönde rastgele sapma
    ang = math.atan2(y1 - y0, x1 - x0)
    perp = ang + (math.pi / 2) * random.choice((-1, 1))
    mid_x = (x0 + x1) / 2 + math.cos(perp) * dist * curvature * \
        random.uniform(0.4, 1.0)
    mid_y = (y0 + y1) / 2 + math.sin(perp) * dist * curvature * \
        random.uniform(0.4, 1.0)

    pts = []
    for i in range(n + 1):
        # ease-out-in karışımı: insan önce hızlanır sonra yavaşlar
        t = i / n
        u = 1 - t
        bx = u * u * x0 + 2 * u * t * mid_x + t * t * x1
        by = u * u * y0 + 2 * u * t * mid_y + t * t * y1
        if random.random() < 0.28:  # mikro titreme
            bx += random.uniform(-jitter, jitter)
            by += random.uniform(-jitter, jitter)
        pts.append((bx, by))
    if do_over:
        pts.append((end_x + random.uniform(-1.5, 1.5),
                    end_y + random.uniform(-1.5, 1.5)))
    return pts


def _step_delay(prev, cur):
    """İki nokta arası gecikme: hız arttıkça adım süresi düşer (insan gibi)."""
    d = math.hypot(cur[0] - prev[0], cur[1] - prev[1])
    base = 0.002 + d * 0.0011
    return base * random.uniform(0.7, 1.6)


async def _raw_move(page, x, y):
    """Playwright CDP mouse hareketi (input event, sayfaya gerçek event)."""
    await page.mouse.move(x, y)


def bezier_path_sync_move(page, x, y, x0=None, y0=None):
    """SYNC bezier fare hamlesi (sync playwright/patchright sayfaları için).

    asyncio.run, sync-playwright'in kendi event-loop'uyla çakışır
    ("cannot be called from a running event loop" — 2026-12-07 canlı);
    bu versiyon bekleme adımlarını time.sleep ile yapar, async yok.
    """
    import time as _t
    if x0 is None or y0 is None:
        x0, y0 = random.randint(50, 400), random.randint(50, 300)
    path = bezier_path(x0, y0, x, y)
    for prev, cur in zip(path, path[1:]):
        page.mouse.move(cur[0], cur[1])
        _t.sleep(_step_delay(prev, cur))


def human_move_sync(page, x, y):
    """human_move'un saf-sync hali (async motor gerektirmeden)."""
    bezier_path_sync_move(page, x, y)


# --------------------------------------------------------------------------
# Public API — motor farkı etmez (playwright Page arayüzü)
# --------------------------------------------------------------------------

async def human_move(page, x, y):
    """(x, y) hedefine insan gibi git. `await`'siz motorlarda sync da çalışır."""
    try:
        pos = await page.evaluate(
            "() => ({x: lastX || 300, y: lastY || 300})")
        x0, y0 = pos["x"], pos["y"]
    except Exception:
        x0, y0 = random.randint(50, 400), random.randint(50, 300)
    path = bezier_path(x0, y0, x, y)
    for prev, cur in zip(path, path[1:]):
        await _raw_move(page, cur[0], cur[1])
        await asyncio.sleep(_step_delay(prev, cur))


async def human_move_to(page, element, *, settle=0.06):
    """Bir locator'ın merkezine insan hamlesi yapar (tıklamaz)."""
    box = await element.bounding_box()
    if not box:
        raise RuntimeError("eleman görünür değil")
    # tam merkez değil — insanlar hafif kaydırmalı tıklar
    tx = box["x"] + box["width"] * random.uniform(0.3, 0.7)
    ty = box["y"] + box["height"] * random.uniform(0.3, 0.7)
    await human_move(page, tx, ty)
    await asyncio.sleep(settle)
    return tx, ty


async def human_click(page, element, *, button="left"):
    """İnsan tıklaması: hamle + küçük durakşama + tık."""
    tx, ty = await human_move_to(page, element)
    await asyncio.sleep(random.uniform(0.04, 0.18))
    await page.mouse.click(tx, ty, button=button)


async def human_type(page, element, text, *, click=True):
    """İnsan yazımı: Weibull-benzeri gecikmeler, ara ara düşünme duraklaması,
    nadiren yanlış tuşa basıp geri silme (her 40 karakterde ~1)."""
    if click:
        await human_click(page, element)
    for ch in text:
        if random.random() < 0.025:  # yanlış tuş
            wrong = chr(ord(ch) + random.choice((-1, 1)))
            await element.press_sequentially(wrong, delay=10)
            await asyncio.sleep(random.uniform(0.15, 0.4))
            for _ in range(len(wrong)):
                await element.press("Backspace")
                await asyncio.sleep(0.05)
        r = random.random()
        delay = (0.055 + random.expovariate(9.5) * 0.11 if r < 0.92
                 else random.uniform(0.25, 0.65))  # düşünme duraklaması
        await element.press_sequentially(ch, delay=1)
        await asyncio.sleep(delay)


async def human_scroll(page, dy, *, steps=None):
    """Hızlanan-yavaşlayan kaydırma + okuma durakları."""
    steps = steps or max(4, min(24, abs(dy) // 90))
    step = dy / steps
    for i in range(steps):
        ease = math.sin((i + 1) / steps * math.pi / 2)
        await page.mouse.wheel(0, step * ease)
        await asyncio.sleep(random.uniform(0.04, 0.14))
    if random.random() < 0.5 and abs(dy) > 600:  # okuma duraklaması
        await asyncio.sleep(random.uniform(0.6, 1.8))


async def human_pause(a=0.35, b=1.4):
    """İki insan eylemi arası rastgele bekleme."""
    await asyncio.sleep(random.uniform(a, b))


async def humanize_navigate(page, url, *, settle=2.0):
    """İnsanlaştırılmış gezinme: sayfa açılır, fare biraz gezinir,
    doğal kaydırma yapar. (Challange sitelerinde 'davranış ısınması')"""
    await page.goto(url, wait_until="domcontentloaded")
    await asyncio.sleep(random.uniform(0.6, 1.3))
    # fareyi gezdir (lastX lastY başlangıç durumunu da sayfaya koy)
    try:
        await page.evaluate(
            "window.lastX=window.lastX||200; window.lastY=window.lastY||200")
    except Exception:
        pass
    try:
        w = page.viewport_size or {"width": 1366, "height": 768}
        for _ in range(random.randint(2, 4)):
            await human_move(page, random.randint(40, w["width"] - 40),
                             random.randint(40, w["height"] - 40))
        await human_scroll(page, random.randint(120, 420))
        await asyncio.sleep(settle)
    except Exception:
        pass


# --------------------------------------------------------------------------
# Sync köprü — stealth_browser Session'ları sync API kullanır
# --------------------------------------------------------------------------

class _SyncRunner:
    """sync_api Page için asyncio köprüsü: sync içinde async davranışı."""

    def __init__(self, page):
        self.page = page
        try:
            self.loop = asyncio.get_event_loop()
            if self.loop.is_running():
                self.loop = None
        except RuntimeError:
            self.loop = None

    def run(self, coro):
        if self.loop:
            return self.loop.run_until_complete(coro)
        return asyncio.run(coro)


class HumanPage:
    """sync playwright/patchright page'i insanlaştırılmış metotlarla sarar.

        hp = HumanPage(page)
        hp.move(300, 200); hp.click(locator); hp.type(locator, "selam")
    """

    def __init__(self, page):
        self.page = page
        self._r = _SyncRunner(page)

    def move(self, x, y):
        self._r.run(human_move(self.page, x, y))

    def move_to(self, element):
        return self._r.run(human_move_to(self.page, element))

    def click(self, element):
        self._r.run(human_click(self.page, element))

    def type(self, element, text):
        self._r.run(human_type(self.page, element, text))

    def scroll(self, dy):
        self._r.run(human_scroll(self.page, dy))

    def navigate(self, url, settle=2.0):
        self._r.run(humanize_navigate(self.page, url, settle=settle))


# --------------------------------------------------------------------------
# Demo: python3 human_behavior.py demo → /tmp/mouse_path.svg
# --------------------------------------------------------------------------

def _demo():
    pts = bezier_path(100, 400, 700, 120)
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="800" height="500">',
           '<rect width="800" height="500" fill="#111"/>']
    svg.append('<polyline points="' + " ".join(f"{x:.0f},{y:.0f}"
              for x, y in pts) +
              '" fill="none" stroke="#4affbd" stroke-width="2"/>')
    for x, y in pts:
        svg.append(f'<circle cx="{x:.0f}" cy="{y:.0f}" r="1.5" '
                   f'fill="#fb5138"/>')
    svg.append('</svg>')
    out = "/tmp/mouse_path.svg"
    with open(out, "w") as f:
        f.write("\n".join(svg))
    print(f"bezier yolu ({len(pts)} nokta) → {out}")
    print("ilk 10 nokta:", [(round(x), round(y)) for x, y in pts[:10]])


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "demo":
        _demo()
    else:
        print(__doc__)
