#include "chip8.h"

void init(Chip8 *c){
    memset(c, 0, sizeof(*c));
    c->pc = rom_start;
    memcpy(&c->mem[font_mem_start], font, sizeof(font));
}

int load_program(Chip8 *c, const char* filename){
    FILE *fptr;

    fptr = fopen(filename, "rb");
    if (!fptr){
        return 1;    
    }

    int buffer;
    while ((buffer = fgetc(fptr)) != EOF){
        c->mem[c->pc] = (byte)buffer;
        c->pc++;
    }

    c->pc = rom_start; //Reset pc for program read
    fclose(fptr);
    return 0;
}

void cycle(Chip8 *c){
    byte MM = c->mem[c->pc];
    byte NN =  c->mem[c->pc+1];

    c->pc += 2;

    int M = (MM >> 4) & 0xF;
    int X = MM & 0xF;
    int Y = (NN >> 4) & 0xF;
    int N = NN & 0XF;
    int NNN = (X << 8) | NN;

    switch (M) {
        case 0x0:
            if (NN == 0xE0){ //Clear screen
                memset(c->vmem, false, sizeof(c->vmem));
                c->vmem_changed = true;
            }
            else if (NN == 0xEE){ //Return from a subroutine
                c->pc = c->stack[c->stack_pointer];
                c->stack[c->stack_pointer] = 0; //Pop the stack
                c->stack_pointer--;
            }
            break;
        case 0x1: //Jump
            c->pc = NNN; 
            break;
        case 0x2: //Call subroutine
            c->stack_pointer++; //Push pc to stack
            c->stack[c->stack_pointer] = c->pc;
            c->pc = NNN; //Jump
            break;
        case 0x3: //Skip if equal
            if (c->vreg[X] == NN){c->pc += 2;}
            break;
        case 0x4: //Skip if not equal
            if (c->vreg[X] != NN){c->pc += 2;}
            break;
        case 0x5: //Skip if vx = vy
            if (c->vreg[X] == c->vreg[Y]){c->pc += 2;}
            break;
        case 0x6: //Set reg
            c->vreg[X] = NN;
            break;
        case 0x7: //Add to reg
            c->vreg[X] += NN;
            break;
        case 0x8: //Arithmetic
            switch (N){
                case 0x0: c->vreg[X] = c->vreg[Y]; break;
                case 0x1: 
                    c->vreg[X] = c->vreg[X] | c->vreg[Y];
                    c->vreg[0xF] = 0; 
                break;
                case 0x2: 
                    c->vreg[X] = c->vreg[X] & c->vreg[Y]; 
                    c->vreg[0xF] = 0; 
                break;
                case 0x3: 
                    c->vreg[X] = c->vreg[X] ^ c->vreg[Y]; 
                    c->vreg[0xF] = 0; 
                break; 
                case 0x4:
                    dbyte sum = c->vreg[X] + c->vreg[Y];
                    c->vreg[X] = sum & 0xFF;
                    c->vreg[0xF] = sum > 0xFF;
                    break;
                case 0x5:
                   bool no_borrow = c->vreg[X] >= c->vreg[Y];
                   c->vreg[X] -= c->vreg[Y];
                   c->vreg[0xF] = no_borrow;
                   break;
                case 0x6:
                    byte lsb = c->vreg[X] & 1;
                    c->vreg[X] = c->vreg[X] >> 1;
                    c->vreg[0xF] = lsb;
                    break;
                case 0x7:
                    c->vreg[X] = c->vreg[Y] - c->vreg[X];
                    c->vreg[0xF] = (c->vreg[Y] >= c->vreg[X]) ? 1 : 0;
                    break;
                case 0xE:
                     byte msb = (c->vreg[X] >> 7) & 1;
                     c->vreg[X] = c->vreg[X] << 1;
                     c->vreg[0xF] = msb;
                     break;   
                default: break;
            }
            break;
        case 0x9: //Skip if VX != VY 
            if (c->vreg[X] != c->vreg[Y]){c->pc += 2;}
            break;
        case 0xA: //Set index
            c->ireg = NNN;
            break;
        case 0xB: //Jump to NNN + V0
            c->pc = NNN + c->vreg[0];
            break;
        case 0xC: //Rand
            c->vreg[X] = rand() & NN;
            break;
        case 0xD: //Draw to screen
            int x_cord = c->vreg[X] & (screenWidth - 1);
            int y_cord = c->vreg[Y] & (screenHeight - 1);
            c->vreg[0xF] = 0;

            for (int row = 0; row < N; row++){ 
                if (y_cord + row >= screenHeight){break;}//Don't wrap drawing
                byte sprite = c->mem[c->ireg + row];
                for (int col = 0; col < 8; col++){
                    if (x_cord + col >= screenWidth) {break;}
                    bool sprite_bit = (sprite >> (7 - col)) & 1;
                    bool *xp = &c->vmem[x_cord + col][y_cord + row]; //Pointer to bool in vmem
                    if (sprite_bit){
                        if (*xp){c->vreg[0xF] = 1;} //Collision is 1 if both are on
                        *xp = !*xp; //Xor the bool
                    }
                }
            }
            c->vmem_changed = true;
            break;
        case 0xE: //Keyboard inputs
            if (NN == 0x9E){
                if (c->keyboard[c->vreg[X]]){c->pc += 2;}
            }
            else if (NN == 0xA1){
                if (!c->keyboard[c->vreg[X]]){c->pc += 2;}
            }
            break;
        case 0xF:
            switch (NN){
                case 0x07: c->vreg[X] = c->delay_timer; break;
                case 0x0A:
                    if (!c->wait_for_release){
                        for (int i = 0; i < 16; i++){
                            if (c->keyboard[i]){
                                c->wait_key = i;
                                c->wait_for_release = true;
                                break;
                            }
                        }
                        c->pc -= 2;
                    }
                    else if (c->keyboard[c->wait_key]){
                        c->pc -= 2;
                    }
                    else {
                        c->vreg[X] = c->wait_key;
                        c->wait_for_release = false;
                    }
                    break;
                case 0x15: c->delay_timer = c->vreg[X]; break;
                case 0x18: c->sound_timer = c->vreg[X]; break;
                case 0x1E: c->ireg += c->vreg[X]; break;
                case 0x29: c->ireg = font_mem_start + ((c->vreg[X] & 0xF) * 5); break;
                case 0x33:
                    int val = c->vreg[X];
                    c->mem[c->ireg] = val / 100;
                    c->mem[c->ireg + 1] = (val / 10) % 10;
                    c->mem[c->ireg + 2] = val % 10; 
                    break;
                case 0x55:
                    for (int i = 0; i <= X; i++){
                        c->mem[c->ireg] = c->vreg[i];
                        c->ireg++;
                    }
                    break;
                case 0x65:
                    for (int i = 0; i <= X; i++){
                        c->vreg[i] = c->mem[c->ireg];
                        c->ireg++;
                    }
                    break;
                default: break;
            }
            break;
    }
}

void cycle_timer(Chip8 *c){
    if (c->delay_timer > 0) {c->delay_timer--;}
    if (c->sound_timer > 0) {c->sound_timer--;}    
}