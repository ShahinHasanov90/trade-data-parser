.PHONY: help build debug test clean bench

help: ## Show this help
	@grep -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) | sort | awk 'BEGIN {FS = ":.*?## "}; {printf "\033[36m%-20s\033[0m %s\n", $$1, $$2}'

build: ## Build the project
	mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$$(nproc 2>/dev/null || sysctl -n hw.ncpu)

debug: ## Build with debug symbols
	mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Debug && make -j$$(nproc 2>/dev/null || sysctl -n hw.ncpu)

test: build ## Run tests
	cd build && ctest --output-on-failure

clean: ## Clean build artifacts
	rm -rf build

BENCH_ROWS ?= 2000000
BENCH_RUNS ?= 5
BENCH_SEED ?= 42
BENCH_FILE ?= build/bench_trade.csv

bench: build ## CSV parsing benchmark: median of BENCH_RUNS runs over BENCH_ROWS rows
	@echo "==> Generating $(BENCH_ROWS) rows (seed $(BENCH_SEED)) -> $(BENCH_FILE)"
	./build/gen_trade_csv $(BENCH_ROWS) $(BENCH_FILE) $(BENCH_SEED) > build/bench_meta.txt
	@echo "==> Parsing: 1 warm-up + $(BENCH_RUNS) timed runs, single thread"
	./build/bench_csv $(BENCH_FILE) $(BENCH_RUNS) $$(cat build/bench_meta.txt)
	@rm -f $(BENCH_FILE) build/bench_meta.txt
