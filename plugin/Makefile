# SPDX-License-Identifier: GPL-3.0-or-later

TARGET = portable_ops_ppsspp
OBJS = main.o exports.o

CFLAGS = -O2 -G0 -Wall -fshort-wchar -fno-pic -mno-check-zero-division
ASFLAGS = $(CFLAGS)

BUILD_PRX = 1
PRX_EXPORTS = exports.exp

USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1

LIBS = -lpspctrl -lpspuser

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build_prx.mak
