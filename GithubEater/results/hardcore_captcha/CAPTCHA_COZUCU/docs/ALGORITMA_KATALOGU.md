# ALGORİTMA KATALOĞU — 99.6K repo, 2.0G satır canlı analizden üretildi

> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: CAPTCHA_COZ koleksiyonu


## 1. Yöntem dağılımı (hangi teknik kaç repoda görüldü)

| teknik | vuruş | repo | repo % |
|---|---|---|---|
| preprocess | 2.1M | 44.0K | 44.1% |
| b64_blob | 567.1K | 32.3K | 32.4% |
| seg_chars | 1.2M | 29.3K | 29.4% |
| ml_train | 808.2K | 29.0K | 29.1% |
| stealth | 486.7K | 28.5K | 28.6% |
| cv_threshold | 589.9K | 27.4K | 27.5% |
| http_client | 375.6K | 20.4K | 20.4% |
| api_server | 239.2K | 15.8K | 15.9% |
| cv_geometry | 103.7K | 14.3K | 14.4% |
| browser_auto | 148.2K | 8.3K | 8.3% |
| cloudflare | 113.0K | 7.3K | 7.3% |
| audio_captcha | 73.9K | 6.4K | 6.4% |
| ml_torch | 1.0M | 6.1K | 6.1% |
| cv_grayscale | 33.3K | 5.5K | 5.5% |
| cnn_model | 111.3K | 3.3K | 3.3% |
| recaptcha | 40.8K | 2.4K | 2.4% |
| ocr_onnx | 63.7K | 2.2K | 2.2% |
| cv_contour | 16.5K | 1.9K | 1.9% |
| cv_morphology | 17.8K | 1.7K | 1.7% |
| hcaptcha | 15.0K | 1.5K | 1.5% |
| antibot_waf | 11.2K | 1.4K | 1.4% |
| ml_tf | 31.3K | 1.3K | 1.3% |
| ocr_tesseract | 10.1K | 896 | 0.9% |
| solver_api | 8.8K | 598 | 0.6% |
| ocr_paddle | 9.2K | 576 | 0.6% |
| geetest | 11.5K | 409 | 0.4% |
| cv_template | 1.7K | 336 | 0.3% |
| funcaptcha | 2.2K | 212 | 0.2% |
| ocr_dddd | 2.0K | 190 | 0.2% |
| ocr_easyocr | 1.2K | 111 | 0.1% |

## 2. Bağımlılık sıralaması (kütüphane ekosistemi)

`@types/node`, `typescript`, `@vitejs`, `numpy`, `@types/react`, `@types/react-dom`, `react`, `vite`, `eslint`, `dotenv`, `react-dom`, `fastapi`, `axios`, `requests`, `@vitejs/plugin-react`, `pil`, `@vitejs/plugin-vue`, `httpx`, `pydantic`, `vue`, `pytest`, `autoprefixer`, `tailwindcss`, `dev`, `pandas`


## 3. En yüksek puanlı 25 repo (kendi projemize katacak kaynaklar)

