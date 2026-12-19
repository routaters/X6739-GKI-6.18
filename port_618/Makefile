# x6739_stubs Makefile (kbuild fallback)
# This Makefile is for out-of-tree builds using kbuild
# KERNEL_SRC is the path to the kernel source tree (optional)
# M=$(PWD) sets the module directory to current directory

obj-m += x6739_stubs.o
x6739_stubs-y := stubs.o

# Optional: if you want to specify kernel source path
# KERNEL_SRC ?= /path/to/kernel

all:
	make -C $(KERNEL_SRC) M=$(PWD) modules

clean:
	make -C $(KERNEL_SRC) M=$(PWD) clean

.PHONY: all clean
