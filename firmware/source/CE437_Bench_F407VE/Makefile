# Standard external GNU Make project for STM32CubeIDE. Always build from source.
ifeq ($(OS),Windows_NT)
PY ?= python
else
PY ?= python3
endif
ENCODER ?= hall
.PHONY: all clean host-test
all:
	$(PY) tools/build.py firmware --encoder $(ENCODER)
host-test:
	$(PY) tools/build.py host-test
clean:
	$(PY) tools/build.py clean

