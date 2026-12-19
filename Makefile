EE_BIN = NBCHASE.ELF
EE_OBJS = main.o
EE_LIBS = -lgskit -ldmakit -lpad -lc -lkernel
EE_CFLAGS += -Os -ffast-math -ffunction-sections -fdata-sections
EE_LDFLAGS += -Wl,--gc-sections -s
all: $(EE_BIN)
clean:
	rm -f *.o $(EE_BIN)
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
