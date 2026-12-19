# Makefile for Wave 1 MT6893 Clock / Infracfg / Pericfg modules (Linux 6.18 GKI)

ccflags-y += -Wno-missing-prototypes -Wno-int-conversion -Wno-declaration-after-statement

obj-m += wave1_clk.o

# Kbuild standard build syntax when built externally:
# make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
