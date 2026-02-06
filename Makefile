# Compiler
CXX = gcc

# Compiler flags
CXXFLAGS = -std=c99 -Wall -Werror -g3
LINKFLAGS = -lm

chip8: main.c
	$(CXX) $(CXXFLAGS) $< $(LINKFLAGS) -o $@