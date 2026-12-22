# WinDS 95 - Nintendo 3DS build (devkitARM + libctru)
#   make           -> WinDS.3dsx, WinDS.smdh and WinDS.cia
#   make 3dsx      -> Homebrew Launcher build only
#   make cia       -> installable build only
#   make cia-tools -> download makerom + bannertool into build/tools
#   make preview   -> host preview + logic checks (needs gcc)
#   make assets    -> regenerate icon, banner, chime and QR codes (needs pillow, qrcode)

DEVKITPRO  ?= /opt/devkitpro
DEVKITARM  ?= $(DEVKITPRO)/devkitARM
TOOLS      ?= $(DEVKITPRO)/tools/bin
MAKEROM    ?= $(shell command -v makerom 2>/dev/null || echo makerom)
BANNERTOOL ?= $(shell command -v bannertool 2>/dev/null || echo bannertool)

TARGET  := WinDS
BUILD   := build
OUT     ?= .
SRC     := source
CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -O2 -Wall -Wextra $(ARCH) -I$(SRC) -I$(DEVKITPRO)/libctru/include
LDFLAGS := -g $(ARCH) -specs=3dsx.specs -L$(DEVKITPRO)/libctru/lib
LIBS    := -lctru -lm

SOURCES := $(SRC)/main.c $(SRC)/ui.c $(SRC)/desktop.c $(SRC)/apps.c $(SRC)/draw.c
OBJECTS := $(patsubst $(SRC)/%.c,$(BUILD)/%.o,$(SOURCES))
ELF     := $(BUILD)/$(TARGET).elf
ICON    := gfx/icon48.png
BANNER  := $(BUILD)/banner.bnr
RSF     := cia.rsf

.PHONY: all 3dsx cia cia-tools preview clean assets

all: 3dsx cia

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: $(SRC)/%.c $(SRC)/ui.h $(SRC)/draw.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LIBS)

$(TARGET).smdh: $(ICON)
	$(TOOLS)/smdhtool --create "WinDS 95" "Retro Windows-style desktop for Nintendo 3DS" "wsgmilo-bit" $(ICON) $@

3dsx: $(OUT)/$(TARGET).3dsx
$(OUT)/$(TARGET).3dsx: $(ELF) $(TARGET).smdh
	$(TOOLS)/3dsxtool $(ELF) $@ --smdh=$(TARGET).smdh

$(BANNER): gfx/banner256.png gfx/banner.wav | $(BUILD)
	$(BANNERTOOL) makebanner -i gfx/banner256.png -a gfx/banner.wav -o $@

$(OUT)/$(TARGET).cia: $(ELF) $(TARGET).smdh $(BANNER) $(RSF)
	$(MAKEROM) -f cia -o $@ -rsf $(RSF) -target t -exefslogo -elf $(ELF) -icon $(TARGET).smdh -banner $(BANNER)

cia: $(OUT)/$(TARGET).cia

cia-tools:
	mkdir -p $(BUILD)/tools
	cd $(BUILD)/tools && \
	  (test -x makerom || (curl -fsSL -o makerom.zip https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.18.4/makerom-v0.18.4-ubuntu_x86_64.zip && unzip -o -q makerom.zip -d makerom_x && cp makerom_x/makerom makerom && chmod +x makerom)) && \
	  (test -x bannertool || (curl -fsSL -o bannertool.zip https://github.com/Epicpkmn11/bannertool/releases/download/v1.2.2/bannertool.zip && unzip -o -q bannertool.zip -d bannertool_x && cp bannertool_x/linux-x86_64/bannertool bannertool && chmod +x bannertool))

preview: | $(BUILD)
	gcc -O2 -Wall -Wextra -DWINDS_ROOT='"/tmp/winds_demo/"' -DWINDS_CONFIG_DIR='"/tmp/winds_demo/3ds/WinDS"' -I$(SRC) -o $(BUILD)/preview tools/preview.c $(SRC)/ui.c $(SRC)/desktop.c $(SRC)/apps.c $(SRC)/draw.c -lm
	mkdir -p $(BUILD)/shots
	./$(BUILD)/preview $(BUILD)/shots

assets:
	python3 tools/gen_gfx.py

clean:
	rm -rf $(BUILD) $(TARGET).3dsx $(TARGET).smdh $(TARGET).cia
