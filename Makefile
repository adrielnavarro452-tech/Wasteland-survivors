TARGET = WastelandSurvivors
OBJS = src/main.o
INCDIR =
CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpspgum -lpspdebug -lpspdisplay -lpspctrl -lm
BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Wasteland Survivors
PSP_EBOOT_ICON =

include $(PSPSDK)/lib/build.mak
