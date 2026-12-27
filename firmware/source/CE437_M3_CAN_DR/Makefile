PY ?= python3
.PHONY: all host-test firmware clean
all: host-test firmware
host-test firmware clean:
	$(PY) tools/build_m3.py $@
