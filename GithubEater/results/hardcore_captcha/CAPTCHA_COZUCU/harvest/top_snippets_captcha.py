# -*- coding: utf-8 -*-
"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek çözücü kodları.
Kaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
def solver():
    import subprocess
    import sys
    import time as _t
    from pathlib import Path

    os.environ.setdefault("PORT", "8877")
    os.environ.setdefault("HOME", "/root")
    os.environ.setdefault("CLOAKBROWSER_CACHE", _CLOAK_DIR)
    os.environ.setdefault("CLOAKBROWSER_CACHE_DIR", _CLOAK_DIR)
    os.environ.setdefault("OMP_NUM_THREADS", "2")
    os.environ.setdefault("ORT_NUM_THREADS", "2")
    os.environ["SOLVER_JOB_DIR"] = _JOBS_MOUNT
    Path(_JOBS_MOUNT).mkdir(parents=True, exist_ok=True)
    # Never set CAPSOLVER_* — full local only
    for k in list(os.environ):
        if k.startswith(("CAPSOLVER", "TWOCAPTCHA", "TWO_CAPTCHA")):
            del os.environ[k]

    try:
        subprocess.Popen(
            ["Xvfb", ":99", "-screen", "0", "1920x1080x24", "-ac"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        for _ in

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
def _is_solved(result: dict) -> bool:
    """The ONE success predicate for every solver type — the single source of truth for
    the injected `solved` field + logs. Token solvers signal via truthy `token`, realpage
    variants via `verify_success`, page-level cookie solvers via `success`/`cf_clearance`;
    a truthy value in ANY of these = solved.
    """
    return bool(result.get("token") or result.get("cf_clearance")
                or result.get("verify_success") or result.get("success"))


def _log_solve(type_: str, sitekey: Optional[str], url: str, result: dict):
    """Push a solve event to the ring buffer."""
    sitekey = sitekey or ""  # cloudflare has no sitekey
    url = url or ""          # self-hosted solvers (aliyun, botguard, ...) carry no url
    solved = _is_solved(result)
    _solve_log.appendleft({
        "type": type_,
        "sitekey": sitekey[:12] + ("..." if l

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
def _log_solve(type_: str, sitekey: Optional[str], url: str, result: dict):
    """Push a solve event to the ring buffer."""
    sitekey = sitekey or ""  # cloudflare has no sitekey
    url = url or ""          # self-hosted solvers (aliyun, botguard, ...) carry no url
    solved = _is_solved(result)
    _solve_log.appendleft({
        "type": type_,
        "sitekey": sitekey[:12] + ("..." if len(sitekey) > 12 else ""),
        "url": url[:60] + ("..." if len(url) > 60 else ""),
        "token": solved,
        "error": result.get("error"),
        "elapsed": result.get("elapsed"),
        "method": result.get("method"),
        "timestamp": time.time(),
        "success": solved and not result.get("error"),
    })


def _assert_public_url(raw: str, field: str):
    """Reject non-http(s) schemes and private/loopback/link-local/reserved hosts.

    Guards the SSRF surface: /solve navigat

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
def _resolve_pool_proxy(req: "SolveRequest") -> Optional[object]:
    """proxy:"pool" → acquire next healthy proxy from the pool (503 if exhausted).
    Returns the acquired _Proxy (or None for direct/custom proxy). Mutates req.proxy."""
    if not (req.proxy or "").strip().lower() == "pool":
        return None
    from solvers.common.proxypool import get_pool
    try:
        p = get_pool().acquire()
    except KeyError as e:
        raise HTTPException(503, str(e))
    req.proxy = p.url
    return p


def _report_pool(req: "SolveRequest", result: dict, acquired):
    """Feed the solve outcome back into pool health + echo proxy_used."""
    if acquired is None:
        return
    from solvers.common.proxypool import get_pool, _mask
    solved = bool(result.get("solved"))
    get_pool().report(acquired.url, solved, error=result.get("error"))
    if not result.get("proxy_used"):

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
async def solve(req: SolveRequest = Body(..., openapi_examples=_SOLVE_EXAMPLES)):
    """Solve any supported captcha and return the token (sync — may hit edge timeouts if >~100s).

    Prefer **POST /solve/async** + **GET /solve/job/{id}** when calling through Cloudflare Workers
    or other proxies with ~100s limits (reCAPTCHA v2 image often 60–120s).
    """
    _precheck(req)
    acquired = _resolve_pool_proxy(req)
    sk = req.sitekey or ""
    log.info("Solve: type=%s sitekey=%s url=%s", req.type, sk[:12], req.url)
    task_id = next(_task_ids)
    _url = req.url or ""
    _solve_current[task_id] = {
        "type": req.type,
        "sitekey": sk[:12] + ("..." if len(sk) > 12 else ""),
        "url": _url[:60] + ("..." if len(_url) > 60 else ""),
        "version": req.version or None,
        "started_at": time.time(),
    }
    try:
        deadline = max(90, int(req.timeout_s or

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
async def solve_async(req: SolveRequest = Body(..., openapi_examples=_SOLVE_EXAMPLES)):
    """Start a solve job. Poll GET /solve/job/{job_id} until status is ready|error.

    Use this path when the HTTP client cannot hold a connection for 1–3 minutes
    (Cloudflare Worker → Modal edge often returns 524 on long sync /solve).

    Job state uses modal.Dict when configured (cross-container); disk is fallback.
    """
    _precheck(req)
    _job_gc()
    job_id = _secrets.token_hex(8)
    _job_put(job_id, {"status": "processing", "started_at": time.time(), "result": None, "error": None})
    sk = req.sitekey or ""
    log.info(
        "Solve async: job=%s type=%s sitekey=%s backend=%s",
        job_id, req.type, sk[:12],
        type(_job_backend).__name__ if _job_backend else "mem/disk",
    )
    asyncio.create_task(_run_job(job_id, req))
    return {"job_id": job_id, "status": "proces

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
async def solve_job(job_id: str):
    j = _job_get(job_id)
    if not j:
        raise HTTPException(404, "job not found or expired")
    out: dict[str, Any] = {
        "job_id": job_id,
        "status": j.get("status"),
        "elapsed": round(time.time() - float(j.get("started_at") or time.time()), 1),
    }
    if j.get("status") == "ready" and j.get("result"):
        out.update(j["result"])
        out["solved"] = True
    elif j.get("status") == "error":
        out["solved"] = False
        out["error"] = j.get("error") or "not solved"
        if isinstance(j.get("result"), dict):
            for k in ("error", "method", "elapsed", "arkose_err", "ready", "mode"):
                if k in j["result"] and k not in out:
                    out[k] = j["result"][k]
    return out


@app.get("/logs", response_model=LogsResponse, tags=["monitoring"],
         operation_id="getLogs",

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
async def solver_status():
    """Per-type online status and the list of in-flight solve tasks."""
    return {
        "services": {t: "online" for t in SUPPORTED},
        "current": list(_solve_current.values()),
    }


# ── Proxy pool management ─────────────────────────────────────────────
@app.get("/pool", tags=["pool"], operation_id="poolStatus",
         dependencies=[Depends(_bearer)],
         summary="Proxy pool status (health, uses, fails — credentials masked)")
async def pool_status():
    from solvers.common.proxypool import get_pool
    return get_pool().status()


@app.post("/pool", tags=["pool"], operation_id="poolAdd",
          dependencies=[Depends(_bearer)],
          summary="Add proxies to the pool (batch, deduped, persisted to proxies.txt)")
async def pool_add(body: dict = Body(..., examples={
    "batch": {"summary": "Paste a block of proxies",
               "v

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
async def solve_akamai(url: str, proxy: str = None, timeout_s: int = 90,
                       pre_actions: list = None, post_fetch: list = None) -> dict:
    """Load an Akamai-fronted URL, drive the bmak sensor until _abck validates,
    and return _abck + everything needed to replay it from the same IP/UA."""
    t0 = time.monotonic()
    async with _solve_lock:
        async with await cloakbrowser.launch_async(**_kwargs(proxy)) as browser:
            page = await browser.new_page()
            try:
                await page.goto(url, wait_until="domcontentloaded", timeout=45000)
                if pre_actions:
                    await run_pre_actions(page, pre_actions)

                # Count the sensor's OWN telemetry POSTs. Calling get_telemetry()
                # only RETURNS the payload — the sensor submits it via its own XHR on
                # an event/timer schedule. Th

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
async def solve_akamai_wre(url: str, proxy: str = None, timeout_s: int = 90,
                           rounds: int = 3, wait_ms: int = 5000) -> dict:
    """Generate + POST a real Akamai sensor for `url` and return a validated _abck.

    Up to 3 attempts with fresh device profiles — Akamai's server-side acceptance
    varies per session even with a byte-accurate sensor.
    """
    t0 = time.monotonic()

    def _fail(error: str) -> dict:
        return {
            "solved": False, "type": "akamai", "token": "", "_abck": None,
            "bm_sz": None, "cookies": None, "method": "wre-sensor",
            "elapsed": round(time.monotonic() - t0, 1), "error": error,
            "user_agent": None,
            "warning": ("_abck is bound to IP + JA3/TLS + User-Agent. Replay ONLY from "
                        "the same IP with this User-Agent over a matching TLS stack."),
        }

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
def detect_gap_x(back_bytes: bytes, shadow_bytes: bytes) -> dict:
    """Detect the gap left-edge x. Detection order:
    1. YOLO ONNX (fast, trained, ~50% single-shot)
    2. VLM (Mistral vision) + cv2 refine (handles AIGC backgrounds)
    3. cv2 Sobel-x template match (fallback, no deps)
    """
    # --- Stage 1: YOLO ---
    try:
        from .gap_yolo import detect_gap_yolo
        y = detect_gap_yolo(back_bytes, shadow_bytes)
        if y is not None:
            geo = _piece_geometry(shadow_bytes)
            if geo:
                y.setdefault("piece_x0", geo["x0"])
                y["piece_w"] = geo["pw"]
                y["slide_dist"] = y["gap_x"] - geo["x0"]
            return y
    except Exception:
        pass

    # --- Stage 2: VLM + cv2 refine ---
    try:
        from .gap_vlm import detect_gap_vlm
        vlm = detect_gap_vlm(back_bytes, shadow_bytes)
        if vlm

# --------------------------------------------------------------------
# KAYNAK: github.com/hudalilsabrina/cf-solver-audio (puan 868.6)
def _detect_gap_cv(back_bytes: bytes, shadow_bytes: bytes) -> dict:
    geo = _piece_geometry(shadow_bytes)
    if geo is None:
        return {"gap_x": 0, "piece_w": 0, "method": "cv2-fail"}
    if not back_bytes:
        return {"gap_x": 0, "piece_w": 0, "method": "cv2-fail"}
    back = cv2.imdecode(np.frombuffer(back_bytes, np.uint8), cv2.IMREAD_COLOR)
    if back is None:
        return {"gap_x": 0, "piece_w": 0, "method": "cv2-fail"}
    y0, y1, x0, pw = geo["y0"], geo["y1"], geo["x0"], geo["pw"]
    alpha = geo["alpha"]

    gray = cv2.cvtColor(back, cv2.COLOR_BGR2GRAY)
    gx = np.abs(cv2.Sobel(gray, cv2.CV_32F, 1, 0, ksize=3))
    shp = _piece_band(alpha, y0, y1, x0, x0 + pw)
    tgx = np.abs(cv2.Sobel(shp, cv2.CV_32F, 1, 0, ksize=3))
    band = gx[y0:y1 + 1, :].astype(np.float32)

    res = cv2.matchTemplate(band, tgx, cv2.TM_CCOEFF_NORMED)
    res[:, :x0 + pw] = -1

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def run_captcha_detect(targets: list[dict[str, Any]]) -> None:
    from camoufox.async_api import AsyncCamoufox

    from scrapper_tool.agent.backends.captcha_dom import detect_challenge_detail

    async with AsyncCamoufox(headless=True, humanize=True) as browser:
        for entry in targets:
            name, url = entry["id"], entry["url"]
            expect = entry.get("expect_kind")
            page = await browser.new_page()
            try:
                await page.goto(url, wait_until="domcontentloaded", timeout=45000)
                await page.wait_for_timeout(6000)
                found = await detect_challenge_detail(page)
                kind = found.kind if found else None
                key = (found.site_key[:24] if found and found.site_key else "-") or "-"
                if kind == expect:
                    record(PASS, name, f"{kind or 'None'}  key={key}")

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def _solve_recaptcha(page: Any, vision: Any) -> bool:
    from scrapper_tool.agent.backends.captcha_dom import click_checkbox, read_response_token
    from scrapper_tool.agent.backends.captcha_vision import solve_grid

    if await click_checkbox(page, "recaptcha-v2", settle_s=6):
        return True
    if vision is None:
        return False
    await solve_grid(page, "recaptcha-v2", vision, settle_s=10, max_rounds=3)
    return bool(await read_response_token(page, "recaptcha-v2"))


_GEETEST_SUCCESS_JS = """
() => {
  const el = document.querySelector('.geetest_success_radar_tip_content');
  if (!el) return false;
  const r = el.getBoundingClientRect(); const s = getComputedStyle(el);
  return r.width > 0 && r.height > 0 && s.display !== 'none'
      && s.visibility !== 'hidden' && (el.innerText || '').trim().length > 0;
}
"""


async def _solve_geetest(page: Any) -> bool:
    "

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def _solve_geetest(page: Any) -> bool:
    """Open the puzzle, drag it, and ask GeeTest — not ourselves — whether it took."""
    from scrapper_tool.agent.backends.captcha_slider import solve_slider

    for selector in (".geetest_radar_btn", ".geetest_btn"):
        element = await page.query_selector(selector)
        if element is not None:
            await element.click()
            break
    for _ in range(12):
        await page.wait_for_timeout(1000)
        if await page.evaluate("() => !!document.querySelector('canvas.geetest_canvas_bg')"):
            break
    else:
        return False
    await solve_slider(page, "geetest")
    await page.wait_for_timeout(5000)
    return bool(await page.evaluate(_GEETEST_SUCCESS_JS))


async def run_captcha_solve(targets: list[dict[str, Any]], attempts: int, model: str) -> None:
    from camoufox.async_api import AsyncCamoufox

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def run_captcha_solve(targets: list[dict[str, Any]], attempts: int, model: str) -> None:
    from camoufox.async_api import AsyncCamoufox

    from scrapper_tool.agent.backends.llm import OpenAICompatBackend, supports_vision

    base_url = "http://127.0.0.1:6543"
    vision: Any = None
    if await supports_vision(model, base_url):
        vision = OpenAICompatBackend(model=model, base_url=base_url)
    else:
        print(f"  (no vision model at {base_url}; grid targets will SKIP)")

    async with AsyncCamoufox(headless=True, humanize=True) as browser:
        for entry in targets:
            name, url, kind = entry["id"], entry.get("url"), entry.get("kind")
            if not url:
                record(SKIP, name, "no target URL — see note in targets.yaml")
                continue
            if kind in {"recaptcha-v2", "hcaptcha"} and vision is None:
                record(

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
def resolve_backend() -> Any:
    """Import and return the cookie backend module, or raise.

    Prefers rookiepy; falls back to an already-present browser_cookie3.
    """
    try:
        import rookiepy  # noqa: PLC0415

        return rookiepy
    except ImportError:
        pass

    from importlib.util import find_spec  # noqa: PLC0415

    try:
        if find_spec("browser_cookie3") is not None:
            import browser_cookie3  # noqa: PLC0415

            return browser_cookie3
    except (ImportError, ValueError):
        pass

    msg = (
        "No browser-cookie backend installed. Install the extra:\n"
        "    pip install 'scrapper-tool[cookies]'\n"
        "\n"
        "rookiepy ships wheels for CPython 3.12 only, so on 3.13+ that builds a\n"
        "Rust extension from source. If you would rather not, run the export from\n"
        "a 3.12 environment - the jar i

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
def is_cf_challenge_body(html: str, status_code: int) -> bool:
    """True when the response looks like a **Cloudflare** challenge page.

    Deliberately Cloudflare-only: Pattern D uses this to decide whether to retry
    with Scrapling's ``solve_cloudflare``, and that solver is CF-specific.
    """
    if status_code in _BLOCK_STATUS_CODES and html and len(html) < _CHALLENGE_BODY_MAX_BYTES:
        return True
    if not html:
        return False
    head = html[:_BODY_SCAN_BYTES].lower()
    return any(sig in head for sig in _CF_CHALLENGE_SIGNATURES)


def is_interstitial(html: str, status_code: int = 200) -> str | None:
    """Return the bot-vendor name if this looks like a challenge page, else None.

    Content-first by design. A block status only counts when the body is *small*
    — a 403 carrying 1.35 MB of real DOM is a served page, not a wall.
    """
    if not html:

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
def landed_on_challenge(requested_url: str, final_url: str, html: str) -> bool:
    """True when a request finished on a page that is asking us to prove we're human.

    Two independent signals, either sufficient, both requiring that the path
    actually changed:

    1. The final path *names* itself a challenge (``/captcha``, ``/sorry/``,
       ``/cdn-cgi/challenge``...). High precision -- no ordinary product route
       looks like this -- so no body evidence is needed.
    2. The path changed and the body is small and says, in words, that it wants
       a human. Small because challenge interstitials are; the phrase list is
       narrow because page furniture is not evidence.

    Returns False for everything else, including every redirect that merely moved
    scheme, host or trailing slash. See :func:`is_interstitial` for the
    body-signature half of this question -- the two a

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
def _resolve_all(host: str) -> tuple[str, ...]:
    """Every address ``host`` resolves to, or ``()`` when it does not resolve."""
    try:
        infos = socket.getaddrinfo(host, None, type=socket.SOCK_STREAM)
    except (OSError, UnicodeError):
        return ()
    seen: list[str] = []
    for info in infos:
        address = info[4][0]
        if isinstance(address, str) and address not in seen:
            seen.append(address)
    return tuple(seen)


async def resolve_and_check(url: str, *, policy: GuardPolicy | None = None) -> GuardVerdict:
    """Full check: classify the literal URL, then classify what its host resolves to.

    Every returned address is classified and **any** disallowed answer refuses
    the URL. A name that resolves to one public and one private address is a
    rebinding attack, not a misconfiguration, so "some answers were fine" is
    not good enough.

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def resolve_and_check(url: str, *, policy: GuardPolicy | None = None) -> GuardVerdict:
    """Full check: classify the literal URL, then classify what its host resolves to.

    Every returned address is classified and **any** disallowed answer refuses
    the URL. A name that resolves to one public and one private address is a
    rebinding attack, not a misconfiguration, so "some answers were fine" is
    not good enough.

    A resolver failure is **allowed**, with ``reason="unresolvable"``. A
    transient DNS blip must not surface as a 403 that reads like a caller
    error: the fetch will fail on its own with a transport error that callers
    already handle, and the per-hop transport check re-runs this at connect
    time. A guard that invents its own flakiness is a guard that gets
    switched off.
    """
    active = policy if policy is not None else guard_policy()
    ve

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
def resolve_obscura_cdp_url(explicit: str | None = None) -> str:
    """Obscura CDP endpoint: explicit arg -> env -> conventional default.

    Public so E1 (Crawl4AI, extract.py) and E2 (browser-use, browse.py) resolve
    it identically — otherwise each would re-hardcode the default and they'd
    drift the first time one changed.
    """
    return explicit or os.environ.get(
        "SCRAPPER_TOOL_AGENT_OBSCURA_CDP_URL", _OBSCURA_DEFAULT_CDP_URL
    )


_OBSCURA_NOT_INSTALLED = (
    "Obscura backend connects to a running Obscura CDP server via Playwright.\n"
    "Install the [llm-agent] extra (brings Playwright): pip install scrapper-tool[llm-agent]\n"
    "Then run the server, e.g.: docker run -p 9222:9222 h4ckf0r0day/obscura serve --stealth\n"
    "and point SCRAPPER_TOOL_AGENT_OBSCURA_CDP_URL at it (default http://127.0.0.1:9222)."
)


class ObscuraBackend:
    """Obscura — Rust

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def resolve_context(pw_browser: Any) -> Any:
    """Return a usable Playwright ``BrowserContext`` from whatever a backend handed us.

    Backends return one of two shapes through ``BrowserHandle.playwright_browser``,
    and callers must not care which:

    * a **Browser** — ``chromium.launch()`` (Patchright), ``connect_over_cdp()``
      (Obscura), or Camoufox in its non-persistent mode.
    * a **BrowserContext** — Camoufox with ``user_data_dir`` set, because
      ``persistent_context=True`` makes it call ``launch_persistent_context()``,
      whose return type is a context. Its own ``__aenter__`` is annotated
      ``Union[Browser, BrowserContext]``, so this is contract, not accident.

    The second case is why this helper exists. A ``BrowserContext`` has neither
    ``.contexts`` nor ``.new_context``, so the obvious
    ``browser.contexts[0] if ... else await browser.new_co

# --------------------------------------------------------------------
# KAYNAK: github.com/valerok/scrapper-tool (puan 574.4)
async def solve(
        self,
        kind: CaptchaKind,
        site_key: str,
        url: str,
        *,
        action: str | None = None,
        extra: dict[str, str] | None = None,
    ) -> str:
        """Return a token that, when injected into the page, satisfies the
        challenge. Raises :class:`CaptchaSolveError` on failure.
        """


# --- Tier 0 — Camoufox auto-pass (no-op) ---------------------------------


class CamoufoxAutoSolver:
    """Tier 0 — relies on Camoufox passing the challenge silently.

    Returns an empty token; the caller waits up to ``settle_s`` seconds
    after navigation for the challenge to clear before moving on.
    Useful only inside a Camoufox session — using it with another
    backend is a no-op.

    The empty-token return is the "I didn't solve, just waited" signal.
    """

    name = "camoufox-auto"
    requires_api_key = False

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def resolve_recipe_endpoint(
        recipe_id: str,
        version: Optional[int] = None,
        rollout_bucket: Optional[int] = None,
        principal: Principal = Depends(require_role("viewer")),
        conn=Depends(get_conn),
    ):
        return service.resolve_recipe(conn, recipe_id, version, rollout_bucket)

    @app.get("/api/v1/recipes/{recipe_id}/versions/{version}")
    def get_recipe_version_endpoint(
        recipe_id: str,
        version: int,
        principal: Principal = Depends(require_role("viewer")),
        conn=Depends(get_conn),
    ):
        return service.resolve_recipe(conn, recipe_id, version)

    @app.get("/api/v1/recipes")
    def list_recipes_endpoint(
        recipe_id: Optional[str] = None,
        principal: Principal = Depends(require_role("viewer")),
        conn=Depends(get_conn),
    ):
        return {"recipes": service.list_recipe_versio

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def hash_token(token: str) -> str:
    return hashlib.sha256(token.encode("utf-8")).hexdigest()


def create_user(conn, name: str, role: str = "operator", actor: str = "system") -> str:
    """新建用户并返回**一次性可见**的明文令牌。"""
    if role not in ROLE_RANK:
        raise WorkError(ErrorClass.PARAM_OUT_OF_RANGE, f"未知角色：{role}")
    user_id = "usr_" + secrets.token_hex(6)
    token = secrets.token_urlsafe(32)
    conn.execute(
        "INSERT INTO users (id, name, role, token_hash, created_at) VALUES (?,?,?,?,?)",
        (user_id, name, role, hash_token(token), now_iso()),
    )
    audit(conn, actor, "user.create", user_id, {"name": name, "role": role})
    return token


def resolve_token(conn, token: str):
    row = conn.execute(
        "SELECT id, name, role FROM users WHERE token_hash = ?", (hash_token(token),)
    ).fetchone()
    if row is None:
        return None
    return Principal(row

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def resolve_token(conn, token: str):
    row = conn.execute(
        "SELECT id, name, role FROM users WHERE token_hash = ?", (hash_token(token),)
    ).fetchone()
    if row is None:
        return None
    return Principal(row["id"], row["name"], row["role"])

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def _resolve_cli_token(conn, args) -> str:
    if args.token:
        return args.token
    row = conn.execute(
        "SELECT id FROM users WHERE role IN ('operator', 'admin') ORDER BY created_at LIMIT 1"
    ).fetchone()
    if row is None:
        raise SystemExit(
            "没有可用用户。请先运行：drama-cloud initdb --admin 管理员"
        )
    # CLI 本地使用：用库里已有的第一个 operator/admin 作为操作主体。
    stored = conn.execute(
        "SELECT token_hash FROM users WHERE id = ?", (row["id"],)
    ).fetchone()
    return _TOKEN_SHORTCUT + stored["token_hash"]


#: CLI 在本地以「首个有权限用户」的身份操作，不需要明文令牌：
#: 用一个只有 CLI 认识的哨兵前缀 + token_hash，绕开明文令牌在终端里的暴露面。
_TOKEN_SHORTCUT = "__local__:"


def _principal_from_token(conn, token: str) -> dict:
    if token.startswith(_TOKEN_SHORTCUT):
        row = conn.execute(
            "SELECT id, name, role FROM users WHERE token_hash = ?",
            (token[len(_TOKEN_SHORTCUT):],)

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def _principal_from_token(conn, token: str) -> dict:
    if token.startswith(_TOKEN_SHORTCUT):
        row = conn.execute(
            "SELECT id, name, role FROM users WHERE token_hash = ?",
            (token[len(_TOKEN_SHORTCUT):],),
        ).fetchone()
    else:
        from .auth import hash_token

        row = conn.execute(
            "SELECT id, name, role FROM users WHERE token_hash = ?", (hash_token(token),)
        ).fetchone()
    if row is None:
        raise SystemExit("令牌无效")
    return {"id": row["id"], "name": row["name"], "role": row["role"]}


def _progress_text(progress: dict) -> str:
    """任务进度摘要：带上了逐帧进度就显示「done/total（百分比）」，否则只有阶段名。

    单位名不在这里猜：`progress.progress` 是工具报上来的原始事件，不同模块的单元不同
    （擦除是帧、编码可能是秒），所以只显示两个计数与比例，不写「帧」这种具体单位。
    """
    stage = str((progress or {}).get("stage", "-"))
    event = (progress or {}).get("progress")
    if not isinstance(event, d

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def detect_rubberband(ffmpeg: str) -> bool:
    """探测 ffmpeg 是否带 rubberband 滤镜（Grove §12.3：rubberband 优先、atempo 兜底）。"""
    result = subprocess.run(
        [ffmpeg, "-hide_banner", "-filters"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False,
    )
    return b"rubberband" in result.stdout


def _load_checkpoint(output_dir: Path, config: dict, log: Callable[[str], None]) -> dict:
    """读 checkpoint；缺失/损坏/配置不一致都视为全新任务（全量重跑）。"""
    fresh = {"schemaVersion": SCHEMA_VERSION, "config": config, "stages": {}}
    path = output_dir / CHECKPOINT_NAME
    if not path.is_file():
        return fresh
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        log("checkpoint.json 读取失败，按全新任务全量重跑")
        return fresh
    if (not isinstance(data, dict) or not isinstance(data.get("config"), dict)
            or not isinstance(da

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def _segment_args(ctx: MediaContext, timeline: dict) -> List[str]:
    """把时间线编译成 filter_complex 的 trim/concat 段。"""
    segments = timeline.get("segments") or [{"input_index": 0, "start": 0.0, "end": None}]
    duration = float(ctx.probe.get("duration") or 0.0)
    pieces_v, pieces_a, filters = [], [], []
    for index, segment in enumerate(segments):
        start = float(segment["start"])
        end = segment["end"]
        end = duration if end is None else float(end)
        label = f"s{index}"
        filters.append(
            f"[{segment['input_index']}:v]trim=start={start}:end={end},setpts=PTS-STARTPTS"
            f",settb=AVTB[{label}v]"
        )
        filters.append(
            f"[{segment['input_index']}:a]atrim=start={start}:end={end},asetpts=PTS-STARTPTS"
            f",asettb=AVTB[{label}a]"
        )
        pieces_v.append(f"[{label}v]")
        pieces_a.append(f"

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def resolve_tool(settings: Optional[Settings]) -> Path:
    """定位 `dossier-inpaint` 可执行文件。

    查找顺序：部署配置 → PATH → 仓库内的 cargo 构建产物。找不到时明确按
    `capability_missing` 失败，而不是静默跳过擦除（那会交付一份「没擦干净」的成品）。
    """
    configured = getattr(settings, "inpaint_bin", None) if settings is not None else None
    candidates: List[Path] = [Path(str(item)) for item in (configured,) if item]
    found = shutil.which("dossier-inpaint")
    if found:
        candidates.append(Path(found))
    root = repo_root()
    candidates.append(root / "target" / "release" / "dossier-inpaint")
    candidates.append(root / "target" / "debug" / "dossier-inpaint")
    for candidate in candidates:
        if candidate.is_file() and os.access(str(candidate), os.X_OK):
            return candidate
    raise WorkError(
        ErrorClass.CAPABILITY_MISSING,
        "找不到 dossier-inpaint 可执行文件；请设置 DRAMA_CLOUD_INPAINT_BIN，"

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def _resolve_render_subtitle(ctx: MediaContext, params: RenderParams) -> Optional[Path]:
    if params.use_asr_subtitle:
        asr = ctx.plan.get("asr") or {}
        path = asr.get("subtitle")
        if not path or not Path(str(path)).is_file():
            raise WorkError(
                ErrorClass.PARAM_OUT_OF_RANGE,
                "use_asr_subtitle=true，但计划里没有 subtitle.asr 产出的字幕；"
                "请把 subtitle.asr 放在 render 之前",
            )
        return Path(str(path))
    if params.subtitles_input_index is not None:
        if params.subtitles_input_index >= len(ctx.inputs):
            raise bad_param(f"subtitles_input_index={params.subtitles_input_index} 超出输入素材范围")
        return Path(ctx.inputs[params.subtitles_input_index])
    return None


def implement_render(ctx: MediaContext, params: RenderParams) -> dict:
    if params.input_index >= len(ctx.inputs):
        raise

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def implement_ocr(ctx: MediaContext, params: OcrParams) -> dict:
    tool = resolve_media_tool(ctx.settings)
    if params.input_index >= len(ctx.inputs):
        raise bad_param(f"input_index={params.input_index} 超出输入素材范围")
    source = Path(ctx.inputs[params.input_index])
    frames_dir = ctx.work_dir / "ocr"
    args = [
        "ocr",
        "--input",
        str(source),
        "--output-dir",
        str(frames_dir),
        "--x",
        str(params.region.x),
        "--y",
        str(params.region.y),
        "--width",
        str(params.region.width),
        "--height",
        str(params.region.height),
        "--interval",
        _format_float(params.interval),
        "--language",
        params.language,
        "--run",
    ]
    result = run_media(tool, args, timeout=params.timeout_seconds)
    if result.returncode != 0:
        raise _failure("dossier-media ocr"

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def resolve_media_tool(settings: Optional[Settings]) -> Path:
    """定位 `dossier-media`；找不到时显式失败并给出构建方式。"""
    configured = getattr(settings, "media_bin", None) if settings is not None else None
    resolved = resolve_binary(configured, "dossier-media")
    if resolved is None:
        raise WorkError(
            ErrorClass.CAPABILITY_MISSING,
            "找不到 dossier-media 可执行文件；请设置 DRAMA_CLOUD_MEDIA_BIN，"
            "或在仓库根目录执行 cargo build --release -p dossier-media",
        )
    return resolved


def probe_media_tool(settings: Optional[Settings]) -> Optional[dict]:
    """跑一次 `dossier-media probe --json`；任何失败都返回 `None`（= 问不出来）。"""
    try:
        tool = resolve_media_tool(settings)
    except WorkError:
        return None
    try:
        result = run([str(tool), "probe", "--json"], timeout=_PROBE_TIMEOUT)
    except WorkError:
        return None
    if result.returncode != 0:

# --------------------------------------------------------------------
# KAYNAK: github.com/lisll/drama-dossier (puan 552.4)
def detect_scenes(ctx: MediaContext, threshold: float, max_seconds: float) -> List[dict]:
    report = ctx.scratch("scene_detect.txt")
    run_checked(
        [
            ctx.ffmpeg,
            "-hide_banner",
            "-nostdin",
            "-t",
            f"{max_seconds:g}",
            "-i",
            str(ctx.primary),
            "-vf",
            f"select='gt(scene,{threshold})',metadata=print:file={report}",
            "-an",
            "-f",
            "null",
            "-",
        ],
        timeout=1800.0,
    )
    text = report.read_text(encoding="utf-8", errors="replace") if report.exists() else ""
    cuts, pending = [], None
    for line in text.splitlines():
        if line.startswith("frame:"):
            pending = None
            for token in line.split():
                if token.startswith("pts_time:"):
                    try:

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
async def solve(
    request_id: Annotated[str, Form()],
    provider: Annotated[str, Form()],
    challenge_type: Annotated[str, Form()],
    background: Annotated[UploadFile, File()],
    piece: Annotated[UploadFile | None, File()] = None,
) -> SolveResult:
    started = time.monotonic()
    background_bytes = await background.read()
    if challenge_type == "ocr":
        estimates = await registry.solve_text(background_bytes)
        value, confidence, consensus = fuse_text(estimates)
        kind = "text"
    elif challenge_type == "slider" and piece is not None:
        estimates = await registry.solve_slider(background_bytes, await piece.read())
        value, confidence, consensus = fuse_offsets(estimates)
        kind = "offset"
    elif challenge_type == "dots":
        estimates = await registry.solve_dots(background_bytes)
        value, confidence, consensus = _points(estima

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def record_captcha_artifact(label: str, image: bytes | None) -> str:
    config = settings()
    directory = config.captcha_diagnostics_dir.strip()
    if not directory or not image:
        return ""
    safe_label = re.sub(r"[^a-z0-9_-]+", "-", label.strip().lower()).strip("-")
    if not safe_label:
        safe_label = "captcha"
    target = Path(directory)
    target.mkdir(parents=True, exist_ok=True, mode=0o700)
    name = f"{safe_label}-{time.time_ns()}-{secrets.token_hex(3)}.png"
    artifact = target / name
    artifact.write_bytes(image)
    artifact.chmod(0o600)
    _prune(target, max(10, config.captcha_diagnostics_max_files))
    return name


def _prune(directory: Path, maximum: int) -> None:
    artifacts = sorted(
        (path for path in directory.glob("*.png") if path.is_file()),
        key=lambda path: path.stat().st_mtime_ns,
        reverse=True,
    )
    for artif

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def current_captcha_policy() -> CaptchaAiPolicy:
    return _current_policy.get() or CaptchaAiPolicy()


class _CaptchaPolicyBinding:
    def __init__(self, policy: CaptchaAiPolicy) -> None:
        self.policy = policy
        self.token: Token[CaptchaAiPolicy | None] | None = None

    def __enter__(self) -> None:
        self.token = _current_policy.set(self.policy)

    def __exit__(
        self,
        exc_type: type[BaseException] | None,
        exc: BaseException | None,
        traceback: TracebackType | None,
    ) -> None:
        if self.token is not None:
            _current_policy.reset(self.token)


def bind_captcha_policy(policy: CaptchaAiPolicy) -> _CaptchaPolicyBinding:
    return _CaptchaPolicyBinding(policy)

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def bind_captcha_policy(policy: CaptchaAiPolicy) -> _CaptchaPolicyBinding:
    return _CaptchaPolicyBinding(policy)

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def _captcha_text_candidate(content: str) -> str | None:
    text = content.strip()
    for pattern in (
        rf"\bCAPTCHA\s*[:=]\s*[`*'\"]*({_CAPTCHA_TEXT})",
        rf"\*\*({_CAPTCHA_TEXT})\*\*",
        rf"`({_CAPTCHA_TEXT})`",
        rf"['\"]({_CAPTCHA_TEXT})['\"]",
        rf":\s*[`*'\"]*({_CAPTCHA_TEXT})[\s`*'\".!?]*$",
    ):
        match = re.search(pattern, text, re.IGNORECASE)
        if match:
            return match.group(1)
    if re.fullmatch(rf"[\s`*'\"]*{_CAPTCHA_TEXT}[\s`*'\"]*", text):
        match = re.search(_CAPTCHA_TEXT, text)
        return match.group(0) if match else None
    return None


class SolverRegistry:
    def __init__(self) -> None:
        self._ddddocr_text = None
        self._ddddocr_slider = None
        self._recognizer = None
        self._model_lock = threading.Lock()
        self._diagnostics = threading.local()

    def visual_diagnost

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
async def solve_text(self, image: bytes) -> list[SolverEstimate]:
        async with lanes.ocr:
            return await asyncio.to_thread(self._solve_text_sync, image)

    async def solve_slider(self, background: bytes, piece: bytes) -> list[SolverEstimate]:
        async with lanes.slider:
            tasks = [
                asyncio.to_thread(self._solve_slider_ddddocr_sync, background, piece),
                asyncio.to_thread(self._solve_slider_opencv_sync, background, piece),
            ]
            results = await asyncio.gather(*tasks, return_exceptions=True)
        estimates = [item for item in results if isinstance(item, SolverEstimate)]
        if self.capabilities()["captcha_recognizer"]["available"]:
            async with lanes.recognizer:
                result = await asyncio.to_thread(self._solve_slider_recognizer_sync, background)
                if result:

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
async def solve_slider(self, background: bytes, piece: bytes) -> list[SolverEstimate]:
        async with lanes.slider:
            tasks = [
                asyncio.to_thread(self._solve_slider_ddddocr_sync, background, piece),
                asyncio.to_thread(self._solve_slider_opencv_sync, background, piece),
            ]
            results = await asyncio.gather(*tasks, return_exceptions=True)
        estimates = [item for item in results if isinstance(item, SolverEstimate)]
        if self.capabilities()["captcha_recognizer"]["available"]:
            async with lanes.recognizer:
                result = await asyncio.to_thread(self._solve_slider_recognizer_sync, background)
                if result:
                    estimates.append(result)
        return estimates

    async def solve_dots(self, image: bytes, color: str = "any") -> list[SolverEstimate]:
        async wi

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
async def solve_dots(self, image: bytes, color: str = "any") -> list[SolverEstimate]:
        async with lanes.ocr:
            estimate = await asyncio.to_thread(self._solve_dots_sync, image, color)
        return [estimate] if estimate else []

    async def solve_tap(self, targets: bytes, panel: bytes) -> list[SolverEstimate]:
        async with lanes.ocr:
            estimate = await asyncio.to_thread(self._solve_tap_sync, targets, panel)
        return [estimate] if estimate else []

    def solve_text_sync(self, image: bytes) -> list[SolverEstimate]:
        return self._solve_text_sync(image)

    def solve_slider_sync(self, background: bytes, piece: bytes) -> list[SolverEstimate]:
        estimates = [
            self._solve_slider_ddddocr_sync(background, piece),
            self._solve_slider_opencv_sync(background, piece),
        ]
        if self.capabilities()["captcha

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
async def solve_tap(self, targets: bytes, panel: bytes) -> list[SolverEstimate]:
        async with lanes.ocr:
            estimate = await asyncio.to_thread(self._solve_tap_sync, targets, panel)
        return [estimate] if estimate else []

    def solve_text_sync(self, image: bytes) -> list[SolverEstimate]:
        return self._solve_text_sync(image)

    def solve_slider_sync(self, background: bytes, piece: bytes) -> list[SolverEstimate]:
        estimates = [
            self._solve_slider_ddddocr_sync(background, piece),
            self._solve_slider_opencv_sync(background, piece),
        ]
        if self.capabilities()["captcha_recognizer"]["available"]:
            estimates.append(self._solve_slider_recognizer_sync(background))
        return [item for item in estimates if item is not None]

    def solve_dots_sync(self, image: bytes, color: str = "any") -> list[SolverEst

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def solve_text_sync(self, image: bytes) -> list[SolverEstimate]:
        return self._solve_text_sync(image)

    def solve_slider_sync(self, background: bytes, piece: bytes) -> list[SolverEstimate]:
        estimates = [
            self._solve_slider_ddddocr_sync(background, piece),
            self._solve_slider_opencv_sync(background, piece),
        ]
        if self.capabilities()["captcha_recognizer"]["available"]:
            estimates.append(self._solve_slider_recognizer_sync(background))
        return [item for item in estimates if item is not None]

    def solve_dots_sync(self, image: bytes, color: str = "any") -> list[SolverEstimate]:
        estimate = self._solve_dots_sync(image, color)
        return [estimate] if estimate else []

    def solve_tap_sync(self, targets: bytes, panel: bytes) -> list[SolverEstimate]:
        estimate = self._solve_tap_sync(targets, pane

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def solve_slider_sync(self, background: bytes, piece: bytes) -> list[SolverEstimate]:
        estimates = [
            self._solve_slider_ddddocr_sync(background, piece),
            self._solve_slider_opencv_sync(background, piece),
        ]
        if self.capabilities()["captcha_recognizer"]["available"]:
            estimates.append(self._solve_slider_recognizer_sync(background))
        return [item for item in estimates if item is not None]

    def solve_dots_sync(self, image: bytes, color: str = "any") -> list[SolverEstimate]:
        estimate = self._solve_dots_sync(image, color)
        return [estimate] if estimate else []

    def solve_tap_sync(self, targets: bytes, panel: bytes) -> list[SolverEstimate]:
        estimate = self._solve_tap_sync(targets, panel)
        return [estimate] if estimate else []

    def solve_visual_points_sync(
        self,
        image: b

# --------------------------------------------------------------------
# KAYNAK: github.com/prodigalgal/any2api (puan 547.0)
def solve_dots_sync(self, image: bytes, color: str = "any") -> list[SolverEstimate]:
        estimate = self._solve_dots_sync(image, color)
        return [estimate] if estimate else []

    def solve_tap_sync(self, targets: bytes, panel: bytes) -> list[SolverEstimate]:
        estimate = self._solve_tap_sync(targets, panel)
        return [estimate] if estimate else []

    def solve_visual_points_sync(
        self,
        image: bytes,
        prompt: str,
        *,
        ai_policy: CaptchaAiPolicy | None = None,
    ) -> SolverEstimate | None:
        content = self._visual_completion_sync(image, prompt, max_tokens=120, ai_policy=ai_policy)
        if not content:
            return None
        try:
            match = re.search(r"POINTS\s*=\s*([0-9.,;\s]+)", content, re.IGNORECASE)
            if not match:
                self._diagnostics.visual = "response_without_points

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _resolve_variables_in_dict(data, resolver):
    """递归解析字典中的动态函数占位符"""
    if isinstance(data, dict):
        return {k: _resolve_variables_in_dict(v, resolver) for k, v in data.items()}
    elif isinstance(data, list):
        return [_resolve_variables_in_dict(item, resolver) for item in data]
    elif isinstance(data, str):
        return resolver.resolve(data)
    else:
        return data

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _resolve_variables_in_dict(self, data, resolver):
        """递归解析字典中的动态函数占位符"""
        if isinstance(data, dict):
            return {k: self._resolve_variables_in_dict(v, resolver) for k, v in data.items()}
        elif isinstance(data, list):
            return [self._resolve_variables_in_dict(item, resolver) for item in data]
        elif isinstance(data, str):
            return resolver.resolve(data)
        else:
            return data


class EnvironmentViewSet(viewsets.ModelViewSet):
    queryset = Environment.objects.all()
    serializer_class = EnvironmentSerializer
    permission_classes = [IsAuthenticated]
    filter_backends = [DjangoFilterBackend]
    filterset_fields = ['scope', 'project', 'is_active']
    ordering = ['-created_at']
    
    def get_queryset(self):
        user = self.request.user
        return Environment.objects.filter(
            models.Q(sc

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _resolve_variables_in_dict(self, data, resolver):
        """递归解析字典中的动态函数占位符"""
        if isinstance(data, dict):
            return {k: self._resolve_variables_in_dict(v, resolver) for k, v in data.items()}
        elif isinstance(data, list):
            return [self._resolve_variables_in_dict(item, resolver) for item in data]
        elif isinstance(data, str):
            return resolver.resolve(data)
        else:
            return data


class TestSuiteRequestViewSet(viewsets.ModelViewSet):
    queryset = TestSuiteRequest.objects.all()
    serializer_class = TestSuiteRequestSerializer
    permission_classes = [IsAuthenticated]
    filter_backends = [DjangoFilterBackend]
    filterset_fields = ['test_suite', 'enabled']
    
    def get_queryset(self):
        user = self.request.user
        return TestSuiteRequest.objects.filter(
            test_suite__project__in=ApiPro

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _resolve_selector(self, step: Dict[str, Any]) -> Any:
        """
        解析选择器
        
        支持的类型:
        - element_id: 从数据库加载元素
        - image: 图片元素
        - pos: 坐标点
        - region: 区域
        """
        # 优先使用 element_id
        element_id = step.get('element_id')
        if element_id:
            return self._resolve_element_by_id(element_id)
        
        selector_type = step.get('selector_type', 'image')
        selector = step.get('selector', '')
        
        if selector_type == 'image':
            # 图片选择器
            if not selector:
                logger.warning(f"图片选择器的 selector 为空，请检查步骤配置: {step.get('name', step.get('type', 'unknown'))}")
                return None
            
            image_scope = step.get('image_scope', 'common')
            image_path = os.path.join(self.image_base_dir, image_scope, selector)
            
            if no

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _resolve_element_by_id(self, element_id: int) -> Any:
        """从数据库加载元素"""
        try:
            from apps.app_automation.models import AppElement
            
            element = AppElement.objects.filter(id=element_id, is_active=True).first()
            if not element:
                logger.warning(f"未找到元素: element_id={element_id}")
                return None
            
            # 记录使用次数
            element.increment_usage()
            
            # 根据元素类型返回选择器
            if element.element_type == 'image':
                image_rel_path = element.config.get('image_path', '')
                if not image_rel_path:
                    logger.warning(f"元素 {element_id} 的 image_path 为空")
                    return None
                
                image_path = os.path.join(self.image_base_dir, image_rel_path)
                
                if not os.path.isf

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _parse_ocr_region(self, step: Dict[str, Any]) -> tuple:
        """
        从步骤配置中解析 OCR 区域坐标 (x1, y1, x2, y2)。
        同时支持 selector 和 ocr_selector 字段名。
        """
        selector = step.get('ocr_selector') or step.get('selector')
        selector_type = step.get('ocr_selector_type') or step.get('selector_type', 'region')
        
        if not selector:
            raise ValueError("断言需要 selector 或 ocr_selector 参数来指定 OCR 区域")
        
        if selector_type != 'region':
            raise ValueError(f"OCR 断言仅支持 selector_type=region，当前: {selector_type}")
        
        if isinstance(selector, str):
            parts = [int(p.strip()) for p in selector.split(',')]
            if len(parts) != 4:
                raise ValueError(f"region 格式错误，需要 4 个值 (x1,y1,x2,y2): {selector}")
            return tuple(parts)
        elif isinstance(selector, (list, tuple)) and len(selector)

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _ocr_recognize_text(self, region: tuple) -> str:
        """OCR 识别指定区域的文本"""
        ocr = self._get_ocr_helper()
        return ocr.recognize_region_text(region)
    
    def _ocr_recognize_number(self, region: tuple) -> int:
        """OCR 识别指定区域的数字（自动去除逗号等格式符号）"""
        ocr = self._get_ocr_helper()
        return ocr.recognize_region_number(region)
    
    def _assert_text(self, step: Dict[str, Any]):
        """文本断言：OCR 识别文本，支持 exact/contains/regex 匹配"""
        if not OCR_AVAILABLE:
            raise RuntimeError("文本断言需要 OCR 支持，请安装 easyocr")
        
        region = self._parse_ocr_region(step)
        expected = step.get('expected', '')
        match_mode = step.get('match_mode', 'contains')
        
        actual_text = self._ocr_recognize_text(region)
        
        if match_mode == 'exact':
            passed = actual_text == expected
        elif match_mode == 'c

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _ocr_recognize_number(self, region: tuple) -> int:
        """OCR 识别指定区域的数字（自动去除逗号等格式符号）"""
        ocr = self._get_ocr_helper()
        return ocr.recognize_region_number(region)
    
    def _assert_text(self, step: Dict[str, Any]):
        """文本断言：OCR 识别文本，支持 exact/contains/regex 匹配"""
        if not OCR_AVAILABLE:
            raise RuntimeError("文本断言需要 OCR 支持，请安装 easyocr")
        
        region = self._parse_ocr_region(step)
        expected = step.get('expected', '')
        match_mode = step.get('match_mode', 'contains')
        
        actual_text = self._ocr_recognize_text(region)
        
        if match_mode == 'exact':
            passed = actual_text == expected
        elif match_mode == 'contains':
            passed = expected in actual_text
        elif match_mode == 'regex':
            passed = re.search(expected, actual_text) is not None
        else:

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def _get_ocr_helper(self):
        """获取或创建 OCR Helper 实例"""
        if self._ocr_helper is None:
            if not OCR_AVAILABLE:
                raise RuntimeError("OCR 功能不可用，请安装: pip install easyocr opencv-python")
            self._ocr_helper = get_ocr_helper(languages=['en'], use_gpu=False)
        return self._ocr_helper
    
    
    def _action_foreach_assert(self, step: Dict[str, Any]):
        """循环点击断言（OCR）"""
        if not OCR_AVAILABLE:
            logger.warning("foreach_assert 需要 OCR 支持，请安装 easyocr")
            return
        
        try:
            # 从 config 中获取配置
            config = step.get('config', {})
            
            # 解析参数
            expected_list = config.get('expected_list', [])
            max_loops = config.get('max_loops', 5)
            interval = config.get('interval', 0.5)
            timeout = config.get('timeout', 5)
            match_

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def get_easyocr_reader(cls, languages=None, use_gpu=False):
        """
        获取或创建EasyOCR reader实例（延迟初始化，单例模式）
        
        Args:
            languages: 识别语言列表
            use_gpu: 是否使用 GPU
            
        Returns:
            easyocr.Reader 实例
        """
        if not EASYOCR_AVAILABLE:
            raise ImportError("EasyOCR 未安装，请运行: pip install easyocr")
        
        if cls._easyocr_reader is None:
            try:
                languages = languages or ['en']
                logger.info(f"初始化 EasyOCR reader (语言: {languages}, GPU: {use_gpu})...")
                logger.info("首次使用会下载模型，可能需要一些时间")
                cls._easyocr_reader = easyocr.Reader(languages, gpu=use_gpu)
                logger.info("EasyOCR reader 初始化完成")
            except Exception as e:
                logger.error(f"EasyOCR 初始化失败: {e}")
                raise
        return cls._easyocr_reade

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def recognize_text(self, img, min_confidence=0.3, use_cache=True) -> str:
        """
        识别图片中的文本
        
        Args:
            img: PIL Image 对象
            min_confidence: 最小置信度阈值
            use_cache: 是否使用缓存
            
        Returns:
            识别出的文本字符串
        """
        if not EASYOCR_AVAILABLE:
            logger.error("EasyOCR 未安装，无法进行文字识别")
            return ""
        
        # 检查缓存
        img_hash = None
        cache_key = None
        if use_cache:
            img_hash = self._get_image_hash(img)
            cache_key = (img_hash,)  # 简化的缓存键
            if cache_key in self._ocr_cache:
                result, timestamp = self._ocr_cache[cache_key]
                if time.time() - timestamp < self._cache_ttl:
                    logger.debug(f"使用缓存 OCR 结果: {result}")
                    return result
        
        try:
            reader = self.get_

# --------------------------------------------------------------------
# KAYNAK: github.com/zhengguofu/zxtextai (puan 515.8)
def recognize_number(self, img, allow_comma=True, use_cache=True) -> int:
        """
        识别图片中的数字
        
        Args:
            img: PIL Image 对象
            allow_comma: 是否允许逗号分隔符
            use_cache: 是否使用缓存
            
        Returns:
            识别出的数字（整数）
        """
        text = self.recognize_text(img, use_cache=use_cache)
        
        # 常见字符替换
        text = text.replace('o', '0').replace('O', '0')  # o/O -> 0
        text = text.replace('l', '1').replace('I', '1')  # l/I -> 1
        text = text.replace('?', '1')  # ? -> 1
        
        # 提取数字和逗号
        if allow_comma:
            digits = ''.join(filter(lambda x: x.isdigit() or x == ',', text))
            digits = digits.replace(',', '')
        else:
            digits = ''.join(filter(str.isdigit, text))
        
        try:
            number = int(digits) if digits else 0
            logger.info

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def solve_captcha(
    *,
    mode: str,
    proxy: StickyProxy,
    api_key: str = "",
    page_url: str | None = None,
    sitekey: str | None = None,
    debug_dir: str | None = None,
    user_agent: str | None = None,
) -> CaptchaSolution:
    """Dispatch captcha solve. Default path is CapSolver HTTP + proxy (docs-aligned v2)."""
    mode = (mode or "proxy").strip().lower()
    page_url = page_url or config.RECAPTCHA_PAGE_URL
    sitekey = sitekey or config.RECAPTCHA_SITEKEY
    key = api_key or config.CAPSOLVER_API_KEY
    # Force CapSolver UA to a curl_cffi-known Chrome so enroll TLS can match the token.
    forced_ua = (user_agent if user_agent is not None else config.REGBOT_CAPTCHA_USER_AGENT) or None
    if forced_ua is not None:
        forced_ua = forced_ua.strip() or None

    if mode in {"playwright", "browser", "extension"}:
        from .browser import solve_recaptcha_play

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def solve_recaptcha_manual(*, website_url: str, website_key: str) -> CaptchaSolution:
    print(
        "\n=== reCAPTCHA v2 (manual) ===\n"
        f"1. Open: {website_url}\n"
        f"2. Sitekey: {website_key}\n"
        "3. Solve checkbox and paste g-recaptcha-response\n",
        flush=True,
    )
    while True:
        token = input("Paste reCAPTCHA token: ").strip()
        if len(token) >= 100:
            return CaptchaSolution(token=token, task_type="manual")
        print(f"Token too short ({len(token)}). Try again.", flush=True)


def solve_recaptcha_v2(
    *,
    api_key: str,
    website_url: str,
    website_key: str,
    proxy: StickyProxy | None = None,
    mode: CaptchaMode | str = "proxy",
    poll_timeout_s: int = 120,
    is_invisible: bool = False,
    is_session: bool | None = None,
    proxy_formats: list[ProxyFormat] | None = None,
    user_agent: str | None =

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def solve_recaptcha_v2(
    *,
    api_key: str,
    website_url: str,
    website_key: str,
    proxy: StickyProxy | None = None,
    mode: CaptchaMode | str = "proxy",
    poll_timeout_s: int = 120,
    is_invisible: bool = False,
    is_session: bool | None = None,
    proxy_formats: list[ProxyFormat] | None = None,
    user_agent: str | None = None,
) -> CaptchaSolution:
    """Solve reCAPTCHA v2 per CapSolver docs; returns full solution (token + UA/cookies)."""
    if not website_key.strip():
        raise CapsolverError("reCAPTCHA sitekey is required")

    if mode in {"manual", "stdin"}:
        return solve_recaptcha_manual(website_url=website_url, website_key=website_key)

    if not api_key.strip():
        raise CapsolverError("CAPSOLVER_API_KEY is required")

    if is_session is None:
        is_session = config.REGBOT_CAPTCHA_IS_SESSION

    mode_n: CaptchaMode = "proxyless

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def solve_recaptcha_v2_with_proxy(
    *,
    api_key: str,
    website_url: str,
    website_key: str,
    proxy: StickyProxy,
    poll_timeout_s: int = 120,
    is_invisible: bool = False,
) -> CaptchaSolution:
    return solve_recaptcha_v2(
        api_key=api_key,
        website_url=website_url,
        website_key=website_key,
        proxy=proxy,
        mode="proxy",
        poll_timeout_s=poll_timeout_s,
        is_invisible=is_invisible,
    )

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def _read_token(page: object) -> str:
    token = page.evaluate(
        """() => {
          const areas = [
            ...document.querySelectorAll('textarea[name="g-recaptcha-response"]'),
            ...document.querySelectorAll('#g-recaptcha-response'),
          ];
          for (const el of areas) {
            const v = (el.value || '').trim();
            if (v.length > 50) return v;
          }
          try {
            if (window.grecaptcha && typeof window.grecaptcha.getResponse === 'function') {
              const r = window.grecaptcha.getResponse();
              if (r && r.length > 50) return r;
            }
          } catch (e) {}
          return '';
        }"""
    )
    return str(token or "").strip()


def _inject_token(page: object, token: str) -> None:
    """Fill g-recaptcha-response from CapSolver HTTP fallback."""
    page.evaluate(
        """(token) => {

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def _inject_token(page: object, token: str) -> None:
    """Fill g-recaptcha-response from CapSolver HTTP fallback."""
    page.evaluate(
        """(token) => {
          const areas = [
            ...document.querySelectorAll('textarea[name="g-recaptcha-response"]'),
            ...document.querySelectorAll('#g-recaptcha-response'),
          ];
          for (const el of areas) {
            el.value = token;
            el.innerHTML = token;
            el.style.display = 'block';
          }
          try {
            if (window.grecaptcha) {
              window.grecaptcha.getResponse = () => token;
            }
          } catch (e) {}
          if (typeof window.captchaSolvedCallback === 'function') {
            try { window.captchaSolvedCallback(); } catch (e) {}
          }
          window.__regbotCaptchaSolved = true;
        }""",
        token,
    )


def _page_user_ag

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def _ensure_recaptcha_widget(page: object, sitekey: str) -> None:
    page.evaluate(
        """async (sitekey) => {
          const existing = document.querySelector('.g-recaptcha, iframe[src*="recaptcha"]');
          if (existing) return 'present';

          let box = document.getElementById('regbot-recaptcha');
          if (!box) {
            box = document.createElement('div');
            box.id = 'regbot-recaptcha';
            box.className = 'g-recaptcha';
            box.setAttribute('data-sitekey', sitekey);
            box.setAttribute('data-callback', 'captchaSolvedCallback');
            box.style.cssText = 'position:fixed;z-index:2147483647;top:20px;left:20px;background:#fff;padding:12px;';
            document.body.appendChild(box);
          }

          const loadScript = () => new Promise((resolve, reject) => {
            if (window.grecaptcha && window.grecaptcha.

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def _click_recaptcha_checkbox(page: object) -> None:
    try:
        anchor = page.frame_locator('iframe[src*="recaptcha"][src*="anchor"]').first
        anchor.locator("#recaptcha-anchor, .recaptcha-checkbox").click(timeout=5000)
        logger.info("Clicked reCAPTCHA checkbox")
    except Exception as error:
        logger.info("Checkbox click skipped: %s", error)


def _wait_for_token(
    page: object,
    *,
    sitekey: str,
    started: float,
    timeout_s: float,
    proxy_label: str,
    browser_ua: str,
    debug_path: Path | None,
    click_if_stuck: bool = False,
) -> CaptchaSolution:
    deadline = started + timeout_s
    last_log = 0.0
    last_shot = started
    did_late_click = False
    while time.time() < deadline:
        token = _read_token(page)
        if len(token) >= _MIN_TOKEN_LEN:
            page_ua = _page_user_agent(page) or browser_ua
            elapsed =

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def _wait_for_token(
    page: object,
    *,
    sitekey: str,
    started: float,
    timeout_s: float,
    proxy_label: str,
    browser_ua: str,
    debug_path: Path | None,
    click_if_stuck: bool = False,
) -> CaptchaSolution:
    deadline = started + timeout_s
    last_log = 0.0
    last_shot = started
    did_late_click = False
    while time.time() < deadline:
        token = _read_token(page)
        if len(token) >= _MIN_TOKEN_LEN:
            page_ua = _page_user_agent(page) or browser_ua
            elapsed = time.time() - started
            logger.info(
                "Playwright CapSolver token ok (len=%s elapsed=%.1fs proxy=%s ua=%s)",
                len(token),
                elapsed,
                proxy_label,
                (page_ua or "")[:72],
            )
            return CaptchaSolution(
                token=token,
                user_agent=page_ua,

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def solve_recaptcha_playwright(
    *,
    proxy: StickyProxy,
    api_key: str,
    page_url: str | None = None,
    sitekey: str | None = None,
    timeout_s: float | None = None,
    debug_dir: Path | str | None = None,
    browser_via_proxy: bool | None = None,
) -> CaptchaSolution:
    """Solve flysas reCAPTCHA v2 in Chromium + CapSolver extension.

    Default path: synthetic origin page + extension ``token`` mode (API inject).
    On Denied boarding of real SPA, switches to synthetic. Optional HTTP inject fallback.
    """
    try:
        from playwright.sync_api import sync_playwright
    except ImportError as error:
        raise BrowserCaptchaError(
            "Playwright not installed. Run: uv sync --extra browser && uv run playwright install chromium"
        ) from error

    page_url = page_url or config.RECAPTCHA_PAGE_URL
    sitekey = sitekey or config.RECAPTCHA_SITEKEY

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def playwright_solve_and_enroll(
    *,
    proxy: StickyProxy,
    api_key: str,
    enrollment_body: dict[str, Any],
    enroll_url: str | None = None,
    page_url: str | None = None,
    sitekey: str | None = None,
    timeout_s: float | None = None,
    debug_dir: Path | str | None = None,
    browser_via_proxy: bool | None = None,
) -> BrowserEnrollResult:
    """Solve reCAPTCHA in Playwright then POST enrollment from the same browser.

    Layer C: captcha + enroll share Chromium/proxy/cookies (manual success path).
    ``enrollment_body`` must match SAS enroll JSON except ``captcha`` (filled here).
    """
    try:
        from playwright.sync_api import sync_playwright
    except ImportError as error:
        raise BrowserCaptchaError(
            "Playwright not installed. Run: uv sync --extra browser && uv run playwright install chromium"
        ) from error

    page_url = p

# --------------------------------------------------------------------
# KAYNAK: github.com/stemnic/sas_regbot (puan 515.3)
def obtain_token() -> CaptchaSolution:
                if synthetic_first:
                    _open_synthetic_origin(page, page_url=page_url, sitekey=sitekey)
                else:
                    loaded = False
                    hard_blocked = False
                    for url in (page_url, config.REGBOT_ORIGIN + "/en/"):
                        try:
                            page.goto(url, wait_until="domcontentloaded", timeout=90_000)
                            loaded = True
                        except Exception as error:
                            logger.warning("goto %s: %s", url, error)
                            continue
                        page.wait_for_timeout(2000)
                        if _page_hard_blocked(page):
                            hard_blocked = True
                            _save_debug(page, debug_path, "denied-boarding")

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve(
        self,
        type: str,
        site_key: Optional[str] = None,
        url: Optional[str] = None,
        image: Optional[bytes] = None,
        proxy: Optional[Dict[str, Any]] = None,
        **kwargs: Any,
    ) -> CaptchaSolution:
        """Solve a CAPTCHA.

        Args:
            type: CAPTCHA type string (e.g., "recaptcha_v2", "hcaptcha").
            site_key: CAPTCHA site key.
            url: Page URL.
            image: Image bytes for text/math CAPTCHAs.
            proxy: Optional proxy dict.
            **kwargs: Extra parameters.

        Returns:
            CaptchaSolution with the result.
        """
        captcha_type = CaptchaType(type)
        proxy_config = ProxyConfig(**proxy) if proxy else None

        challenge = CaptchaChallenge(
            type=captcha_type,
            site_key=site_key,
            url=url,
            ima

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def auto_solve(
        self,
        url: Optional[str] = None,
        html: Optional[str] = None,
        screenshot: Optional[bytes] = None,
        site_key: Optional[str] = None,
        proxy: Optional[Dict[str, Any]] = None,
        **kwargs: Any,
    ) -> CaptchaSolution:
        """Auto-detect and solve a CAPTCHA.

        Args:
            url: Page URL.
            html: Page HTML.
            screenshot: Screenshot image bytes.
            site_key: CAPTCHA site key.
            proxy: Optional proxy dict.
            **kwargs: Extra parameters.

        Returns:
            CaptchaSolution with the result.
        """
        proxy_config = ProxyConfig(**proxy) if proxy else None

        return await self.engine.solve_auto(
            site_key=site_key,
            url=url,
            html=html,
            image_data=screenshot,
            proxy=proxy_config,

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def detect(
        self,
        url: Optional[str] = None,
        html: Optional[str] = None,
        screenshot: Optional[bytes] = None,
    ) -> dict:
        """Detect CAPTCHA type.

        Args:
            url: Page URL.
            html: Page HTML.
            screenshot: Screenshot bytes.

        Returns:
            Dict with detected types and confidence.
        """
        result = await self.engine.detect(
            url=url, html=html, image_data=screenshot
        )
        return {
            "detected_types": [t.value for t in result.detected_types],
            "primary_type": result.primary_type.value if result.primary_type else None,
            "confidence": result.confidence,
            "details": result.details,
        }

    def stats(self) -> dict:
        """Get solving statistics."""
        return self.engine.stats.get_stats().model_dump()

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve_recaptcha(
        self,
        task_type: str,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve reCAPTCHA via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": task_type,
            "websiteURL": task_data.get("websiteURL", ""),
            "websiteKey": task_data.get("websiteKey", ""),
        }

        if "enterprisePayload" in task_data:
            task["enterprisePayload"] = task_data["enterprisePayload"]

        self._add_proxy(task, proxy)
        return await self._create_and_poll(task)

    async def solve_hcaptcha(
        self,
        task_type: str,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve hCaptcha via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "HCaptchaTaskPro

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve_hcaptcha(
        self,
        task_type: str,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve hCaptcha via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "HCaptchaTaskProxyless",
            "websiteURL": task_data.get("websiteURL", ""),
            "websiteKey": task_data.get("websiteKey", ""),
        }

        if "data" in task_data:
            task["data"] = task_data["data"]

        self._add_proxy(task, proxy)
        return await self._create_and_poll(task)

    async def solve_turnstile(
        self,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve Turnstile via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "TurnstileTaskProxyless",
            "websiteURL": task_data.get

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve_turnstile(
        self,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve Turnstile via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "TurnstileTaskProxyless",
            "websiteURL": task_data.get("websiteURL", ""),
            "websiteKey": task_data.get("websiteKey", ""),
        }
        self._add_proxy(task, proxy)
        return await self._create_and_poll(task)

    async def solve_funcaptcha(
        self,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve FunCAPTCHA via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "FunCaptchaTaskProxyless",
            "websiteURL": task_data.get("websiteURL", ""),
            "websitePublicKey": task_data.get("websitePublicKey", ""),

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve_funcaptcha(
        self,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve FunCAPTCHA via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "FunCaptchaTaskProxyless",
            "websiteURL": task_data.get("websiteURL", ""),
            "websitePublicKey": task_data.get("websitePublicKey", ""),
        }
        if "funcaptchaApiJssubdomain" in task_data:
            task["funcaptchaApiJssubdomain"] = task_data["funcaptchaApiJssubdomain"]

        self._add_proxy(task, proxy)
        return await self._create_and_poll(task)

    async def solve_geetest(
        self,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve GeeTest via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "GeeTestTaskProx

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve_geetest(
        self,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | None:
        """Solve GeeTest via Anti-Captcha."""
        task: Dict[str, Any] = {
            "type": "GeeTestTaskProxyless",
            "websiteURL": task_data.get("websiteURL", ""),
            "gt": task_data.get("gt", ""),
        }
        if "challenge" in task_data:
            task["challenge"] = task_data["challenge"]
        self._add_proxy(task, proxy)
        return await self._create_and_poll(task)

    def _add_proxy(
        self, task: Dict[str, Any], proxy: Optional[ProxyConfig]
    ) -> None:
        """Add proxy to task if provided."""
        if proxy:
            task["proxyType"] = proxy.protocol
            task["proxyAddress"] = proxy.host
            task["proxyPort"] = proxy.port
            if proxy.username:

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def _do_solve() -> str | None:
            async with httpx.AsyncClient(timeout=30.0) as client:
                # Create task
                payload = {
                    "clientKey": self.api_key,
                    "task": task,
                }
                resp = await client.post(
                    f"{self.base_url}/createTask",
                    json=payload,
                )
                resp.raise_for_status()
                data = resp.json()

                if data.get("errorId", 0) != 0:
                    error = data.get("errorDescription", "Unknown error")
                    raise RuntimeError(f"Anti-Captcha error: {error}")

                task_id = data.get("taskId")
                if not task_id:
                    raise RuntimeError("No taskId returned")

                # Poll
                return await self._poll_result(client,

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def solve_task(
        self,
        task_type: str,
        task_data: Dict[str, Any],
        proxy: Optional[ProxyConfig] = None,
    ) -> str | Dict[str, Any] | None:
        """Create a task and poll for the result.

        Args:
            task_type: The task type (e.g., "ReCaptchaV2Task").
            task_data: Task-specific data.
            proxy: Optional proxy configuration.

        Returns:
            Solution string or dict, or None on failure.
        """
        if not self.api_key:
            raise RuntimeError("CapSolver API key not configured")

        # Build task
        task: Dict[str, Any] = {
            "type": task_type,
            **task_data,
        }

        if proxy:
            task["proxyType"] = proxy.protocol
            task["proxyAddress"] = proxy.host
            task["proxyPort"] = proxy.port
            if proxy.username:

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
async def _do_solve() -> str | Dict[str, Any] | None:
            async with httpx.AsyncClient(timeout=30.0) as client:
                # Create task
                resp = await client.post(
                    f"{self.base_url}/createTask",
                    json=payload,
                )
                resp.raise_for_status()
                data = resp.json()

                if data.get("errorId", 0) != 0:
                    error_msg = data.get("errorDescription", "Unknown error")
                    raise RuntimeError(f"CapSolver error: {error_msg}")

                task_id = data.get("taskId")
                if not task_id:
                    raise RuntimeError("No taskId returned from CapSolver")

                # Poll for result
                return await self._poll_result(client, task_id)

        return await retry_with_backoff(
            _do_solve,

# --------------------------------------------------------------------
# KAYNAK: github.com/atum246/decaptcha (puan 514.6)
def solve_text_tesseract(
        self,
        image: Image.Image,
        psm: int = 7,
        whitelist: Optional[str] = None,
    ) -> str | None:
        """Solve text CAPTCHA using Tesseract OCR.

        Args:
            image: PIL Image.
            psm: Tesseract page segmentation mode.
            whitelist: Character whitelist.

        Returns:
            Recognized text or None.
        """
        try:
            import pytesseract
        except ImportError:
            logger.warning("pytesseract not installed")
            return None

        try:
            processed = preprocess_for_ocr(
                image,
                grayscale=True,
                denoise=True,
                threshold=True,
                enhance_contrast=True,
                contrast_factor=2.0,
                resize_factor=2.0,
            )

            config_str = f"--psm

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def train_all_models(self, data_csv, model_dir='models'):
        df = pd.read_csv(data_csv)
        if 'url' not in df.columns or 'label' not in df.columns:
            raise ValueError('CSV must contain url and label columns')

        X = pd.DataFrame([extract_url_features(url) for url in df['url']])
        y = df['label'].astype(int)

        X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)

        # Random Forest
        print('Training Random Forest...')
        rf_pipeline = Pipeline([
            ('scaler', StandardScaler()),
            ('clf', RandomForestClassifier(n_estimators=100, random_state=42))
        ])
        rf_pipeline.fit(X_train, y_train)
        rf_pred = rf_pipeline.predict(X_test)
        rf_metrics = compute_metrics(y_test, rf_pred)
        print(f'Random Forest metrics: {rf_metrics}')
        self.models['random

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def predict_ensemble(self, url, model_dir='models'):
        features = extract_url_features(url)
        X = [list(features.values())]

        predictions = {}
        for model_name in ['random_forest', 'decision_tree', 'svm', 'xgboost']:
            try:
                model = joblib.load(f'{model_dir}/{model_name.replace("_", "").lower()}_model.joblib')
                pred = model.predict(X)[0]
                proba = model.predict_proba(X)[0].max() if hasattr(model, 'predict_proba') else 0.5
                predictions[model_name] = {
                    'prediction': int(pred),
                    'confidence': float(proba)
                }
            except Exception as e:
                print(f'Error with {model_name}: {e}')

        # Ensemble: average predictions
        if predictions:
            avg_pred = sum(p['prediction'] for p in predictions.values()) / len(pr

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def train_ensemble_models(data_csv, output_dir='models'):
    df = pd.read_csv(data_csv)
    if 'url' not in df.columns or 'label' not in df.columns:
        raise ValueError('CSV must contain url and label columns')

    X = pd.DataFrame([extract_url_features(url) for url in df['url']])
    y = df['label'].astype(int)

    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)

    ensemble = MultiClassifierEnsemble({
        'random_forest': build_random_forest_classifier(n_estimators=100),
        'svm': build_svm_classifier(kernel='rbf'),
        'decision_tree': build_decision_tree_classifier(max_depth=10),
    })

    ensemble.train_all(X_train, y_train)

    from sklearn.metrics import accuracy_score, precision_score, recall_score, f1_score
    X_test_list = X_test.values.tolist()
    predictions = [ensemble.predict_ensemble([x])[0] for x in X_te

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def train_classifier(data_csv, model_path=MODEL_PATH):
    df = pd.read_csv(data_csv)
    if 'url' not in df.columns or 'label' not in df.columns:
        raise ValueError('CSV must contain url and label columns')

    X = pd.DataFrame([extract_url_features(url) for url in df['url']])
    y = df['label'].astype(int)

    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)

    pipeline = Pipeline([
        ('scaler', StandardScaler()),
        ('clf', RandomForestClassifier(n_estimators=100, random_state=42))
    ])
    pipeline.fit(X_train, y_train)

    y_pred = pipeline.predict(X_test)
    metrics = compute_metrics(y_test, y_pred)
    print('Validation metrics:', metrics)

    joblib.dump(pipeline, model_path)
    print('Model saved to', model_path)
    return pipeline, metrics


def predict_url(model_path, url):
    pipeline = joblib.load(model_p

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def predict_url(model_path, url):
    pipeline = joblib.load(model_path)
    features = extract_url_features(url)
    prediction = pipeline.predict([list(features.values())])[0]
    score = pipeline.predict_proba([list(features.values())])[0].max()
    return int(prediction), float(score)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--data_csv', help='CSV path with url,label columns')
    parser.add_argument('--predict', help='URL to score with the trained model')
    parser.add_argument('--model_path', default=MODEL_PATH)
    args = parser.parse_args()

    if args.data_csv:
        train_classifier(args.data_csv, args.model_path)
    elif args.predict:
        label, score = predict_url(args.model_path, args.predict)
        print('Prediction:', label)
        print('Risk score:', score)
    else:
        parser.print_help()

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def detect_qr_codes_from_image(image_path):
    image = cv2.imread(image_path)
    if image is None:
        raise FileNotFoundError(f'Image not found: {image_path}')

    decoded_objects = pyzbar.decode(image)
    results = []
    for obj in decoded_objects:
        data = obj.data.decode('utf-8')
        results.append({
            'type': obj.type,
            'data': data,
            'rect': obj.rect,
        })
    return results


def scan_live_camera(camera_id=0):
    cap = cv2.VideoCapture(camera_id)
    if not cap.isOpened():
        raise RuntimeError('Camera could not be opened')

    print('Press q to exit')
    while True:
        ret, frame = cap.read()
        if not ret:
            break

        decoded_objects = pyzbar.decode(frame)
        for obj in decoded_objects:
            text = obj.data.decode('utf-8')
            x, y, w, h = obj.rect
            cv2.rectan

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def test_detect_qr_code_import():
    assert callable(detect_qr_codes_from_image)

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def train_pipeline(dataset_path: str, results_dir: str, epochs: int, batch_size: int):
    """Train ANN model, evaluate, and save metrics/artifacts."""
    import re
    # Sanitize inputs to prevent path traversal/taint injection
    match_ds = re.match(r'^([a-zA-Z0-9_\-\/\\.:]+)$', dataset_path)
    if not match_ds:
        raise ValueError("Invalid dataset path.")
    safe_dataset_path = match_ds.group(1)

    match_res = re.match(r'^([a-zA-Z0-9_\-\/\\.:]+)$', results_dir)
    if not match_res:
        raise ValueError("Invalid results directory path.")
    safe_results_dir = match_res.group(1)

    os.makedirs(safe_results_dir, exist_ok=True)
    os.chmod(safe_results_dir, 0o700)
    print(f"Loading dataset from: {safe_dataset_path}")
    raw_df = pd.read_csv(safe_dataset_path)

    # Data cleaning
    df = raw_df.dropna().copy()
    print(f"Total dataset shape: {df.shape}")

    # Fe

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def predict_pipeline(input_csv: str, results_dir: str):
    """Inference mode: predict appliance energy using saved model and scaler."""
    import re
    match_res = re.match(r'^([a-zA-Z0-9_\-\/\\.:]+)$', results_dir)
    if not match_res:
        raise ValueError("Invalid results directory path.")
    safe_results_dir = match_res.group(1)

    model_path = os.path.join(safe_results_dir, "energy_model.keras")
    scaler_path = os.path.join(safe_results_dir, "scaler.pkl")

    if not os.path.exists(model_path) or not os.path.exists(scaler_path):
        raise FileNotFoundError(
            f"Trained model or scaler missing in '{safe_results_dir}'. Please run training first."
        )

    model = load_model(model_path)
    scaler_data = joblib.load(scaler_path)
    scaler = scaler_data["scaler"]
    feature_names = scaler_data["feature_names"]

    if input_csv:
        match_csv = re.m

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def _preprocess(self, image_bgr: np.ndarray) -> np.ndarray:
        import cv2
        img = cv2.cvtColor(image_bgr, cv2.COLOR_BGR2RGB)
        h, w = img.shape[:2]
        scale = self.input_size / max(h, w)
        nh, nw = int(h * scale), int(w * scale)
        resized = cv2.resize(img, (nw, nh))
        padded = np.full((self.input_size, self.input_size, 3), 114, dtype=np.uint8)
        padded[:nh, :nw] = resized
        padded = padded.astype(np.float32) / 255.0
        padded = padded.transpose(2, 0, 1)[None]
        return padded, scale

    def detect(self, image_bgr: np.ndarray):
        if self.use_onnx:
            blob, scale = self._preprocess(image_bgr)
            outputs = self.ort_session.run(None, {self.ort_session.get_inputs()[0].name: blob})
            preds = outputs[0]
            boxes, scores = self._postprocess_yolo_like(preds, image_bgr.sh

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
def detect(self, image_bgr: np.ndarray):
        if self.use_onnx:
            blob, scale = self._preprocess(image_bgr)
            outputs = self.ort_session.run(None, {self.ort_session.get_inputs()[0].name: blob})
            preds = outputs[0]
            boxes, scores = self._postprocess_yolo_like(preds, image_bgr.shape, scale)
            return boxes, scores
        else:
            # Use smaller input size for speed
            results = self.yolo.predict(
                source=image_bgr, 
                imgsz=416,  # Smaller for speed
                conf=self.conf_threshold, 
                iou=self.iou_threshold, 
                verbose=False, 
                device=0 if self.device == "cuda" else None,
                half=True if self.device == "cuda" else False  # Use FP16 for speed
            )
            boxes = []
            scores = []

# --------------------------------------------------------------------
# KAYNAK: github.com/niketkumardheeryan/ml-capsule (puan 501.3)
async def infer(image: UploadFile = File(...)):
    data = np.frombuffer(await image.read(), dtype=np.uint8)
    bgr = cv2.imdecode(data, cv2.IMREAD_COLOR)
    if bgr is None:
        return JSONResponse({"error": "Invalid image"}, status_code=400)
    boxes, scores = detector.detect(bgr)
    detections = []
    for b, s in zip(boxes, scores):
        x1, y1, x2, y2 = map(int, b)
        crop = bgr[max(0, y1):max(0, y2), max(0, x1):max(0, x2)]
        txt, c = recognizer.recognize(crop) if crop.size > 0 else ("", 0.0)
        ok, val_text = validate(txt)
        detections.append({
            "timestamp": datetime.utcnow().isoformat() + "Z",
            "plate_text": val_text,
            "confidence": float(min(1.0, max(0.0, 0.5 * s + 0.5 * c))),
            "bbox": [x1, y1, x2, y2],
            "valid": ok,
        })
    return {"detections": detections}


if __

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def ocr_cmd(
    image: str = typer.Argument(..., help="Path to the document image"),
    doc_type: str = typer.Option(
        ...,
        "--type",
        "-t",
        help="Document type: co.cedula, mx.ine, pe.dni, cl.carnet, passport.mrz",
    ),
    output_json: bool = typer.Option(False, "--json", "-j", help="Output raw JSON"),
) -> None:
    """Extract structured data from an ID document image."""
    from pathlib import Path

    from openquery.core.document_ocr import DocumentOCR
    from openquery.models.ocr import DocumentTypeOCR

    image_path = Path(image)
    if not image_path.exists():
        console.print(f"[red]Error:[/red] File not found: {image}")
        raise typer.Exit(1)

    try:
        dtype = DocumentTypeOCR(doc_type)
    except ValueError:
        valid = ", ".join(t.value for t in DocumentTypeOCR)
        console.print(f"[red]Error:[/red] Invalid documen

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def _wait_for_challenges(page: Any, timeout_ms: int = 10000) -> None:
    """Wait for Cloudflare/Akamai/Imperva challenge pages to resolve.

    Detects challenge indicators in title or DOM and waits up to timeout_ms
    for them to disappear. Also handles "Access Denied" / "Request unsuccessful"
    Imperva/Akamai blocks by waiting for the page to change.
    """
    try:
        title = (page.title() or "").lower()
        content = page.content()

        is_cf_challenge = (
            "just a moment" in title
            or any(page.query_selector(sel) for sel in _CF_SELECTORS)
        )
        is_imperva = (
            "access denied" in title
            or "request unsuccessful" in title
            or "incapsula incident" in content.lower()
        )

        if is_cf_challenge:
            logger.info("Cloudflare challenge detected — waiting up to %dms", timeout_ms)

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def _resolve_proxy(self) -> str:
        """Resolve proxy URL from instance or config."""
        if self._proxy:
            return self._proxy
        from openquery.config import get_settings

        return get_settings().proxy_url

    def _build_launch_kwargs(self) -> dict[str, Any]:
        """Build chromium.launch() kwargs."""
        kwargs: dict[str, Any] = {
            "headless": self._headless,
            "args": _STEALTH_ARGS,
        }
        proxy_url = self._resolve_proxy()
        if proxy_url:
            kwargs["proxy"] = {"server": proxy_url}
            logger.info(
                "Using proxy: %s",
                proxy_url.split("@")[-1] if "@" in proxy_url else proxy_url,
            )
        return kwargs

    def _build_context_kwargs(self) -> dict[str, Any]:
        """Build browser.new_context() kwargs."""
        return {
            "user_agent": r

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def solve(self, image_bytes: bytes, **hints: str) -> str:
        """Solve a captcha image.

        Args:
            image_bytes: Raw image bytes (PNG/JPEG).
            **hints: Optional hints (e.g., length=5, charset=alphanumeric).

        Returns:
            Solved captcha text.

        Raises:
            CaptchaError: If solving fails.
        """


class OCRSolver(CaptchaSolver):
    """Solve simple captchas using pytesseract OCR.

    Uses multiple preprocessing pipelines and picks the best result
    based on confidence scoring. This handles the common confusion pairs
    (5/S, c/e, T/I, 8/B) that single-pass OCR struggles with.
    """

    def __init__(self, max_chars: int = 5) -> None:
        self._max_chars = max_chars

    def solve(self, image_bytes: bytes, **hints: str) -> str:
        try:
            import pytesseract  # noqa: F401
            from PIL import

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def solve(self, image_bytes: bytes, **hints: str) -> str:
        try:
            import pytesseract  # noqa: F401
            from PIL import Image
        except ImportError as e:
            raise ImportError(
                "pytesseract and Pillow are required for OCR captcha solving. "
                "Install: brew install tesseract && pip install pytesseract Pillow"
            ) from e

        max_chars = int(hints.get("length", self._max_chars))
        img = Image.open(io.BytesIO(image_bytes))

        candidates = []
        for preprocessed in self._preprocess_variants(img):
            text, conf = self._ocr_with_confidence(preprocessed, pytesseract)
            text = re.sub(r"[^a-zA-Z0-9]", "", text.strip())
            if len(text) >= 3:
                candidates.append((text[:max_chars], conf))

        if not candidates:
            from openquery.exceptions imp

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def _preprocess_variants(img):
        """Generate multiple preprocessed versions of the image.

        Different thresholds and filters help with different character shapes.
        """
        from PIL import Image, ImageFilter, ImageOps

        gray = img.convert("L")
        contrasted = ImageOps.autocontrast(gray)

        # Pipeline 1: Standard (threshold=128, 3x scale, median blur)
        p1 = contrasted.point(lambda x: 255 if x > 128 else 0, "1")
        p1 = p1.resize((p1.width * 3, p1.height * 3), Image.LANCZOS)
        p1 = p1.filter(ImageFilter.MedianFilter(3))
        yield p1

        # Pipeline 2: Lower threshold (captures thinner strokes, helps 5/S, T/I)
        p2 = contrasted.point(lambda x: 255 if x > 100 else 0, "1")
        p2 = p2.resize((p2.width * 3, p2.height * 3), Image.LANCZOS)
        p2 = p2.filter(ImageFilter.MedianFilter(3))
        yield p2

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def _ocr_with_confidence(img, pytesseract) -> tuple[str, float]:
        """Run OCR and return (text, confidence).

        Uses image_to_string for text and image_to_data for confidence.
        """
        ocr_config = (
            "--psm 8 -c tessedit_char_whitelist="
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
        )

        # Get the text
        text = pytesseract.image_to_string(img, config=ocr_config).strip()

        # Get confidence from image_to_data
        try:
            data = pytesseract.image_to_data(
                img, config=ocr_config, output_type=pytesseract.Output.DICT
            )
            confidences = [int(c) for c in data["conf"] if int(c) > 0]
            avg_conf = sum(confidences) / len(confidences) if confidences else 0.0
        except Exception:
            avg_conf = 50.0  # Default if confidence extraction

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def solve(self, image_bytes: bytes, **hints: str) -> str:
        from PIL import Image

        self._load_model()

        max_chars = int(hints.get("length", self._max_chars))
        img = Image.open(io.BytesIO(image_bytes)).convert("RGB")

        pixel_values = self._processor(images=img, return_tensors="pt").pixel_values
        generated_ids = self._model.generate(pixel_values)
        text = self._processor.batch_decode(generated_ids, skip_special_tokens=True)[0]

        # Clean to alphanumeric only
        text = re.sub(r"[^a-zA-Z0-9]", "", text.strip())

        if len(text) < 3:
            from openquery.exceptions import CaptchaError

            raise CaptchaError("trocr", f"TrOCR returned too few characters: '{text}'")

        return text[:max_chars]


class HuggingFaceOCRSolver(CaptchaSolver):
    """Solve captchas using HuggingFace Inference API (free tier).

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def solve(self, image_bytes: bytes, **hints: str) -> str:
        from openquery.exceptions import CaptchaError

        client = self._get_client()
        max_chars = int(hints.get("length", self._max_chars))

        try:
            result = client.image_to_text(image_bytes, model=self._model)
            text = re.sub(r"[^a-zA-Z0-9]", "", str(result).strip())

            if len(text) < 3:
                raise CaptchaError("hf_ocr", f"HF OCR returned too few characters: '{text}'")

            logger.info("HuggingFace OCR result: '%s'", text[:max_chars])
            return text[:max_chars]
        except CaptchaError:
            raise
        except Exception as e:
            raise CaptchaError("hf_ocr", f"HuggingFace OCR failed: {e}") from e


class PaddleOCRSolver(CaptchaSolver):
    """Solve captchas using PaddleOCR PP-OCRv5.

    Uses PaddlePaddle's PP-OCRv5 model for ext

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def _get_ocr(self):
        """Lazy-load the PaddleOCR engine on first use."""
        if self._ocr is not None:
            return self._ocr

        try:
            from paddleocr import PaddleOCR
        except ImportError as e:
            from openquery.exceptions import CaptchaError

            raise CaptchaError(
                "paddleocr",
                "paddleocr is required. Install: pip install 'openquery[paddleocr]'",
            ) from e

        logger.info("Loading PaddleOCR engine...")
        self._ocr = PaddleOCR(
            lang="en",
            use_doc_orientation_classify=False,
            use_doc_unwarping=False,
            use_textline_orientation=False,
        )
        logger.info("PaddleOCR engine loaded")
        return self._ocr

    def solve(self, image_bytes: bytes, **hints: str) -> str:
        import tempfile

        from openquery.exceptio

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def solve(self, image_bytes: bytes, **hints: str) -> str:
        import tempfile

        from openquery.exceptions import CaptchaError

        ocr = self._get_ocr()
        max_chars = int(hints.get("length", self._max_chars))

        try:
            # PaddleOCR requires a file path, write temp file
            with tempfile.NamedTemporaryFile(suffix=".png", delete=False) as f:
                f.write(image_bytes)
                tmp_path = f.name

            try:
                results = ocr.predict(tmp_path)
            finally:
                import os

                os.unlink(tmp_path)

            # Extract recognized text from results
            texts = []
            for r in results:
                if hasattr(r, "rec_texts"):
                    texts.extend(r.rec_texts)
                elif isinstance(r, dict) and "rec_texts" in r:
                    texts.exten

# --------------------------------------------------------------------
# KAYNAK: github.com/dacrypt/openquery (puan 497.5)
def solve(self, image_bytes: bytes, **hints: str) -> str:
        from openquery.exceptions import CaptchaError

        reader = self._get_reader()
        max_chars = int(hints.get("length", self._max_chars))

        try:
            results = reader.readtext(
                image_bytes,
                detail=0,
                allowlist="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789",
            )
            text = "".join(results)
            text = re.sub(r"[^a-zA-Z0-9]", "", text.strip())

            if len(text) < 3:
                raise CaptchaError("easyocr", f"EasyOCR returned too few characters: '{text}'")

            logger.debug("EasyOCR result: '%s'", text[:max_chars])
            return text[:max_chars]
        except CaptchaError:
            raise
        except Exception as e:
            raise CaptchaError("easyocr", f"EasyOCR failed: {e}")

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
def create_access_token(self, user_id: str) -> str:
        """創建訪問令牌"""
        payload = {
            "user_id": user_id,
            "exp": datetime.utcnow() + timedelta(hours=self.jwt_expiration_hours),
            "iat": datetime.utcnow()
        }
        return jwt.encode(payload, self.jwt_secret, algorithm="HS256")
    
    def verify_token(self, token: str) -> Optional[str]:
        """驗證令牌"""
        try:
            payload = jwt.decode(token, self.jwt_secret, algorithms=["HS256"])
            return payload.get("user_id")
        except jwt.ExpiredSignatureError:
            return None
        except jwt.InvalidTokenError:
            return None
    
    def authenticate_user(self, email: str, password: str) -> Optional[User]:
        """用戶認證"""
        # 簡化實現：實際應該從數據庫查詢
        for user in self.users.values():
            if user.email == email and user.is_active:

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
def verify_token(self, token: str) -> Optional[str]:
        """驗證令牌"""
        try:
            payload = jwt.decode(token, self.jwt_secret, algorithms=["HS256"])
            return payload.get("user_id")
        except jwt.ExpiredSignatureError:
            return None
        except jwt.InvalidTokenError:
            return None
    
    def authenticate_user(self, email: str, password: str) -> Optional[User]:
        """用戶認證"""
        # 簡化實現：實際應該從數據庫查詢
        for user in self.users.values():
            if user.email == email and user.is_active:
                # 實際應該驗證密碼哈希
                return user
        return None
    
    def get_user_by_id(self, user_id: str) -> Optional[User]:
        """根據ID獲取用戶"""
        return self.users.get(user_id)

class BillingService:
    """企業級計費服務"""
    
    def __init__(self):
        self.usage_records: Dict[str, List[Dict]] = {}

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
async def execute_ocr_experience_workflow(self, context: WorkflowContext) -> Dict[str, Any]:
        """执行OCR体验工作流"""
        logger.info("执行OCR体验工作流")
        
        # 阶段1: 需求分析 - 分析OCR处理需求
        requirements_result = await self.execute_agent(
            WorkflowStage.REQUIREMENTS_ANALYSIS,
            context,
            {
                "task_type": "ocr_processing_analysis",
                "image_data": context.request.input_data.get("image_data"),
                "document_type": "台湾保险表单",
                "language": "繁体中文",
                "accuracy_target": "90%+",
                "test_cases": {
                    "name_recognition": "張家銓",
                    "address_recognition": "604 嘉義縣竹崎鄉灣橋村五間厝58-51號",
                    "amount_recognition": "13726元"
                }
            }
        )
        
        if not await self.validate_quality_gate(requirement

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
def test_ocr_experience():
    """测试OCR体验工作流"""
    try:
        test_request = WorkflowRequest(
            request_id=f"test_ocr_{int(time.time())}",
            user_session="test_session",
            workflow_type="ocr_experience",
            input_data={
                "image_data": "base64_encoded_image_data",
                "document_type": "台湾保险表单",
                "expected_content": {
                    "name": "張家銓",
                    "address": "604 嘉義縣竹崎鄉灣橋村五間厝58-51號",
                    "amount": "13726元"
                }
            },
            target_environment="http://98.81.255.168:5001/",
            quality_requirements={"min_accuracy": 0.90}
        )
        
        loop = asyncio.new_event_loop()
        asyncio.set_event_loop(loop)
        result = loop.run_until_complete(coordinator.execute_workflow(test_request))
        loop.close()

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
async def test_ocr(config_path: str, image_path: str, task_type: str, language: str = "auto"):
    """测试OCR功能"""
    
    if not Path(image_path).exists():
        print(f"❌ 图像文件不存在: {image_path}")
        return
    
    try:
        # 读取图像
        with open(image_path, "rb") as f:
            image_data = f.read()
        
        print(f"📄 读取图像: {image_path} ({len(image_data)} bytes)")
        
        # 初始化MCP
        mcp = CloudSearchMCP(config_path)
        print(f"🚀 Cloud Search MCP 已初始化")
        print(f"📊 可用模型: {list(mcp.model_configs.keys())}")
        
        # 处理请求
        print(f"\n🔍 开始OCR处理...")
        print(f"   任务类型: {task_type}")
        print(f"   语言: {language}")
        
        result = await mcp.process_ocr_request(
            image_data=image_data,
            task_type=task_type,
            language=language,
            output_format="markdown"
        )

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
def _resolve_env_variables(self, config: Dict[str, Any]):
        """解析环境变量"""
        def resolve_value(value):
            if isinstance(value, str) and value.startswith("${") and value.endswith("}"):
                env_var = value[2:-1]
                return os.environ.get(env_var, "")
            elif isinstance(value, dict):
                for k, v in value.items():
                    value[k] = resolve_value(v)
            return value
        
        for key, value in config.items():
            config[key] = resolve_value(value)
    
    def _get_default_config(self) -> Dict[str, Any]:
        """获取默认配置"""
        return {
            "cloud_search_mcp": {
                "name": "CloudSearchMCP",
                "version": "1.0.0",
                "default_model": "gemini_flash",
                "priority": "balanced"
            },
            "models": {},

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
def resolve_value(value):
            if isinstance(value, str) and value.startswith("${") and value.endswith("}"):
                env_var = value[2:-1]
                return os.environ.get(env_var, "")
            elif isinstance(value, dict):
                for k, v in value.items():
                    value[k] = resolve_value(v)
            return value
        
        for key, value in config.items():
            config[key] = resolve_value(value)
    
    def _get_default_config(self) -> Dict[str, Any]:
        """获取默认配置"""
        return {
            "cloud_search_mcp": {
                "name": "CloudSearchMCP",
                "version": "1.0.0",
                "default_model": "gemini_flash",
                "priority": "balanced"
            },
            "models": {},
            "ocr_settings": {
                "default_language": "auto",
                "out

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
async def process_ocr_request(self, **kwargs) -> Dict[str, Any]:
        """处理OCR请求"""
        try:
            # 从kwargs构建请求
            image_data = kwargs.get("image_data")
            task_type_str = kwargs.get("task_type", "document_ocr")
            language = kwargs.get("language", "auto")
            output_format = kwargs.get("output_format", "markdown")
            
            if not image_data:
                return {
                    "status": "error",
                    "message": "缺少图像数据"
                }
            
            # 如果image_data是base64字符串，解码为bytes
            if isinstance(image_data, str):
                try:
                    image_data = base64.b64decode(image_data)
                except Exception as e:
                    return {
                        "status": "error",
                        "message": f"图像数据解码失败: {e}"

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
async def _execute_ocr(self, model: CloudModel, request: OCRRequest) -> OCRResponse:
        """执行OCR处理"""
        
        # 构建提示词
        prompt = self._build_ocr_prompt(request)
        
        # 获取模型配置
        model_key = model.value.replace("/", "_").replace("-", "_").replace(".", "_")
        model_config = self.model_configs.get(model_key)
        
        if not model_config:
            return OCRResponse(
                success=False,
                content="",
                confidence=0.0,
                model_used=model.value,
                processing_time=0.0,
                cost=0.0,
                error="模型配置不存在"
            )
        
        # 执行API调用
        async with CloudModelClient(model_config) as client:
            result = await client.process_image(request.image_data, prompt)
        
        if result["success"]:
            # 计算置信度（简单实现）

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
def _build_ocr_prompt(self, request: OCRRequest) -> str:
        """构建OCR提示词"""
        
        base_prompt = f"""请仔细分析这张图像，并完成以下OCR任务：

任务类型: {request.task_type.value}
语言: {request.language}
输出格式: {request.output_format}
质量要求: {request.quality_level}

请按照以下要求处理：
"""
        
        task_specific_prompts = {
            TaskType.DOCUMENT_OCR: """
1. 识别所有可见的文字内容
2. 保持原有的格式和布局
3. 用markdown格式输出
4. 标注不确定的文字内容
""",
            TaskType.HANDWRITING_OCR: """
1. 仔细识别手写文字内容
2. 对于模糊或不确定的字符，用[?]标注
3. 保持原有的行间距和段落结构
4. 用markdown格式输出
""",
            TaskType.TABLE_EXTRACTION: """
1. 识别并提取表格结构
2. 用markdown表格格式输出
3. 保持表格的行列对应关系
4. 对于合并单元格，用适当的方式表示
""",
            TaskType.FORM_PROCESSING: """
1. 识别表单的字段和对应的值
2. 用结构化的格式输出（如JSON或markdown）
3. 标注字段名称和填写内容
4. 保持表单的逻辑结构
""",
            TaskType.MULTILINGUAL_OCR: """
1. 识别图像中的所有语言文字
2. 标注每种语言的内容
3. 保持原有的布局和格式
4. 用markdown格式输出，并标注语言类型
""",

# --------------------------------------------------------------------
# KAYNAK: github.com/alexchuang650730/aicore0615 (puan 477.1)
async def test_ocr_with_sample_image(self):
        """使用示例图像测试OCR"""
        print("\n" + "="*60)
        print("🖼️ 测试OCR功能（示例图像）")
        print("="*60)
        
        # 创建一个简单的测试图像（1x1像素PNG）
        test_image_data = self._create_test_image()
        
        # 测试不同任务类型
        task_types = [
            TaskType.DOCUMENT_OCR,
            TaskType.HANDWRITING_OCR,
            TaskType.TABLE_EXTRACTION
        ]
        
        for task_type in task_types:
            print(f"\n🔍 测试任务类型: {task_type.value}")
            
            try:
                result = await self.mcp.process_ocr_request(
                    image_data=test_image_data,
                    task_type=task_type.value,
                    language="auto",
                    output_format="markdown"
                )
                
                if result["status"] == "success":
                    respo

