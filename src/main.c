#include "chip8.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <string.h>

#define screenScale 20
#define CPU_Freq 700
#define Timer_Freq 60

int file_ending(const char *file, const char *extention);
void draw_screen(SDL_Renderer *r, const Chip8 *c);
void update_keyboard(Chip8 *c);

static const SDL_Scancode KEYMAP[16] = {
    SDL_SCANCODE_X,   // 0
    SDL_SCANCODE_1,   // 1
    SDL_SCANCODE_2,   // 2
    SDL_SCANCODE_3,   // 3
    SDL_SCANCODE_Q,   // 4
    SDL_SCANCODE_W,   // 5
    SDL_SCANCODE_E,   // 6
    SDL_SCANCODE_A,   // 7
    SDL_SCANCODE_S,   // 8
    SDL_SCANCODE_D,   // 9
    SDL_SCANCODE_Z,   // A
    SDL_SCANCODE_C,   // B
    SDL_SCANCODE_4,   // C
    SDL_SCANCODE_R,   // D
    SDL_SCANCODE_F,   // E
    SDL_SCANCODE_V    // F
};

int main(int argc, char **argv){
    if (argc != 2){
        printf("Usage: /chip8 [program].ch8\n");
        return 1;
    }

    if (!file_ending(argv[1], ".ch8")){
        printf("Must use .ch8 file\n");
        return 1;
    }

    if(!SDL_Init(SDL_INIT_VIDEO)){
        SDL_Log("SDL_Init failed: %s\n", SDL_GetError());
        return 1;    
    }

    SDL_Window *window = SDL_CreateWindow("CHIP-8", screenWidth * screenScale, screenHeight * screenScale, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (!window || !renderer){
        SDL_Log("Setup failed: %s\n", SDL_GetError());
        return 1;
    }

    Chip8 cpu;

    init(&cpu);
    if(load_program(&cpu, argv[1])){
        printf("File was not able to be opened\n");
        return 1;    
    }
    
    const uint64_t cpu_period = SDL_NS_PER_SECOND / CPU_Freq;
    const uint64_t timer_period = SDL_NS_PER_SECOND / Timer_Freq;

    uint64_t now = SDL_GetTicksNS(); //# of ns since SDL initialized
    uint64_t next_cpu = now + cpu_period; //Target # of ns before the cpu cycles
    uint64_t next_timer = now + timer_period; //Target # of ns before the timer cycles

    int running = 1;
    while (running){
        now = SDL_GetTicksNS(); //Update ns count

        SDL_Event e;
        while (SDL_PollEvent(&e)){
            if (e.type == SDL_EVENT_QUIT) {running = 0;}
        }
        
        while (now >= next_cpu){ //Runs cpu, even if next_cpu falls behind
            update_keyboard(&cpu);
            cycle(&cpu);
            next_cpu += cpu_period;
        }

        while (now >= next_timer){ //Runs timer, even if next_timer falls behind; also update screen at 60hz
            cycle_timer(&cpu);
            if (cpu.vmem_changed){ //Screen needs to redrawn
                draw_screen(renderer, &cpu);
                cpu.vmem_changed = false;
            }

            next_timer += timer_period;
        }

        //Sleep until next update needed
        uint64_t next = next_cpu < next_timer ? next_cpu : next_timer;
        now = SDL_GetTicksNS();
        if (next > now){SDL_DelayNS(next - now);}
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

int file_ending(const char *file, const char *extention){
    const char *dot = strrchr(file, '.');

    if (!dot || dot == file){
        return 0;
    }

    return strcmp(dot, extention) == 0;
}

void draw_screen(SDL_Renderer *r, const Chip8 *c){
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);

    for (int y = 0; y < screenHeight; y++){
        for (int x = 0; x < screenWidth; x++){
            if (c->vmem[x][y]){
                SDL_FRect px = { x * screenScale, y * screenScale, screenScale, screenScale};
                SDL_RenderFillRect(r, &px);
            }
        }
    }
    SDL_RenderPresent(r);
}

void update_keyboard(Chip8 *c){
    const bool *keys = SDL_GetKeyboardState(NULL);
    for (int i = 0; i < 16; i++){
        c->keyboard[i] = keys[KEYMAP[i]];
    }
}