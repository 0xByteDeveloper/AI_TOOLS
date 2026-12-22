# GLM_Denetleyici_PRO — Makefile
PYTHON ?= python3

.PHONY: help test build check lint clean kanit

help:
	@echo "hedefler: test (ünite) · build (tek-dosya üret) · check (parite doğrula) · kanit (canlı testler reçetesi) · clean"

test:            ## 34 offline ünite testi (ağ gerektirmez)
	$(PYTHON) tests/run_tests.py

build:           ## paketten tek-dosya ÜRET + doğrula (elle düzenleme YASAK)
	$(PYTHON) tools/build_single.py

check:           ## CI: tek-dosya/paket senkron doğrula (yeniden yazmadan)
	$(PYTHON) tools/build_single.py --check
	$(PYTHON) -m py_compile glm_denetci.py glm_denetci_pro/*.py
	@echo "CHECK OK"

lint:            ## hızlı sözdizimi taraması
	$(PYTHON) -m py_compile glm_denetci_pro/*.py tools/build_single.py

kanit:           ## canlı kanıt koşumları (gerçek hesap ister; KULLANIM_KILAVUZU.md)
	@echo "1) H13: $(PYTHON) glm_denetci.py --accounts accounts.json --account 'Hesap 13' --chat <link> --clone --json"
	@echo "2) H9 : $(PYTHON) glm_denetci.py --accounts accounts.json --account 'Hesap 9'  --chat <link> --files --filter aegis --json"
	@echo "3) sparse: $(PYTHON) glm_denetci.py sparse --repo 0xByteDeveloper/AI_TOOLS --dirs GLM_Manager"

clean:
	rm -rf __pycache__ glm_denetci_pro/__pycache__ tests/__pycache__ \
	      glm_denetci_cikti glm_denetci_state.json .pytest_cache
