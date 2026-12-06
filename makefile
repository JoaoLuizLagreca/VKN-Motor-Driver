CCPP := g++
CC := gcc
LIBS_DRV := -l gpiod
LIBS_TOOLS := -I include/
OUTPUT := build


all: driver tools

driver:
	- mkdir -p ${OUTPUT} 2> /dev/null
	${CCPP} lib/*.cpp src/*.cpp -I lib/ ${LIBS_DRV} -o ${OUTPUT}/motor_driver

library:
	- mkdir -p ${OUTPUT}/lib 2> /dev/null
	${CC} -c -fPIC include/libmotor.c -I lib/ -o ${OUTPUT}/libmotor.o
	${CC} -shared ${OUTPUT}/libmotor.o -o ${OUTPUT}/lib/libmotor.so

tools: library
	- mkdir -p ${OUTPUT} 2> /dev/null
	${CCPP} src/tools/testemotor.cpp -I lib/ ${LIBS_TOOLS} -L${OUTPUT}/lib -lmotor -o ${OUTPUT}/teste

clean:
	rm -rf ${OUTPUT}
