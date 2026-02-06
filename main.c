#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAXMEMORY 4096
#define NUMREGS 16

typedef uint8_t byte;

typedef struct stateStruct{
    int pc;
    int ireg;
    byte mem[MAXMEMORY];
    byte vreg[NUMREGS];
    byte delay_timer;
    byte sound_timer;
} stateType;

int main(int argc, char **argv){
    if (argc != 2){
        printf("Error: Usage: ./chip8.exe [rom]\n");
        return 1;
    }

    char *file_extension = ".ch8";

    if (!strstr(argv[1], file_extension)){
        printf("Error: File must be .ch8\n");
        return 2;
    }
    return 0;
}