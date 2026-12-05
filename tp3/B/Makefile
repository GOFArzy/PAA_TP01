CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude

all:

clean:
ifeq ($(OS),Windows_NT)
	-cmd /c del /f /q *.exe *.o 2>nul
else
	rm -f *.o
endif

.PHONY: all clean
