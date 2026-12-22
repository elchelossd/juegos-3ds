# Abuse para New Nintendo 3DS.   make  ->  abuse-3ds.3dsx
ifeq ($(strip $(DEVKITARM)),)
$(error Falta DEVKITARM en el entorno)
endif
include $(DEVKITARM)/base_tools
include port.mk

TARGET := abuse-3ds
BUILD  := build-3ds
SRC    := $(PORT_SRC) src/n3ds/platform_3ds.cpp
OBJ    := $(SRC:%.cpp=$(BUILD)/%.o)
CTRU   := $(DEVKITPRO)/libctru
ARCH   := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
# -fsigned-char y -fno-delete-null-pointer-checks: el codigo original cuenta con
# char con signo y con metodos llamados sobre NULL (el NIL de su Lisp).
CXXFLAGS := -g -O2 -w -std=gnu++14 $(ARCH) -mword-relocations -ffunction-sections -fdata-sections \
  -fsigned-char -fno-delete-null-pointer-checks -fno-strict-aliasing -fwrapv \
  -fno-rtti -fno-exceptions -D__3DS__ $(PORT_INC) $(PORT_DEF) -I$(CTRU)/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections -Wl,-Map,$(BUILD)/$(TARGET).map

export PATH := $(DEVKITPRO)/tools/bin:$(DEVKITARM)/bin:$(PATH)

all: $(TARGET).3dsx

$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	@echo $<
	@$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

$(TARGET).elf: $(OBJ)
	@$(CXX) $(LDFLAGS) $(OBJ) -L$(CTRU)/lib -lctru -lm -o $@

$(TARGET).smdh: icon.png
	@smdhtool --create "Abuse" "Abuse (1995) para New 3DS" "Crack dot Com / homebrew" $< $@

# Solo lo que el juego lee; las carpetas de red y de escritorio se quedan fuera
romfs: $(shell find data -type f)
	@rm -rf romfs && mkdir romfs
	@cp -r data/abuse.lsp data/defaults.prp data/edit.lsp data/hardness.lsp data/addon data/art data/levels data/lisp data/sfx data/music romfs/
	@rm -rf romfs/levels/mac
	@mkdir romfs/licencias && cp COPYING tools/audio/freedoom/COPYING* tools/audio/freedoom/CREDITS* romfs/licencias/
	@touch romfs

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh romfs
	@3dsxtool $< $@ --smdh=$(TARGET).smdh --romfs=romfs
	@ls -la $@

clean:
	rm -rf $(BUILD) romfs $(TARGET).elf $(TARGET).3dsx $(TARGET).smdh

.PHONY: all clean
-include $(OBJ:.o=.d)

# --- paquete .cia para el menu HOME: necesita makerom y bannertool en el PATH ---
.PHONY: cia
cia: $(TARGET).3dsx
	@bannertool makebanner -i cia/banner.png -a cia/banner.wav -o $(BUILD)/banner.bnr
	@makerom -f cia -target t -exefslogo -o $(TARGET).cia -elf $(TARGET).elf -rsf cia/app.rsf -icon $(TARGET).smdh -banner $(BUILD)/banner.bnr
	@ls -la $(TARGET).cia
