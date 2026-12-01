# Build with `make` (MSYS2 UCRT64 shell or Linux).
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -DNOMINMAX
SRC      := $(wildcard src/*.cpp)

ifeq ($(OS),Windows_NT)
    TARGET := EightQueens.exe
    LIBS   := -lfreeglut -lglew32 -lIL -lglu32 -lopengl32
else
    TARGET := EightQueens
    LIBS   := -lglut -lGLEW -lIL -lGLU -lGL
endif

$(TARGET): $(SRC) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@ $(LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: run clean