| # | repo | puan | satır | teknikler |
|---|---|---|---|---|
| 1 | hudalilsabrina/cf-solver-audio | 868.6 | 58.3K | b64_blob,stealth,recaptcha,antibot_waf,funcaptcha |
| 2 | valerok/scrapper-tool | 574.4 | 52.6K | http_client,stealth,cloudflare,recaptcha,browser_auto |
| 3 | lisll/drama-dossier | 552.4 | 84.7K | ml_train,seg_chars,ocr_tesseract,cv_morphology,stealth |
| 4 | prodigalgal/any2api | 547.0 | 120.9K | preprocess,stealth,b64_blob,recaptcha,http_client |
| 5 | zhengguofu/zxtextai | 515.8 | 143.5K | b64_blob,preprocess,browser_auto,ocr_easyocr,cv_threshold |
| 6 | stemnic/sas_regbot | 515.3 | 13.7K | recaptcha,preprocess,solver_api,cloudflare,stealth |
| 7 | atum246/decaptcha | 514.6 | 5.0K | solver_api,b64_blob,recaptcha,hcaptcha,geetest |
| 8 | niketkumardheeryan/ml-capsule | 501.3 | 12.5K | seg_chars,preprocess,ocr_onnx,cv_threshold,cv_geometry |
| 9 | dacrypt/openquery | 497.5 | 163.6K | http_client,b64_blob,recaptcha,ocr_paddle,solver_api |
| 10 | captchakraken/captchakraken | 493.7 | 43.2K | hcaptcha,geetest,recaptcha,browser_auto,ml_torch |
| 11 | alexchuang650730/aicore0615 | 477.1 | 339.8K | ml_train,http_client,ocr_tesseract,b64_blob,cv_threshold |
| 12 | bsolanah/intro_deep_learning | 476.9 | 54.4K | ml_tf,ml_train,cv_threshold,preprocess,seg_chars |
| 13 | zhenbaidang/captcha_recognition | 473.6 | 42.9K | ml_torch,b64_blob,ocr_onnx,cv_geometry,ml_train |
| 14 | alexchuang650730/aicore0619 | 470.6 | 100.8K | ml_train,ocr_tesseract,http_client,b64_blob,cv_threshold |
| 15 | xxamanie/braf | 468.0 | 131.9K | stealth,cv_threshold,api_server,browser_auto,recaptcha |
| 16 | winclubs/ai-livestream-agent | 464.5 | 105.8K | preprocess,ocr_onnx,ml_torch,http_client,audio_captcha |
| 17 | sid1887/test_model | 463.4 | 52.0K | api_server,ml_torch,stealth,preprocess,http_client |
| 18 | wmc-ccb/zhajinwenqiancake | 462.0 | 39.6K | http_client,b64_blob,ml_torch,cv_grayscale,preprocess |
| 19 | bfsunlp/bfsu_lexiscope | 460.3 | 49.3K | seg_chars,preprocess,browser_auto,cv_threshold,ocr_easyocr |
| 20 | sohail-eng/insta-automation | 458.0 | 4.8K | preprocess,solver_api,recaptcha,hcaptcha,cloudflare |
| 21 | licorxj/videolingoflow | 449.5 | 40.7K | seg_chars,ml_torch,api_server,preprocess,ocr_onnx |
| 22 | sohelshekhin/aws_shiftpick | 446.8 | 13.3K | http_client,stealth,geetest,recaptcha,funcaptcha |
| 23 | tangsan0706-x/xiaolou | 446.1 | 340.3K | preprocess,cv_morphology,ml_torch,http_client,cv_threshold |
| 24 | cipher-x-sudo/captcha-solver | 441.3 | 4.0K | hcaptcha,ocr_onnx,antibot_waf,cloudflare,b64_blob |
| 25 | jomylak/easyapp | 439.9 | 35.8K | browser_auto,preprocess,stealth,solver_api,ml_train |

## 4. Hasat edilmiş algoritma parçaları (en iyi gerçek kodlar)


### OCR

**`implement_ocr`** — lisll/drama-dossier (puan 552.4):

```py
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
        "-
```

**`_parse_ocr_region`** — zhengguofu/zxtextai (puan 515.8):

```py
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
            i
```

**`_ocr_recognize_text`** — zhengguofu/zxtextai (puan 515.8):

```py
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
        match_mode = step.get('match_
```

**`_ocr_recognize_number`** — zhengguofu/zxtextai (puan 515.8):

```py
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
     
```


### PREPROCESS

**`_preprocess`** — niketkumardheeryan/ml-capsule (puan 501.3):

```py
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
    
```

**`_preprocess_variants`** — dacrypt/openquery (puan 497.5):

```py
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
        p2 = c
```

**`_preprocess`** — wmc-ccb/zhajinwenqiancake (puan 462.0):

```py
def _preprocess(images) -> np.ndarray:
    """[0,1] RGB float -> CLIP 输入张量 (N,3,224,224)，ImageNet 归一化。

    CLIP 的标准预处理：
      1. 短边缩放到 224（这里直接中心裁 224，保持构图中心）
      2. RGB 通道按 (0.48145466, 0.4578275, 0.40821073) 均值、
         (0.26862954, 0.26130258, 0.27577711) 标准差归一化
    """
    import cv2

    mean = np.array([0.48145466, 0.4578275, 0.40821073], np.float32)
    std = np.array([0.26862954, 0.26130258, 0.27577711], np.float32)
    out = []
    for im in images:
        a = np.clip(im, 0, 1).astype(np.float32)
        h, w = a.shape[:2]
        s = 224.0 / min(h, w)
        if s < 1:
            a = cv2.resize(a, (max(224, int(round(w * s))),
                               max(224, int(round
```

**`_preprocess_pair`** — cipher-x-sudo/captcha-solver (puan 441.3):

```py
def _preprocess_pair(image: Image.Image, index: tuple, input_shape=(52, 52),
                     grayscale=False) -> np.ndarray:
    """Crop a 200x200 tile from a pair-classifier image and normalize."""
    x, y = index[1] * 200, index[0] * 200
    sub = image.crop((x, y, x + 200, y + 200)).resize(input_shape)
    if grayscale:
        sub = sub.convert("L")
        return np.array(sub)[np.newaxis, np.newaxis, ...] / 255.0
    return np.array(sub).transpose(2, 0, 1)[np.newaxis, ...] / 255.0


def _preprocess_single(image: Image.Image, index: int,
                       input_shape=(52, 52), grayscale=False) -> np.ndarray:
    """Crop a 100x100 tile from a 300x200 image (3x2 grid)."""
    ro
```


