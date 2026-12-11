PYTHON ?= python3
BASH ?= bash
export PYTHONDONTWRITEBYTECODE := 1

.PHONY: help quickstart check-fast check-docs check-tooling check-chain \
        check-course check-current check test benchmark book web check-web \
        clean clean-apply
.NOTPARALLEL:

help:
	@printf '%s\n' \
	  'Cortex-Σ project tasks:' \
	  '  make quickstart       Build and open the interactive Shell' \
	  '  make check-fast       Check the book, project tooling, and the chapter chain' \
	  '  make test             Run the tests/tooling suite' \
	  '  make check-course     Verify all 19 course lessons with QEMU' \
	  '  make check-current    Verify the final tree with QEMU' \
	  '  make check            Run every check above' \
	  '  make benchmark        Measure both resident-page budgets' \
	  '  make book             Build dist/orange-book.md (add HTML=1 for mdBook)' \
	  '  make web              Build the static site and online Orange Book into site/' \
	  '  make check-web        Test the static site builder' \
	  '  make clean            Preview removable generated build directories' \
	  '  make clean-apply      Remove the directories shown by make clean'

quickstart:
	$(BASH) scripts/quickstart.sh

test:
	$(PYTHON) -m unittest discover -s tests/tooling -t . -v

check-docs:
	$(PYTHON) -m tools.book.check_links

check-tooling:
	$(PYTHON) -m unittest discover -s tests/tooling -t .

check-chain:
	$(PYTHON) -m tools.course chain

check-fast: check-docs check-tooling check-chain

check-course:
	$(PYTHON) -m tools.course verify --all

check-current:
	$(BASH) scripts/quickstart.sh --check
	@mkdir -p build && work="$$(mktemp -d build/check-current-XXXXXX)" && \
	  $(BASH) tests/qemu/test_full_system.sh "$$work/logs"

check: check-fast check-course check-current

benchmark:
	@mkdir -p build && work="$$(mktemp -d build/benchmark-XXXXXX)" && \
	  make -C source BUILD="$$work/limit3" ANON_LIMIT=3 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1 all && \
	  make -C source BUILD="$$work/limit5" ANON_LIMIT=5 FS_DEMO=1 FILE_DEMO=0 PAGING_DEMO=1 all && \
	  $(PYTHON) -m benchmarks.paging_residency "$$work/limit3/kernel.elf" \
	    "$$work/limit5/kernel.elf" --out "$$work/samples"

book:
	$(PYTHON) -m tools.book.build $(if $(HTML),--html,)

web:
	$(PYTHON) -m tools.web.build

check-web:
	$(PYTHON) -m unittest tests.tooling.test_web -v

clean:
	$(PYTHON) -m tools.artifacts.clean

clean-apply:
	$(PYTHON) -m tools.artifacts.clean --apply
