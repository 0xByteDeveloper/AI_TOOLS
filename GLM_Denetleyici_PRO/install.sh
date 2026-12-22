#!/usr/bin/env bash
# GLM_Denetleyici_PRO v2.0 — tek komut kurulum (sparse-checkout; git yoksa tek dosya)
set -euo pipefail
D=GLM_Denetleyici_PRO
if [ -f "$D/glm_denetci.py" ]; then
  echo "[ok] $D zaten kurulu — yeniden indirilmiyor (sil: rm -rf $D)"
else
  if command -v git >/dev/null 2>&1; then
    echo "[1/3] sparse-checkout ile SADECE $D klasörü indiriliyor..."
    rm -rf _ait
    git clone --filter=blob:none --no-checkout https://github.com/0xByteDeveloper/AI_TOOLS.git _ait
    ( cd _ait && git sparse-checkout init --cone \
      && git sparse-checkout set "$D" && git checkout main )
    mv "_ait/$D" . && rm -rf _ait
  else
    echo "[1/3] git yok — TEK DOSYA edisyonu indiriliyor..."
    mkdir -p "$D/skills"
    curl -fsSL -o "$D/glm_denetci.py" \
      "https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/$D/glm_denetci.py"
    curl -fsSL -o "$D/skills/GOD_MOD_DENETCI_SKILL.md" \
      "https://raw.githubusercontent.com/0xByteDeveloper/AI_TOOLS/main/$D/skills/GOD_MOD_DENETCI_SKILL.md"
  fi
fi
echo "[2/3] bütünlük kontrolü..."
python3 -m py_compile "$D/glm_denetci.py"
echo "[3/3] öz-diyagnostik:"
python3 "$D/glm_denetci.py" version
python3 "$D/glm_denetci.py" doctor || true
echo
echo "Hazır. Örnek: python3 $D/glm_denetci.py --accounts accounts.json --account 'Hesap 9' --chat <link> --files --clone --out denetim_cikti"
