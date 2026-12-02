CC      = gcc
CFLAGS  = -O2 -Wall -fopenmp -Iinclude
LDFLAGS = -lm
TARGET  = bin/eq_hist
SRC     = src/Proyecto.c

all: $(TARGET)

$(TARGET):$(SRC)
	@mkdir -p bin
	$(CC) $(CFLAGS)$(SRC) -o $(TARGET)$(LDFLAGS)

run: $(TARGET)
	./$(TARGET)$(IMG)

clean:
	rm -rf bin *_secuencial_.jpg *_paralelo_.jpg *_histo.csv EscalaGrises_*

.PHONY: all run clean
