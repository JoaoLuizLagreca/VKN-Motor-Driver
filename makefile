CCPP ?= g++
CC ?= gcc
LIBS_DRV :=
LIBS_TOOLS := -I include/
OUTPUT ?= build
KDIR ?= ${PWD}/../labrador-linux-6/build32


all: driver tools

kernel_driver:
	$(MAKE) -C $(KDIR) M=${PWD}/src modules

userspace_driver:
	- mkdir -p ${OUTPUT} 2> /dev/null
	$(CCPP) lib/*.cpp src/server.cpp -I lib/ ${LIBS_DRV} -o ${OUTPUT}/motor_user_driver

driver: kernel_driver userspace_driver

library:
	- mkdir -p ${OUTPUT}/lib 2> /dev/null
	${CC} -c -fPIC include/libmotor.c -I lib/ -o ${OUTPUT}/libmotor.o
	${CC} -shared ${OUTPUT}/libmotor.o -o ${OUTPUT}/lib/libmotor.so

tools: library
	- mkdir -p ${OUTPUT} 2> /dev/null
	${CCPP} src/tools/testemotor.cpp -I lib/ ${LIBS_TOOLS} -L${OUTPUT}/lib -lmotor -o ${OUTPUT}/teste

clean:
	rm -rf ${OUTPUT}
	$(MAKE) -C $(KDIR) M=${PWD}/src clean
