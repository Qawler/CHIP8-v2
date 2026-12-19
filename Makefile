# Compiler
CXX = gcc

# Compiler flags
CXXFLAGS = -std=c99 -Wall -g3

LDLIBS += -lSDL3

BIN = chip8
TESTDIR = tests
SRCDIR = src
OBJDIR = obj
INCDIR = inc
TESTS = $(wildcard $(TESTDIR)/*.ch8)
SRCS = $(wildcard $(SRCDIR)/*.c)
OBJS = $(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

.PHONY: all
all: $(BIN)

$(BIN): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDLIBS)

$(OBJS): $(OBJDIR)/%.o: $(SRCDIR)/%.c
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@ -I $(INCDIR)

assembler: assembler.c assembler.h
	$(CXX) $(CXXFLAGS) $< $@ -I $(INCDIR)

.PHONY: clean
clean:
	rm -rf $(OBJDIR) $(BIN) 
