TARGET = nexuspsp
OBJS = src/main.o src/catalog.o src/update.o src/version.o
CFLAGS = -O2 -G0 -Wall -Wextra
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)
LIBS = -lpspdebug -lpspdisplay -lpspctrl -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lpspnet_apctl -lpspnet_inet -lpspnet -lpsputility
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Nexus PSP
PSP_EBOOT_ICON = assets/icon0.png
PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
