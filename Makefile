# Compiler
CXX = gcc

# Compiler flags
CXXFLAGS = -std=c99 -Wall -g3

LDLIBS += -lSDL3

BIN = chip8
TESTDIR = tests
TESTS = $(wildcard $(TESTDIR)/*.ch8)
SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)

.PHONY: all
all: $(BIN)

$(BIN): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDLIBS)

%.o: %.c chip8.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -rf $(OBJS) $(BIN) 
