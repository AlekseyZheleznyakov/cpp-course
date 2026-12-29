CC      ?= gcc
BASE_CFLAGS := -std=c11 -Wall -Wextra -Wpedantic
OPT     := -O2
DBG     ?= 0
SAN     ?= 0

NAME    := yuv_to_bmp
SRC_DIR := src
BUILD   := build
SAMPLES := samples
OUT     := out

SRC     := $(SRC_DIR)/main.c
BIN     := $(BUILD)/$(NAME)

# Картинка по умолчанию
INPUT   ?= $(SAMPLES)/input.yuv
WIDTH   ?= 256
HEIGHT  ?= 256

CFLAGS  := $(BASE_CFLAGS) $(OPT)
LDFLAGS := -lm

ifeq ($(DBG),1)
	CFLAGS := $(BASE_CFLAGS) -O0 -g
endif

ifeq ($(SAN),1)
	CFLAGS  += -fsanitize=address,undefined -fno-omit-frame-pointer
	LDFLAGS += -fsanitize=address,undefined
endif

.PHONY: all clean dirs run test test-gray test-up test-down test-all \
        test-errors sanitize memcheck check full-check help

all: $(BIN)

dirs:
	@mkdir -p $(BUILD) $(OUT) $(SAMPLES)

$(BIN): $(SRC) | dirs
	@echo "CC=$(CC) DBG=$(DBG) SAN=$(SAN)"
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	@rm -rf $(BUILD) $(OUT) vgcore.* core.*

check-input:
	@test -f "$(INPUT)" || ( \
		echo "ERROR: input file not found: $(INPUT)"; \
		echo "Put your .yuv into $(SAMPLES)/input.yuv (or pass INPUT=...)"; \
		exit 1 )

check-output:
	@test -s "$(OUT_FILE)" || ( \
		echo "ERROR: output file was not created or is empty: $(OUT_FILE)"; \
		exit 1 )

check-bmp:
	@head -c 2 "$(OUT_FILE)" | grep -q "BM" || ( \
		echo "ERROR: output is not a BMP (missing BM header): $(OUT_FILE)"; \
		exit 1 )

_run:
	./$(BIN) --input "$(INPUT)" --output "$(OUT_FILE)" --width $(WIDTH) --height $(HEIGHT) $(EXTRA)
	@$(MAKE) check-output OUT_FILE="$(OUT_FILE)"
	@$(MAKE) check-bmp OUT_FILE="$(OUT_FILE)"
	@echo "OK -> $(OUT_FILE)"

run: $(BIN) check-input
	@$(MAKE) _run OUT_FILE="$(OUT)/out.bmp"

test: run

test-gray: $(BIN) check-input
	@$(MAKE) _run EXTRA="--to-gray-scale" OUT_FILE="$(OUT)/out_gray.bmp"

test-up: $(BIN) check-input
	@$(MAKE) _run EXTRA="--up-size 2" OUT_FILE="$(OUT)/out_up2.bmp"

test-down: $(BIN) check-input
	@$(MAKE) _run EXTRA="--down-size 2" OUT_FILE="$(OUT)/out_down2.bmp"

test-all: test test-gray test-up test-down

expect_fail = \
	sh -c '$(1); rc=$$?; if [ $$rc -eq 0 ]; then echo "ERROR: expected failure (non-zero exit code)"; exit 1; else echo "OK (failed as expected, code $$rc)"; fi'

assert_no_file = \
	sh -c 'if [ -e "$(1)" ]; then echo "ERROR: output file should not be created on failure: $(1)"; exit 1; else echo "OK (no output file)"; fi'

test-errors: $(BIN) check-input
	@echo "Missing argument:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --width $(WIDTH))
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Invalid file:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(BIN) --input nofile.yuv --output "$(OUT)/err.bmp" --width $(WIDTH) --height $(HEIGHT))
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Negative width:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --width -1 --height $(HEIGHT))
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Zero height:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --width $(WIDTH) --height 0)
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Invalid scale factor:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --width $(WIDTH) --height $(HEIGHT) --up-size 0)
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Invalid scale factor:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --width $(WIDTH) --height $(HEIGHT) --down-size 0)
	@$(call assert_no_file,$(OUT)/err.bmp)

sanitize:
	$(MAKE) clean
	$(MAKE) DBG=1 SAN=1

memcheck:
	@command -v valgrind >/dev/null 2>&1 || (echo "ERROR: valgrind not installed"; exit 1)
	$(MAKE) clean
	$(MAKE) DBG=1 SAN=0 all
	$(MAKE) check-input
	valgrind --error-exitcode=1 \
	         --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
	         --track-origins=yes \
	         ./$(BIN) --input "$(INPUT)" --output "$(OUT)/valgrind.bmp" --width $(WIDTH) --height $(HEIGHT)

check:
	$(MAKE) test-all
	$(MAKE) test-errors

full-check:
	$(MAKE) clean
	$(MAKE) DBG=1 SAN=$(SAN) all
	$(MAKE) test-all WIDTH=$(WIDTH) HEIGHT=$(HEIGHT)
	$(MAKE) test-errors WIDTH=$(WIDTH) HEIGHT=$(HEIGHT)
	$(MAKE) memcheck WIDTH=$(WIDTH) HEIGHT=$(HEIGHT)

help:
	@echo "Put your YUV file into $(SAMPLES)/input.yuv"
	@echo "Run: make full-check SAN=1 (gcc) or SAN=0 (clang CI)"