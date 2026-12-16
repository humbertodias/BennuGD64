include versions.env
export

.DEFAULT_GOAL := all

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
PREFIX_STATIC ?= dist/macos-arm64-static
PREFIX_SHARED ?= dist/macos-arm64-shared
else
PREFIX_STATIC ?= dist/linux-static
PREFIX_SHARED ?= dist/linux-shared
endif

# Select a Docker port by target name or PORT.
PORT ?= linux
PORTS := $(sort $(patsubst ports/%/Dockerfile,%,$(wildcard ports/*/Dockerfile)))
BUILD_PORT = $(if $(filter $@,$(PORTS)),$@,$(PORT))

.PHONY: all help static shared libretro wasi docker-linux docker-linux-shared \
	docker-windows docker-windows-shared docker-android docker-switch \
	docker-dreamcast docker-psp docker-ps2 docker-ps3 docker-pandora \
	wasi/run wasm/server install/wasmtime clean format ports build image shell port-matrix check-ports $(PORTS)

all: static

help:
	@printf '%s\n' 'make static|shared|wasi' \
	  'make <port> [VARIANT=<variant>] [LINKAGE=static|shared]' \
	  'make libretro PORT=<port> [VARIANT=<variant>]' \
	  'make -f Makefile.libretro [PORT=<port>] [VARIANT=<variant>]' \
	  'Ports: $(PORTS)'

static:
	cmake --preset static
	cmake --build --preset static
	cmake --install build-static --prefix $(PREFIX_STATIC)
	ctest --preset static --output-on-failure

shared:
	cmake --preset shared
	cmake --build --preset shared
	cmake --install build-shared --prefix $(PREFIX_SHARED)
	ctest --preset shared --output-on-failure

libretro:
	+$(MAKE) --no-print-directory -f Makefile.libretro PORT="$(PORT)"

ports:
	@printf '%s\n' $(PORTS)

build $(PORTS):
	@test -f "ports/$(BUILD_PORT)/Dockerfile" || { printf '%s\n' 'Unknown port: $(BUILD_PORT)' >&2; exit 1; }
	bash scripts/build.sh "$(BUILD_PORT)" $(VARIANT) $(LINKAGE)

image shell:
	@test -f "ports/$(PORT)/Dockerfile" || { printf '%s\n' 'Unknown port: $(PORT)' >&2; exit 1; }
	bash scripts/build.sh "$(PORT)" "$@"

port-matrix:
	@python3 ports/shared/scripts/ci_matrix.py

check-ports:
	@python3 -B ports/shared/scripts/check-ports.py

wasi:
	cmake --preset wasi
	cmake --build --preset wasi
	cmake --install build-wasi --prefix dist/wasi-wasm32-static
	ctest --preset wasi --output-on-failure

docker-linux-shared docker-windows-shared:
	+$(MAKE) --no-print-directory $(@:docker-%-shared=%) LINKAGE=shared

docker-linux docker-windows docker-android docker-switch docker-dreamcast \
docker-psp docker-ps2 docker-ps3 docker-pandora:
	+$(MAKE) --no-print-directory $(@:docker-%=%)

wasi/run:
	wasmtime --dir=. dist/wasi-wasm32-static/bgdc.wasm -- -o ports/shared/assets/demos/hello.dcb ports/shared/assets/demos/hello.prg

install/wasmtime:
	curl https://wasmtime.dev/install.sh -sSf | bash

wasm/server:
	python3 -m http.server 8080 --directory dist/web-wasm32-static

clean:
	rm -rf build-* dist .deps

format:
	find core modules -type f \( -name '*.c' -o -name '*.h' -o -name '*.cpp' -o -name '*.hpp' \) \
		-print0 | xargs -0 clang-format -i --style=file
