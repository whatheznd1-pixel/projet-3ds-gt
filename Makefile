# GT Racing 3DS - Makefile (fichier unique main.c -> GTRacing3DS.3dsx)
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO n'est pas defini. Installez devkitPro (voir LISEZMOI.txt)")
endif
ifeq ($(strip $(DEVKITARM)),)
export DEVKITARM := $(DEVKITPRO)/devkitARM
endif

TARGET      := GTRacing3DS
APP_TITLE   := GT Racing 3DS
APP_DESC    := Prototype de course (homebrew)
APP_AUTHOR  := Gerard
ICON        := icon.png

CTRULIB     := $(DEVKITPRO)/libctru
PORTLIBS    := $(DEVKITPRO)/portlibs/3ds
TOOLS       := $(DEVKITPRO)/tools/bin
CC          := $(DEVKITARM)/bin/arm-none-eabi-gcc

ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH) \
           -D__3DS__ -I$(CTRULIB)/include -I$(PORTLIBS)/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -L$(CTRULIB)/lib -L$(PORTLIBS)/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

.PHONY: all clean
all: $(TARGET).3dsx

main.o: main.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: main.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

$(TARGET).smdh: $(ICON)
	$(TOOLS)/smdhtool --create "$(APP_TITLE)" "$(APP_DESC)" "$(APP_AUTHOR)" $(ICON) $@

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh
	$(TOOLS)/3dsxtool $(TARGET).elf $@ --smdh=$(TARGET).smdh

clean:
	rm -f main.o $(TARGET).elf $(TARGET).smdh $(TARGET).3dsx $(TARGET).map
