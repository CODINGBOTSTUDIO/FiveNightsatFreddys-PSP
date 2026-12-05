TARGET = Freddy
OBJS = source/main.o 				\
source/image.o 					\
source/graphics.o 				\
source/vram.o					\
source/image2.o					\
source/audio.o					\
source/mixer.o 					\
source/state.o					\
source/save.o					\
source/warning.o				\
source/menu.o					\
source/newspaper.o				\
source/nightinfo.o				\
source/nightload.o				\
source/office.o					\
source/customnight.o				\
source/power.o					\
source/camera.o					\
source/animatronic.o				\
source/time.o					\
source/sixam.o					\
source/dead.o					\
source/ending.o					\
source/jumpscare.o				\
source/powerout.o

INCDIR = $(PSPPATH)/include
CFLAGS = -O2 -G0 -Wall -Wextra -g -gdwarf-2 -MMD -MP \
         -ffunction-sections -fdata-sections

CXXFLAGS = $(CFLAGS) -std=c++20 -fno-rtti -fno-exceptions
ASFLAGS = $(CFLAGS)

# PSP stuff
BUILD_PRX = 0
PSP_FW_VERSION = 600
PSP_LARGE_MEMORY = 1

LIBDIR = ./ include lib $(PSPSDK)/../lib

LIBS += -lpng -lz -ljpeg -lpspgum_vfpu -lpspgu -lpspgum -lpspvfpu -lpspvram -lpsprtc \
	-losl -lpspaudiolib -lpspaudio -lpspaudiocodec -lpspmp3 -lstdc++ -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Five Nights at Freddy's PSP
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_ICON1 = ICON1.PMF
PSP_EBOOT_PIC1 = PIC1.PNG
PSP_EBOOT_SND0 = SND0.AT3

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak