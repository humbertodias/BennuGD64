.DEFAULT_GOAL := build
ROOT := $(abspath ../..)
PORT := $(notdir $(CURDIR))

.PHONY: build image shell
build:
	bash "$(ROOT)/scripts/build.sh" "$(PORT)" $(VARIANT) $(LINKAGE)

image shell:
	bash "$(ROOT)/scripts/build.sh" "$(PORT)" "$@"