### SEGMENT

**`_segment_args`** — lisll/drama-dossier (puan 552.4):

```py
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
       
```

**`_click_recaptcha_checkbox`** — stemnic/sas_regbot (puan 515.3):

```py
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
    did_late_cli
```

**`nearestOnSegment`** — captchakraken/captchakraken (puan 493.7):

```js
function nearestOnSegment(p: Point, a: Point, b: Point): Point {
  const dx = b[0] - a[0], dy = b[1] - a[1];
  const length2 = dx * dx + dy * dy;
  if (length2 === 0) return a;
  const k = Math.max(0, Math.min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / length2));
  return [a[0] + k * dx, a[1] + k * dy];
}

/** Shrink the path's swing off the segment, shape kept, until it stays within MAX_DEVIATION of it. */
function tame(points: Point[], start: Point, end: Point): Point[] {
  const limit = Math.max(MIN_DEVIATION_PX, MAX_DEVIATION * Math.hypot(end[0] - start[0], end[1] - start[1]));
  const near = points.map((p) => nearestOnSegment(p, start, end));
  const worst = points.reduce((m, p, i) 
```

**`test_one_extreme_html_line_is_segmented_without_loss`** — bfsunlp/bfsu_lexiscope (puan 460.3):

```py
    def test_one_extreme_html_line_is_segmented_without_loss(self) -> None:
        text = "<html>" + ("A" * 5000) + "</html>"
        chunks = build_document_chunks(text, max_chars=1000, overlap_lines=2)
        self.assertGreater(len(chunks), 5)
        self.assertTrue(all(chunk.core_first_line == 1 for chunk in chunks))
        self.assertTrue(all(chunk.character_count <= 1000 for chunk in chunks))
        for previous, current in zip(chunks, chunks[1:]):
            self.assertEqual(previous.core_end_column, current.core_start_column)
        reconstructed = "".join(text[chunk.core_start_offset:chunk.core_end_offset] for chunk in chunks)
        self.assertEqual(reconstructed, text)

   
```


### SOLVER_API

**`solver`** — hudalilsabrina/cf-solver-audio (puan 868.6):

```py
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

    try
```

**`solver_status`** — hudalilsabrina/cf-solver-audio (puan 868.6):

```py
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
          s
```

**`boardChangingSolver`** — captchakraken/captchakraken (puan 493.7):

```js
function boardChangingSolver(freshBoards: boolean) {
  const solver: any = photographsItself(new CaptchaKrakenSolver({
    videoBurstDurationMs: 120,
    videoBurstFps: 50,
    speculativeBurstEnabled: false,
    maxSolveLoops: 2,
    postSolveOutcomeTimeoutMs: 60,
  }));
  const asks: string[] = [];
  let frame = 0;
  let answer = 0;

  solver.answerBox = async () => null;
  solver.classifyByRecording = async () => 'animated';
  solver.isCaptchaSolved = async () => false;
  solver.waitForBoardPainted = async () => ({ waitedMs: 0 });
  solver.getVerifyButton = async () => null;
  solver.captchaFrameChangedSince = async () => false;
  solver.executeClick = async () => {};
  solver.emitStep = 
```

**`solverSeeing`** — captchakraken/captchakraken (puan 493.7):

```js
function solverSeeing(verdicts: Array<boolean | null>, config: Record<string, unknown> = {}) {
  const s: any = photographsItself(new CaptchaKrakenSolver({ boardPaintPollMs: 1, boardPaintTimeoutMs: 60, ...config }));
  let i = 0;
  s.calls = 0;
  s.runCvTool = async () => {
    s.calls++;
    const v = verdicts[Math.min(i++, verdicts.length - 1)];
    return { painted: v, texture: v ? 0.5 : 0.0, floor: 0.015 };
  };
  return s;
}

test('a painted board is photographed at once, with no wait', async () => {
  const s = solverSeeing([true]);
  const { verdict, waitedMs } = await s.waitForBoardPainted(el());
  assert.equal(verdict, 'painted');
  assert.equal(s.calls, 1);
  assert.ok(waitedMs < 6
```


### BROWSER

**`solve_recaptcha_playwright`** — stemnic/sas_regbot (puan 515.3):

```py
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
            "Playwright not ins
```

**`playwright_solve_and_enroll`** — stemnic/sas_regbot (puan 515.3):

```py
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
    except Im
```

**`solvePageCaptchas`** — 335459215/trawl (puan 406.5):

