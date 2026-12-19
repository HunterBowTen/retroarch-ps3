# Builds multiman-stub.self with PSL1GHT. Build in a copy outside the repository:
#   cp main.c Makefile /some/tmp && make -C /some/tmp PS3DEV=<ps3toolchain>/ps3dev
ifeq ($(strip $(PSL1GHT)),)
PSL1GHT := $(PS3DEV)
export PSL1GHT
endif
include $(PSL1GHT)/ppu_rules

TARGET   := multiman-stub
CFLAGS   := -O2 -Wall $(MACHDEP) $(INCLUDE) -I$(PSL1GHT)/ppu/include
LDFLAGS  := $(MACHDEP) -L$(PSL1GHT)/ppu/lib
LIBS     := -lsysutil -llv2 -lrt

all: $(TARGET).self

$(TARGET).elf: main.o
	$(CC) $^ $(LDFLAGS) $(LIBS) -o $@

clean:
	rm -rf build main.o $(TARGET).elf $(TARGET).self $(TARGET).fake.self
