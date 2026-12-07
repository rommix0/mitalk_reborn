# MITalk recreation -- C port.   make            -> mitalk(.exe)
#                                  make tables     -> regenerate tables.h
#                                  make test       -> compare against Python
CC = gcc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -pedantic
LDLIBS = -lm
ifeq ($(OS),Windows_NT)
LDLIBS += -lshell32 -lwinmm
endif

SRCS = main.c util.c audio.c segs.c klatt.c phonet.c prosod.c f0.c text.c parser.c lexicon.c lts.c phono.c
OBJS = $(SRCS:.c=.o)

mitalk: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

$(OBJS): mitalk.h tables.h

tables:
	python ../tools/gen_c_tables.py

test: mitalk
	cd .. && python tools/compare_c.py

# Distributable folder and zip: ../dist/mitalk-c/ and ../dist/mitalk-c-<version>-<target>.zip
VERSION = 1.1
TARGET := $(shell $(CC) -dumpmachine)
DIST = ../dist/mitalk-c
dist: mitalk
	rm -rf $(DIST) ../dist/mitalk-c-$(VERSION)-$(TARGET).zip
	mkdir -p $(DIST)
	cp $(wildcard mitalk mitalk.exe) $(DIST)/
	cp ../data/lexicon.tsv ../data/cmudict.LICENSE $(DIST)/
	sed 's/@VERSION@/$(VERSION)/' DIST_README.txt > $(DIST)/README.txt
	cd ../dist && python -m zipfile -c mitalk-c-$(VERSION)-$(TARGET).zip mitalk-c

# Browser build: web/mitalk.wasm (clang with wasm32 and wasm-ld; no Emscripten).
# web/index.html loads it with ../data/lexicon.tsv, or lexicon.tsv beside it.
WEB_SRCS = $(filter-out main.c audio.c,$(SRCS)) web/web.c web/libc.c
web: web/mitalk.wasm
web/mitalk.wasm: $(WEB_SRCS) mitalk.h tables.h web/include/libc.h
	clang --target=wasm32 -O2 -std=c99 -ffreestanding -fno-builtin -nostdlib -Iweb/include \
	  -Wall -Wno-unknown-pragmas -Wno-ignored-pragmas -Wl,--no-entry -Wl,--strip-all -o $@ $(WEB_SRCS)

clean:
	rm -f $(OBJS) mitalk mitalk.exe web/mitalk.wasm

.PHONY: tables test dist clean web
