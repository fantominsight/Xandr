# ============================================================================
# Xandr — лёгкий софтверный рендерер для Foxiwium (сессия X18).
#
#   make            — собрать всё (host-демо + плоский бинарь для ОС)
#   make host       — host-рендер x18_host (Linux ELF, без зависимостей)
#   make os         — build/x18.bin (плоский бинарь для Foxiwium, org 0x400000)
#   make check      — отрендерить BMP + ASCII-превью, показать чексуммы
#   make embed      — сгенерировать build/x18_bin.h для встраивания в ядро
#   make font       — пересоздать x18/x18_font.h из шрифта ядра
#   make clean
# ============================================================================

CXX      := g++
LD       := ld
OBJCOPY  := objcopy
PY       := python3

BUILD    := build
X18      := x18
HDRS     := $(wildcard $(X18)/*.h)

# ---- Host (обычный ELF для Linux, чистый stdio) ---------------------------
HOST_CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -g -I$(X18)

host: $(BUILD)/x18_host

$(BUILD)/x18_host: host/host_main.cpp $(HDRS)
	@mkdir -p $(BUILD)
	$(CXX) $(HOST_CXXFLAGS) -o $@ host/host_main.cpp

# ---- OS (плоский бинарь для Foxiwium: freestanding, без SSE/FPU/libc) -----
# Загрузчик ядра маппит несколько страниц подряд начиная с 0x400000
# (см. kernel/main.cpp: создание процесса "shell"). Лимит 64 КБ = 16 страниц.
OS_MAX_BYTES := 65536
OS_CXXFLAGS := -std=c++17 -Os -ffreestanding -fno-exceptions -fno-rtti \
	-fno-pic -fno-pie -no-pie -fno-stack-protector \
	-fno-asynchronous-unwind-tables -fno-unwind-tables \
	-mno-sse -mno-sse2 -mno-mmx -mno-80387 -fno-builtin \
	-ffunction-sections -fdata-sections -I$(X18) -Wall -Wextra
OS_LDFLAGS  := -m elf_x86_64 -T os/link.ld -e _start \
	--gc-sections --build-id=none

os: $(BUILD)/x18.bin

$(BUILD)/x18.o: os/os_main.cpp $(HDRS)
	@mkdir -p $(BUILD)
	$(CXX) $(OS_CXXFLAGS) -c -o $@ os/os_main.cpp

$(BUILD)/x18.elf: $(BUILD)/x18.o os/link.ld
	$(LD) $(OS_LDFLAGS) -o $@ $<

$(BUILD)/x18.bin: $(BUILD)/x18.elf
	$(OBJCOPY) -O binary $< $@
	@echo "[x18.bin] $$(stat -c%s $@) bytes (limit $(OS_MAX_BYTES) for the OS loader)"
	@if [ $$(stat -c%s $@) -gt $(OS_MAX_BYTES) ]; then \
		echo "ERROR: x18.bin too big for the Foxiwium loader (max $(OS_MAX_BYTES))"; \
		exit 1; \
	fi

# ---- Проверки ---------------------------------------------------------------
check: host
	@echo "--- host render (640x400 -> BMP) ---"
	$(BUILD)/x18_host --out $(BUILD)/x18_demo.bmp
	@echo "--- ascii preview (320x200, тот же путь, что и OS-бинарь) ---"
	$(BUILD)/x18_host --ascii --w 320 --h 200

os-check: os
	@echo "--- x18.elf sections ---"
	@$(OBJCOPY) -O binary $(BUILD)/x18.elf /dev/null 2>/dev/null || true
	@ls -l $(BUILD)/x18.bin

# Встраивание в ядро (как kernel/userspace/shell_bin.h).
embed: os
	xxd -i $(BUILD)/x18.bin | \
		sed 's/build_x18_bin/x18_binary/g; s/build_x18_bin_len/x18_binary_len/g' \
		> $(BUILD)/x18_bin.h
	@echo "[embed] $(BUILD)/x18_bin.h ready (embed like shell_bin.h)"

font:
	$(PY) tools/gen_font.py

clean:
	rm -rf $(BUILD)

.PHONY: host os check os-check embed font clean
