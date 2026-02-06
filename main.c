#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAXMEMORY 4096
#define NUMREGS 16

typedef uint8_t byte;

typedef struct stateStruct{
    int pc; //Program counter
    int ireg; //I register (12 bits)
    int program_size; //Num of bytes in program file
    byte mem[MAXMEMORY];
    byte vreg[NUMREGS];
    byte delay_timer;
    byte sound_timer;
} stateType;

void printMemory(stateType *);
void printMemorySection(stateType *, int, int);

int main(int argc, char **argv){

    byte op_buffer[1];
    size_t bytes_read;
    FILE *filePtr;

    stateType state = {0};

    if (argc != 2){
        printf("Error: Usage: ./chip8.exe [rom]\n");
        return 1;
    }

    char *file_extension = ".ch8";

    if (!strstr(argv[1], file_extension)){
        printf("Error: File must be .ch8\n");
        return 2;
    }

    filePtr = fopen(argv[1], "rb");
    if (!filePtr){
        printf("Error: Couldn't open file\n");
        return 3;
    }

    state.pc = 0x200;

    while((bytes_read = fread(op_buffer, 1, 1, filePtr) > 0)){ //Read .ch8 file into mem starting at mem[0x200]
        state.mem[state.pc] = op_buffer[0];
        state.pc++;
        state.program_size++;
    }

    //printf("Program size: %d", state.program_size);
    printMemorySection(&state, 0x200, 0x350);

    return 0;
}

void printMemory(stateType *state){
    for (int i = 0; i < MAXMEMORY; ++i){
        printf("[%x]: %x\n", i, state->mem[i]);
    }
}

void printMemorySection(stateType *state, int start, int end){
    for (int i = start; i < end + 1; ++i){
        printf("[%x]: %x\n", i, state->mem[i]);
    }
}
