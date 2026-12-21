# Host tests for the portable core (DESIGN.md §14.1). gcc and Python 3 only; no Pebble SDK.
#   make -C test/host            unit tests
#   make -C test/host corpus     audio regression on the synthetic fixtures and the recordings
#   make -C test/host corpus LABELS=path/to/labels.csv   ... on other labeled recordings
CC ?= cc
CFLAGS ?= -O2 -std=c99 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -pedantic
LDLIBS ?= -lm

ROOT := ../..
CORE := $(ROOT)/src/c/core
OUT := $(ROOT)/build/host-tests
AUDIO := $(OUT)/audio
LABELS ?= $(AUDIO)/labels.csv
REAL := $(ROOT)/test/audio/recordings/labels.csv
SOURCES := $(CORE)/break_detect.c $(CORE)/table_geometry.c $(CORE)/speed.c $(CORE)/session_stats.c \
           $(CORE)/stats_plot.c $(CORE)/stats_layout.c
HEADERS := $(CORE)/break_detect.h $(CORE)/table_geometry.h $(CORE)/speed.h $(CORE)/session_stats.h \
           $(CORE)/stats_plot.h $(CORE)/stats_layout.h

.PHONY: all test corpus fixtures clean
all: test

test: $(OUT)/test_core
	$(OUT)/test_core

# The default run covers the synthetic fixtures and the real recordings in test/audio/recordings.
corpus: $(OUT)/corpus $(if $(filter $(AUDIO)/labels.csv,$(LABELS)),fixtures)
	$(OUT)/corpus $(LABELS) $(if $(VERBOSE),--verbose)
	$(if $(filter $(AUDIO)/labels.csv,$(LABELS)),$(OUT)/corpus $(REAL) $(if $(VERBOSE),--verbose))

fixtures: $(AUDIO)/labels.csv

$(AUDIO)/labels.csv: $(ROOT)/test/audio/generate.py
	python3 $< --out $(AUDIO)

$(OUT):
	mkdir -p $@

$(OUT)/test_core: test_core.c $(SOURCES) $(HEADERS) | $(OUT)
	$(CC) $(CFLAGS) -I$(CORE) $(filter %.c,$^) $(LDLIBS) -o $@

$(OUT)/corpus: corpus.c $(SOURCES) $(HEADERS) | $(OUT)
	$(CC) $(CFLAGS) -I$(CORE) $(filter %.c,$^) $(LDLIBS) -o $@

clean:
	rm -rf $(OUT)