```js
function solvePageCaptchas(page: Page, timeoutMs = 30_000): Promise<SolveResult> {
  const attempted: string[] = []
  const solved: string[] = []

  // Quick HTML scan — skip detection entirely for pages with no widget markers
  const html = await page.content().catch(() => "")
  const mightHaveTurnstile = /cf-turnstile|cloudflare\.com\/turnstile/i.test(html)
  const mightHaveRecaptcha = /g-recaptcha|google\.com\/recaptcha|recaptcha\.net|grecaptcha/i.test(html)
  const mightHaveHcaptcha = /h-captcha|hcaptcha\.com/i.test(html)
  const mightHaveGeetest = /geetest|gt_container|initGeetest/i.test(html)

  if (!mightHaveTurnstile && !mightHaveRecaptcha && !mightHaveHcaptcha && !mightHaveGeetest) 
```

**`_detect_captcha_page`** — tarunpahade18/scrapper (puan 388.3):

```py
def _detect_captcha_page(title: str, text: str, html: str) -> bool:
    blob = f"{title}\n{text}\n{html}".lower()
    return any(marker in blob for marker in _CAPTCHA_MARKERS)

async def execute(inputs: Dict[str, Any], config: Dict[str, Any] = {}) -> Dict[str, Any]:
    """
    Crawl a JS-rendered site using Playwright, returning pages[] with title/text/links.
    Stops early if it detects CAPTCHA / bot-challenge pages (does NOT bypass them).
    """
    validate_inputs(PARAMETER_SCHEMA, inputs)

    root_url = inputs["rootUrl"].strip()
    max_pages = inputs.get("maxPages", 30)
    max_depth = inputs.get("maxDepth", 2)
    same_domain_only = inputs.get("sameDomainOnly", True)
    respect_ro
```


### AUDIO

**`_solve_recaptcha_audio`** — xxamanie/braf (puan 468.0):

```py
    def _solve_recaptcha_audio(self, driver, service: str) -> bool:
        """Solve reCAPTCHA using audio challenge"""
        try:
            # Click audio button
            audio_button = driver.find_element(By.ID, "recaptcha-audio-button")
            self.human_like_click(driver, audio_button)

            # Download and solve audio
            audio_url = driver.find_element(By.ID, "audio-source").get_attribute("src")

            # Use service to solve audio CAPTCHA
            solution = self._call_captcha_service(service, 'audio', audio_url)

            if solution:
                # Enter solution
                input_field = driver.find_element(By.ID, "audio-response")
       
```

**`solveHcaptchaAudio`** — 335459215/trawl (puan 406.5):

```js
function solveHcaptchaAudio(widget: FrameLocator, remainingMs: number): Promise<boolean> {
  if (remainingMs < 5000) {
    console.log("[hcaptcha] not enough time for audio attempt")
    return false
  }

  // Click the audio toggle. Some sitekeys disable audio entirely — fail cleanly.
  const hasAudioButton = await widget
    .locator(AUDIO_BUTTON)
    .waitFor({ timeout: 3000, state: "attached" })
    .then(() => true)
    .catch(() => false)
  if (!hasAudioButton) {
    console.log("[hcaptcha] audio challenge not available for this sitekey")
    return false
  }
  await widget
    .locator(AUDIO_BUTTON)
    .click({ timeout: 5000, force: true })
    .catch(() => {})
  console.log("[hcaptc
```

**`_extract_speech_token`** — xxh333/wordvoice-main (puan 377.2):

```py
    def _extract_speech_token(self, prompt_wav):
        speech = load_wav(prompt_wav, 16000)
        assert speech.shape[1] / 16000 <= 30, 'do not support extract speech token for audio longer than 30s'
        feat = whisper.log_mel_spectrogram(speech, n_mels=128)
        speech_token = self.speech_tokenizer_session.run(None,
                                                         {self.speech_tokenizer_session.get_inputs()[0].name:
                                                          feat.detach().cpu().numpy(),
                                                          self.speech_tokenizer_session.get_inputs()[1].name:
                                                          np.ar
```

**`token2wav`** — xxh333/wordvoice-main (puan 377.2):

```py
    def token2wav(self, token, prompt_token, prompt_feat, embedding, uuid, finalize=False, speed=1.0):
        with torch.cuda.amp.autocast(self.fp16):
            tts_mel, self.flow_cache_dict[uuid] = self.flow.inference(token=token.to(self.device, dtype=torch.int32),
                                                                      token_len=torch.tensor([token.shape[1]], dtype=torch.int32).to(self.device),
                                                                      prompt_token=prompt_token.to(self.device),
                                                                      prompt_token_len=torch.tensor([prompt_token.shape[1]], dtype=torch.int32).to(self.device),
         
```


### DIGER

**`_is_solved`** — hudalilsabrina/cf-solver-audio (puan 868.6):

```py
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
    url = url or
```

**`_log_solve`** — hudalilsabrina/cf-solver-audio (puan 868.6):

```py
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
        "success": solved and not re
```

**`_resolve_pool_proxy`** — hudalilsabrina/cf-solver-audio (puan 868.6):

```py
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
    from solv
```

**`solve`** — hudalilsabrina/cf-solver-audio (puan 868.6):

```py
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
```
