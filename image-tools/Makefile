CXX := g++
BASE_CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -fno-strict-aliasing
OPT := -O2
DBG ?= 0
SAN ?= 0

INCLUDE_DIR := include
SRC_DIR     := src
BUILD       := build
SAMPLES     := samples
OUT         := out

TARGET_DIR := $(SRC_DIR)/target
COMMON_SRC := $(wildcard $(SRC_DIR)/*.cpp)
COMMON_OBJ := $(COMMON_SRC:$(SRC_DIR)/%.cpp=$(BUILD)/%.o)

CONVERTER_SRC  := $(TARGET_DIR)/image_converter.cpp
COMPARATOR_SRC := $(TARGET_DIR)/image_comparator.cpp

CONVERTER_OBJ  := $(BUILD)/target/image_converter.o
COMPARATOR_OBJ := $(BUILD)/target/image_comparator.o
CONVERTER_BIN  := $(BUILD)/image_converter
COMPARATOR_BIN := $(BUILD)/image_comparator

INPUT   ?= $(SAMPLES)/input.yuv
INPUT2  ?= $(SAMPLES)/input2.yuv
WIDTH   ?= 256
HEIGHT  ?= 256
METRIC  ?= mse

HALF_WIDTH  := $(shell expr $(WIDTH) / 2)
HALF_HEIGHT := $(shell expr $(HEIGHT) / 2)

CXXFLAGS := $(BASE_CXXFLAGS) $(OPT) -I$(INCLUDE_DIR)
LDFLAGS := -lm

ifeq ($(DBG),1)
	CXXFLAGS := $(BASE_CXXFLAGS) -O0 -g -I$(INCLUDE_DIR)
endif

ifeq ($(SAN),1)
	CXXFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
	LDFLAGS  += -fsanitize=address,undefined
endif

.PHONY: all clean dirs \
        test-all test-convert test-convert-gray test-convert-up test-convert-down test-convert-all \
        test-bmp-convert test-bmp-compare \
        test-compare test-compare-same test-compare-down-up test-compare-size-mismatch test-compare-complex test-compare-all \
        test-errors test-errors-compare \
        sanitize memcheck-convert memcheck-compare check full-check help \
        check-input check-output check-bmp _run-convert _run-compare

all: $(CONVERTER_BIN) $(COMPARATOR_BIN)

$(BUILD)/%.o: $(SRC_DIR)/%.cpp | dirs
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(CONVERTER_BIN): $(COMMON_OBJ) $(CONVERTER_OBJ)
	$(CXX) $^ -o $@ $(LDFLAGS)

$(COMPARATOR_BIN): $(COMMON_OBJ) $(COMPARATOR_OBJ)
	$(CXX) $^ -o $@ $(LDFLAGS)

dirs:
	@mkdir -p $(BUILD) $(BUILD)/target $(OUT) $(SAMPLES)

clean:
	@rm -rf $(BUILD) $(OUT) vgcore.* core.*

check-input:
	@test -f "$(INPUT)" || ( \
		echo "ERROR: input file not found: $(INPUT)"; \
		echo "Put your .yuv into $(SAMPLES)/ and run make test-all WIDTH=... HEIGHT=..."; \
		exit 1 )
	@test -f "$(INPUT2)" || ( \
		echo "ERROR: input file not found: $(INPUT2)"; \
		echo "Put your .yuv into $(SAMPLES)/ and run make test-all WIDTH=... HEIGHT=..."; \
		exit 1 )

check-output:
	@test -s "$(OUT_FILE)" || ( \
		echo "ERROR: output file was not created or is empty: $(OUT_FILE)"; \
		exit 1 )

check-bmp:
	@head -c 2 "$(OUT_FILE)" | grep -q "BM" || ( \
		echo "ERROR: output is not a BMP (missing BM header): $(OUT_FILE)"; \
		exit 1 )

_run-convert:
	./$(CONVERTER_BIN) \
		--input "$(INPUT)" \
		--output "$(OUT_FILE)" \
		--input-format $(INPUT_FORMAT) \
		--output-format $(OUTPUT_FORMAT) \
		$(if $(filter yuv,$(INPUT_FORMAT)),--width $(IN_WIDTH) --height $(IN_HEIGHT),) \
		$(EXTRA)
	@$(MAKE) check-output OUT_FILE="$(OUT_FILE)"
	@if [ "$(OUTPUT_FORMAT)" = "bmp" ]; then \
		$(MAKE) check-bmp OUT_FILE="$(OUT_FILE)"; \
	fi
	@echo "OK -> $(OUT_FILE)"

test-convert: $(CONVERTER_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/out.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT)

test-convert-gray: $(CONVERTER_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/out_gray.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT) EXTRA="--to-gray-scale"

test-convert-up: $(CONVERTER_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/out_up2.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT) EXTRA="--up-size 2"

test-convert-down: $(CONVERTER_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/out_down2.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT) EXTRA="--down-size 2"

test-convert-all: test-convert test-convert-gray test-convert-up test-convert-down

test-bmp-convert: $(CONVERTER_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/tmp.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT)
	./$(CONVERTER_BIN) \
		--input "$(OUT)/tmp.bmp" \
		--output "$(OUT)/tmp2.bmp" \
		--input-format bmp \
		--output-format bmp \
		--to-gray-scale
	@test -s "$(OUT)/tmp2.bmp" || (echo "ERROR: bmp->bmp output missing"; exit 1)
	@head -c 2 "$(OUT)/tmp2.bmp" | grep -q "BM" || (echo "ERROR: bmp->bmp output is not BMP"; exit 1)
	@echo "OK -> BMP input conversion"

_run-compare:
	./$(COMPARATOR_BIN) \
		--input1 "$(INPUT1)" \
		--input2 "$(INPUT2)" \
		--format $(FORMAT) \
		$(EXTRA) \
		--metric $(METRIC)
	@echo "OK -> $(INPUT1) =?= $(INPUT2)"

test-compare: $(COMPARATOR_BIN) check-input
	@$(MAKE) _run-compare INPUT1="$(INPUT)" INPUT2="$(INPUT2)" FORMAT=yuv EXTRA="--width $(WIDTH) --height $(HEIGHT)"

test-compare-same: $(COMPARATOR_BIN) check-input
	@echo "Compare identical images (MSE):"
	./$(COMPARATOR_BIN) \
		--input1 "$(INPUT)" \
		--input2 "$(INPUT)" \
		--format yuv \
		--width $(WIDTH) \
		--height $(HEIGHT) \
		--metric mse
	@echo "Compare identical images (PSNR):"
	./$(COMPARATOR_BIN) \
		--input1 "$(INPUT)" \
		--input2 "$(INPUT)" \
		--format yuv \
		--width $(WIDTH) \
		--height $(HEIGHT) \
		--metric psnr
	@echo "OK -> identical image comparison"

test-compare-down-up: $(CONVERTER_BIN) $(COMPARATOR_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/out_down2.yuv" OUTPUT_FORMAT=yuv IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT) EXTRA="--down-size 2"
	@$(MAKE) _run-convert INPUT="$(OUT)/out_down2.yuv" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/out_down2up.yuv" OUTPUT_FORMAT=yuv IN_WIDTH=$(HALF_WIDTH) IN_HEIGHT=$(HALF_HEIGHT) EXTRA="--up-size 2"
	@$(MAKE) _run-compare INPUT1="$(INPUT)" INPUT2="$(OUT)/out_down2up.yuv" FORMAT=yuv EXTRA="--width $(WIDTH) --height $(HEIGHT)"

test-compare-size-mismatch: $(CONVERTER_BIN) $(COMPARATOR_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/small.yuv" OUTPUT_FORMAT=yuv IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT) EXTRA="--down-size 2"
	@echo "Comparator: size mismatch:"
	@sh -c './$(COMPARATOR_BIN) --input1 "$(INPUT)" --input2 "$(OUT)/small.yuv" --format yuv --width $(WIDTH) --height $(HEIGHT) --metric mse; rc=$$?; if [ $$rc -eq 0 ]; then echo "ERROR: expected failure (non-zero exit code)"; exit 1; else echo "OK (failed as expected, code $$rc)"; fi'

test-compare-complex: test-compare test-compare-same test-compare-down-up test-compare-size-mismatch

test-bmp-compare: $(CONVERTER_BIN) $(COMPARATOR_BIN) check-input
	@$(MAKE) _run-convert INPUT="$(INPUT)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/a.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT)
	@$(MAKE) _run-convert INPUT="$(INPUT2)" INPUT_FORMAT=yuv OUT_FILE="$(OUT)/b.bmp" OUTPUT_FORMAT=bmp IN_WIDTH=$(WIDTH) IN_HEIGHT=$(HEIGHT)
	./$(COMPARATOR_BIN) \
		--input1 "$(OUT)/a.bmp" \
		--input2 "$(OUT)/b.bmp" \
		--format bmp \
		--metric mse
	@echo "OK -> BMP comparator"

test-compare-all:
	@$(MAKE) test-compare-complex METRIC=mse
	@$(MAKE) test-compare-complex METRIC=psnr
	@$(MAKE) test-bmp-compare

test-all: test-convert-all test-bmp-convert test-compare-all

expect_fail = \
	sh -c '$(1); rc=$$?; if [ $$rc -eq 0 ]; then echo "ERROR: expected failure (non-zero exit code)"; exit 1; else echo "OK (failed as expected, code $$rc)"; fi'

assert_no_file = \
	sh -c 'if [ -e "$(1)" ]; then echo "ERROR: output file should not be created on failure: $(1)"; exit 1; else echo "OK (no output file)"; fi'

test-errors: $(CONVERTER_BIN) check-input
	@echo "Missing argument:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --width $(WIDTH))
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Invalid file:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input nofile.yuv --output "$(OUT)/err.bmp" --input-format yuv --output-format bmp --width $(WIDTH) --height $(HEIGHT))
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Negative width:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --input-format yuv --output-format bmp --width -1 --height $(HEIGHT))
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Zero height:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --input-format yuv --output-format bmp --width $(WIDTH) --height 0)
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Invalid up-size:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --input-format yuv --output-format bmp --width $(WIDTH) --height $(HEIGHT) --up-size 0)
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Invalid down-size:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --input-format yuv --output-format bmp --width $(WIDTH) --height $(HEIGHT) --down-size 0)
	@$(call assert_no_file,$(OUT)/err.bmp)

	@echo "Unsupported format:"
	@rm -f "$(OUT)/err.bmp"
	@$(call expect_fail,./$(CONVERTER_BIN) --input "$(INPUT)" --output "$(OUT)/err.bmp" --input-format png --output-format bmp --width $(WIDTH) --height $(HEIGHT))
	@$(call assert_no_file,$(OUT)/err.bmp)

test-errors-compare: $(COMPARATOR_BIN) check-input
	@echo "Comparator: missing argument:"
	@$(call expect_fail,./$(COMPARATOR_BIN) --input1 "$(INPUT)" --format yuv --width $(WIDTH) --height $(HEIGHT))

	@echo "Comparator: invalid metric:"
	@$(call expect_fail,./$(COMPARATOR_BIN) --input1 "$(INPUT)" --input2 "$(INPUT2)" --format yuv --width $(WIDTH) --height $(HEIGHT) --metric abc)

	@echo "Comparator: invalid format:"
	@$(call expect_fail,./$(COMPARATOR_BIN) --input1 "$(INPUT)" --input2 "$(INPUT2)" --format png --width $(WIDTH) --height $(HEIGHT) --metric mse)

	@echo "Comparator: invalid size:"
	@$(call expect_fail,./$(COMPARATOR_BIN) --input1 "$(INPUT)" --input2 "$(INPUT2)" --format yuv --width -1 --height $(HEIGHT) --metric mse)

sanitize:
	$(MAKE) clean
	$(MAKE) DBG=1 SAN=1 all

memcheck-convert: DBG=1
memcheck-convert: clean all check-input
	@command -v valgrind >/dev/null 2>&1 || (echo "ERROR: valgrind not installed"; exit 1)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
		./$(CONVERTER_BIN) \
		--input "$(INPUT)" \
		--output "$(OUT)/valgrind.bmp" \
		--input-format yuv \
		--output-format bmp \
		--width $(WIDTH) \
		--height $(HEIGHT)

memcheck-compare: DBG=1
memcheck-compare: clean all check-input
	@command -v valgrind >/dev/null 2>&1 || (echo "ERROR: valgrind not installed"; exit 1)
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
		./$(COMPARATOR_BIN) \
		--input1 "$(INPUT)" \
		--input2 "$(INPUT2)" \
		--format yuv \
		--width $(WIDTH) \
		--height $(HEIGHT) \
		--metric $(METRIC)

check:
	$(MAKE) test-convert-all
	$(MAKE) test-bmp-convert
	$(MAKE) test-compare-all
	$(MAKE) test-errors
	$(MAKE) test-errors-compare

full-check:
	$(MAKE) sanitize
	$(MAKE) check WIDTH=$(WIDTH) HEIGHT=$(HEIGHT)
	$(MAKE) memcheck-convert WIDTH=$(WIDTH) HEIGHT=$(HEIGHT)
	$(MAKE) memcheck-compare WIDTH=$(WIDTH) HEIGHT=$(HEIGHT)

help:
	@echo "Put your YUV files into $(SAMPLES)/input.yuv and $(SAMPLES)/input2.yuv"
	@echo "Run: make test-all WIDTH=... HEIGHT=..."
	@echo "make test-convert-all   - converter tests"
	@echo "make test-bmp-convert   - BMP as input test"
	@echo "make test-compare-all   - comparator tests"
	@echo "make test-errors        - converter error handling"
	@echo "make test-errors-compare- comparator error handling"
	@echo "make sanitize           - build with ASAN+UBSAN"
	@echo "make memcheck-convert   - valgrind check for converter"
	@echo "make memcheck-compare   - valgrind check for comparator"
	@echo "make full-check         - sanitize + tests + errors + valgrind"