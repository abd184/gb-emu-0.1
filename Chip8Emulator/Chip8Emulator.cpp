#include <iostream>
#include <fstream>

int main() {
    std::ifstream f("rom.gb", std::ios::binary);
    if (!f) {
        std::cout << "file not found" << std::endl;
        return 1;
    }

    f.seekg(0x147);             

    char c;
    f.get(c);
    int type = static_cast<unsigned char>(c);

    

    std::cout << "type = " << type << std::endl;
    f.get(c);
    int size = static_cast<unsigned char>(c);
    std::cout << (32 << size) <<" kb" << std::endl;

    unsigned char memory[0x10000] = {};

    f.seekg(0);                  

    for (int i = 0; i < 32768; i++) {
        f.get(c);
        memory[i] = static_cast<unsigned char>(c);
    }

    std::cout << std::hex
        << static_cast<int>(memory[0x100]) << " "
        << static_cast<int>(memory[0x101]) << std::endl;

    bool carry = false;
    bool Z = false;
    bool N = false;
    bool halfCarry = false;  
    bool IME = false;
    int steps = 0;
    int A = 0x01;
    int B = 0, C = 0;
    int D = 0, E = 0;
    int H = 0, L = 0;
    int pc = 0x100;
    int SP = 0xFFFE;


    struct Trace { int pc; int op; };
    Trace hist[8] = {};
    int hIdx = 0;
    bool running = true;
    while (running) {
        memory[0xFF44] = (memory[0xFF44] + 1) % 154;
        int op = memory[pc];
        pc++;
        hist[hIdx] = { pc - 1, op };
        hIdx = (hIdx + 1) % 8;
        switch (op) {
        case 0x00:         
            break;

        case 0xC3: {        
            int low = memory[pc];
            int high = memory[(pc + 1)];
            pc = (high << 8) | low;
            break;
        }
        case 0x21: {
            L = memory[pc];
            H = memory[(pc + 1)];
            pc += 2;
            break;
        }
        case 0x47: {
            B = A;
            break;
        }
        case 0x11: {
            E = memory[pc];
            D = memory[(pc + 1)];
            pc += 2;
            break;
        }
        case 0x0E: {
            C = memory[pc];
            pc += 1;
            break;
        }
        case 0x2A: {
            int hl = (H << 8) | L;           
            A = memory[hl];                
            hl = (hl + 1) & 0xFFFF;  
            H = hl >> 8;             
            L = hl & 0x00ff;                
            break;
        }
        case 0x12: {
            int de = (D << 8) | E;
            memory[de] = A;
            break;
        }
        case 0x1C:{
            uint8_t oldH = E;
            E = (E + 1) & 0xff;
            Z = (E == 0);
            N = false;
            halfCarry = ((oldH & 0x0F) == 0x0f);
            break;
        }
        case 0x20: {
            int offset = static_cast<signed char>(memory[pc]);
            pc += 1; 
            if (Z != true) {
                pc += offset;
            }
            break;
        }
        case 0x14: {
            uint8_t oldH = D;
            D = (D + 1) & 0xff;
            Z = (D == 0);
            N = false;
            halfCarry = ((oldH & 0x0F) == 0x0f);
            break;
        }
        case 0x0d: {
            uint8_t oldH = C;
            C = (C - 1) & 0xff;
            Z = (C == 0);
            N = true;
            halfCarry = ((oldH & 0x0F) == 0);
            break;
        }
        case 0x78: {
            A = B;
            break;
        }
        case 0xf3: {
            IME = false;
            break;
        }
        case 0x31: {        
            int low = memory[pc];
            int high = memory[(pc + 1)];
            SP = (high << 8) | low;
            pc += 2;
            break;

        }
        case 0xEA: {
            int low = memory[pc];
            int high = memory[(pc + 1)];
            int address = (high << 8) | low;
            memory[address] = A;

            if (address == 0xFF02 && A == 0x81) {
                char ch = static_cast<char>(memory[0xFF01]);
                if (ch == 'F') {
                    std::cout << "\n[pc at 'F' = 0x" << std::hex << pc << "]\n";
                }
                std::cout << ch << std::flush;
                memory[0xFF02] = 0;
            }

            pc += 2;
            break;
        }
        case 0x3E: {
            A = memory[pc];
            pc += 1;
            break;
        }
        case 0xE0: {
            int n = memory[pc];
            int address = 0xff00 + n;
            memory[address] = A;

            if (address == 0xFF02 && A == 0x81) {
                char ch = static_cast<char>(memory[0xFF01]);
                if (ch == 'F') {
                    std::cout << "\n[pc at 'F' = 0x" << std::hex << pc << "]\n";

                    std::cout << "\n";
                }
                std::cout << ch << std::flush;
                memory[0xFF02] = 0;
            }
            pc += 1;
            break;
        }
        case 0xCD: {        
            int low = memory[pc];
            int high = memory[pc + 1];
            int address = (high << 8) | low;
            pc += 2;                            

            SP = (SP - 1) & 0xFFFF;
            memory[SP] = pc >> 8;              
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = pc & 0xFF;             

            pc = address;                       
            break;
        }
        case 0x7d: {
            A = L;
            break;
        }
        case 0x7c: {
            A = H;
            break;
        }
        case 0x18: {
            int offset = static_cast<signed char>(memory[pc]);
            pc += 1;
            pc += offset;
            break;
        }
        case 0xC9: {        
            int low = memory[SP];                 
            SP = (SP + 1) & 0xFFFF;
            int high = memory[SP];                 
            SP = (SP + 1) & 0xFFFF;                           
            pc = (high << 8) | low;                       
            break;
        }
        case 0xE5: {        
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = H;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = L;
            break;
        }
        case 0xE1: {       
            L = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            H = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            break;
        }
        case 0xF5: {        
            int F = (Z ? 0x80 : 0x00) |
                (N ? 0x40 : 0x00) |
                (halfCarry ? 0x20 : 0x00) |
                (carry ? 0x10 : 0x00);
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = A;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = F;
            break;
        }
        case 0x23: {
            int hl = (H << 8) | L;           
            hl = (hl + 1) & 0xFFFF;  
            H = hl >> 8;             
            L = hl & 0x00ff;                
            break;
        }
        case 0xF1: {        
            int F = memory[SP];                  
            SP = (SP + 1) & 0xFFFF;
            A = memory[SP];                          
            SP = (SP + 1) & 0xFFFF;
            Z = (F & 0x80) != 0;
            N = (F & 0x40) != 0;
            halfCarry = (F & 0x20) != 0;
            carry = (F & 0x10) != 0;
            break;
        }
        case 0xC5: {        
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = B;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = C;
            break;
        }
        case 0x01: {
            C = memory[pc];
            B = memory[(pc + 1)];
            pc += 2;
            break;
        }
        case 0x03: {
            int bc = (B << 8) | C;           
            bc = (bc + 1) & 0xFFFF;  
            B = bc >> 8;             
            C = bc & 0x00ff;                
            break;
        }
        case 0xb1: {
            A = A | C;
            Z = (A == 0);
            carry = false;
            N = false;
            halfCarry = false;
            break;
        }
        case 0x28: {
            int offset = static_cast<signed char>(memory[pc]);
            pc += 1;
            if (Z == true) {
                pc += offset;
            }
            break;
        }
        case 0xf0: {
            int n = memory[pc];
            int address = 0xff00 + n;
            A = memory[address];
            pc += 1;
            break;
        }
        case 0xFE: {      
            int n = memory[pc];
            Z = (A == n);
            carry = (A < n);
            halfCarry = ((A & 0x0F) < (n & 0x0F));
            N = true;
            pc += 1;
            break;
        }
        case 0xc1: {        
            C = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            B = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            break;
        }
        case 0xfA: {
            int low = memory[pc];
            int high = memory[(pc + 1)];
            int address = (high << 8) | low;
            A = memory[address];
            pc += 2;
            break;
        }
        case 0xE6: {        
            int n = memory[pc];
            A = A & n;
            Z = (A == 0);
            carry = false;
            N = false;
            halfCarry = true;
            pc += 1;
            break;
        }
        case 0xC4: {        
            int low = memory[pc];
            int high = memory[pc + 1];
            int address = (high << 8) | low;
            pc += 2;

            if (Z != true) {
                SP = (SP - 1) & 0xFFFF;
                memory[SP] = pc >> 8;       
                SP = (SP - 1) & 0xFFFF;
                memory[SP] = pc & 0xFF;     

                pc = address;               
            }
            break;
        }
        case 0x06: {
            B = memory[pc];
            pc += 1;
            break;
        }
        case 0x77: {
            int hl = (H << 8) | L;
            memory[hl] = A;
            break;
        }
        case 0x2C: {
            uint8_t oldH = L;
            L = (L + 1) & 0xff;
            Z = (L == 0);
            N = false;
            halfCarry = ((oldH & 0x0F) == 0x0f);
            break;
        }
        case 0x24: {
            uint8_t oldH = H;
            H = (H + 1) & 0xff;
            Z = (H == 0);
            N = false;
            halfCarry = ((oldH & 0x0F) == 0x0f);
            break;
        }
        case 0x05: {
            uint8_t oldH = B;
            B = (B - 1) & 0xff;
            Z = (B == 0);
            N = true;
            halfCarry = ((oldH & 0x0F) == 0x00);
            break;
        }
        case 0x1a: {
            int de = (D << 8) | E;
            A = memory[de];
            break;
        }
        case 0x13: {
            int de = (D << 8) | E;           
            de = (de + 1) & 0xFFFF;  
            D = de >> 8;             
            E = de & 0x00ff;                
            break;
        }
        case 0xa9: {
            A = A ^ C;
            Z = (A == 0);
            carry = false;
            N = false;
            halfCarry = false;
            break;
        }
        case 0x22: {
            int hl = (H << 8) | L;          
            memory[hl] = A;                
            hl = (hl + 1) & 0xFFFF;  
            H = hl >> 8;             
            L = hl & 0x00ff;                
            break;
        }
        case 0xC6: {        
            int n = memory[pc];
            int result = A + n;
            carry = result > 0xFF;
            halfCarry = ((A & 0x0F) + (n & 0x0F)) > 0x0F;
            N = false;
            A = result & 0xFF;
            Z = (A == 0);
            pc += 1;
            break;
        }
        case 0x32: {
            int hl = (H << 8) | L;           
            memory[hl] = A;                
            hl = (hl - 1) & 0xFFFF;  
            H = hl >> 8;             
            L = hl & 0x00ff;                
            break;
        }
        case 0xD6: {
            int n = memory[pc];
            int oldA = A;
            carry = n > oldA;
            halfCarry = (oldA & 0x0F) < (n & 0x0F);
            A = (oldA - n) & 0xFF;
            N = true;
            Z = (A == 0);
            pc += 1;
            break;
        }
        case 0xb7: {
            A = A | A;
            Z = (A == 0);
            carry = false;
            N = false;
            halfCarry = false;
            break;
        }
        case 0xd5: {       
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = D;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = E;
            break;
        }
        case 0x46: {        
            int hl = (H << 8) | L;
            B = memory[hl];
            break;
        }
        case 0x2d: {
            int oldL = L;
            L = (L - 1) & 0xff;
            Z = (L == 0);
            N = true;
            halfCarry = ((oldL & 0x0F) == 0x00);
            break;
        }
        case 0x4e: {        
            int hl = (H << 8) | L;
            C = memory[hl];
            break;
        }
        case 0x56: {        
            int hl = (H << 8) | L;
            D = memory[hl];
            break;
        }
        case 0xAE: {        
            int hl = (H << 8) | L;
            A = A ^ memory[hl];
            Z = (A == 0);
            carry = false;
            N = false;
            halfCarry = false;
            break;
        }
        case 0x26: {
            H = memory[pc];
            pc += 1;
            break;
        }
        case 0x1F: { // RRA
            int oldCarry = carry ? 0x80 : 0x00;
            carry = (A & 1) != 0;
            A = ((A >> 1) | oldCarry) & 0xFF;
            Z = false;
            N = false;
            halfCarry = false;
            break;
        }
        case 0x30: {
            int offset = static_cast<signed char>(memory[pc]);
            pc += 1;
            if (carry != true) {
                pc += offset;
            }
            break;
        }
        case 0x5F: {        
            E = A;
            break;
        }
        case 0xEE: {        
            int n = memory[pc];
            A = A ^ n;
            Z = (A == 0);
            carry = false;
            N = false;
            halfCarry = false;
            pc += 1;
            break;
        }
        case 0x79: {        
            A = C;
            break;
        }
        case 0x4F: {
            C = A;
            break;
        }
        case 0x7a: {
            A = D;
            break;
        }
        case 0x57: {        
            D = A;
            break;
        }
        case 0x7b: {
            A = E;
            break;
        }
        case 0x25: {
            uint8_t oldH = H;
            H = (H - 1) & 0xff;
            Z = (H == 0);
            N = true;
            halfCarry = ((oldH & 0x0F) == 0);
            break;
        }
        case 0x72: {
            int hl = (H << 8) | L;
            memory[hl] = D;
            break;
        }
        case 0x71: {
            int hl = (H << 8) | L;
            memory[hl] =C;
            break;
        }
        case 0x70: {
            int hl = (H << 8) | L;
            memory[hl] = B;
            break;
        }
        case 0x73: {
            int hl = (H << 8) | L;
            memory[hl] = E;
            break;
        }
        case 0x74: {
            int hl = (H << 8) | L;
            memory[hl] = H;
            break;
        }
        case 0x75: {
            int hl = (H << 8) | L;
            memory[hl] = L;
            break;
        }
        case 0xD1: { 
            int low = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            int high = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            E = low;
            D = high;
            break;
        }
        case 0xCE: { 
            int n = memory[pc++];
            int c = carry ? 1 : 0;
            int sum = A + n + c;

            carry = sum > 0xFF;
            halfCarry = ((A & 0x0F) + (n & 0x0F) + c) > 0x0F;
            N = false;
            A = sum & 0xFF;
            Z = (A == 0);
            break;
        }
        case 0xD0: { 
            if (!carry) {
                int low = memory[SP];
                SP = (SP + 1) & 0xFFFF;
                int high = memory[SP];
                SP = (SP + 1) & 0xFFFF;
                pc = (high << 8) | low;
            }
            break;
        }
        case 0xB6: { 
            int hl = (H << 8) | L;
            A = (A | memory[hl]) & 0xFF;
            Z = (A == 0);
            N = false;
            halfCarry = false;
            carry = false;
            break;
        }
        case 0x35: { // DEC (HL)
            int hl = (H << 8) | L;
            uint8_t oldVal = memory[hl];
            uint8_t newVal = (oldVal - 1) & 0xFF;
            memory[hl] = newVal;
            Z = (newVal == 0);
            N = true;
            halfCarry = ((oldVal & 0x0F) == 0x00);
            break;
        }
        case 0x6E: { // LD L, (HL)
            int hl = (H << 8) | L;
            L = memory[hl];
            break;
        }
        case 0x5e: { // LD E, (HL)
            int hl = (H << 8) | L;
            E = memory[hl];
            break;
        }
        case 0x66: { // LD H, (HL)
            int hl = (H << 8) | L;
            H = memory[hl];
            break;
        }
        case 0x7E: { // LD A, (HL)
            int hl = (H << 8) | L;
            A = memory[hl];
            break;
        }
        case 0x6F: { // LD L, A
            L = A;
            break;
        }
        case 0x68: { // LD L, B
            L = B;
            break;
        }
        case 0x69: { // LD L, C
            L = C;
            break;
        }
        case 0x6a: { // LD L, D
            L = D;
            break;
        }
        case 0x6b: { // LD L, E
            L = E;
            break;
        }
        case 0x6c: { // LD L, H
            L = H;
            break;
        }
        case 0x6d: { // LD L, L
            L = L;
            break;
        }
        case 0x29: { // ADD HL, HL
            int hl = (H << 8) | L;
            int sum = hl + hl;

            N = false;
            halfCarry = ((hl & 0x0FFF) + (hl & 0x0FFF)) > 0x0FFF;
            carry = sum > 0xFFFF;

            H = (sum >> 8) & 0xFF;
            L = sum & 0xFF;
            break;
        }
        case 0x1D: { // DEC E
            uint8_t oldE = E;
            E = (E - 1) & 0xFF;
            Z = (E == 0);
            N = true;
            halfCarry = ((oldE & 0x0F) == 0x00);
            break;
        }
        case 0xE9: { // JP (HL)
            pc = (H << 8) | L;
            break;
        }
        case 0x3C: { // INC A
            A = (A + 1) & 0xFF;
            Z = (A == 0);
            N = false;
            halfCarry = ((A & 0x0F) == 0x00);
            break;
        }
        case 0xC2: { // JP NZ, nn
            int low = memory[pc++];
            int high = memory[pc++];
            if (!Z) {
                pc = (high << 8) | low;
            }
            break;
        }
        case 0xBB: { // CP E
            Z = (A == E);
            N = true;
            halfCarry = (A & 0x0F) < (E & 0x0F);
            carry = A < E;
            break;
        }
        case 0x04: { // INC B
            B = (B + 1) & 0xFF;
            Z = (B == 0);
            N = false;
            halfCarry = ((B & 0x0F) == 0x00);
            break;
        }
        case 0x0C: { // INC C
            C = (C + 1) & 0xFF;
            Z = (C == 0);
            N = false;
            halfCarry = ((C & 0x0F) == 0x00);
            break;
        }
        case 0x27: { // DAA
            int inA = A;
            bool inC = carry, inH = halfCarry, inN = N;

            if (!N) {
                if (carry || A > 0x99) {
                    A = (A + 0x60) & 0xFF;
                    carry = true;
                }
                if (halfCarry || (A & 0x0F) > 0x09) {
                    A = (A + 0x06) & 0xFF;
                }
            }
            else {
                if (carry) {
                    A = (A - 0x60) & 0xFF;
                }
                if (halfCarry) {
                    A = (A - 0x06) & 0xFF;
                }
            }
            Z = (A == 0);
            halfCarry = false;
            break;
        }
        case 0x2F: { // CPL
            A = (~A) & 0xFF;
            N = true;
            halfCarry = true;
            break;
        }
        case 0xC8: { 
            if (Z) {
                int low = memory[SP];
                SP = (SP + 1) & 0xFFFF;
                int high = memory[SP];
                SP = (SP + 1) & 0xFFFF;
                pc = (high << 8) | low;
            }
            break;
        }
        case 0x3D: { 
            uint8_t oldA = A;
            A = (A - 1) & 0xFF;
            Z = (A == 0);
            N = true;
            halfCarry = ((oldA & 0x0F) == 0x00);
            break;
        }
        case 0x38: { // JR C, r8
            int8_t offset = static_cast<int8_t>(memory[pc++]);
            if (carry) {
                pc += offset;
            }
            break;
        }
        case 0x67: { // LD H, A
            H = A;
            break;
        }
        case 0xD8: { // RET C
            if (carry) {
                uint8_t low = memory[SP++];
                uint8_t high = memory[SP++];
                pc = (high << 8) | low;
            }
            break;
        }
        case 0x3F: { // CCF
            carry = !carry;
            N = false;
            halfCarry = false;
            break;
        }
        case 0xE8: { // ADD SP, r8
            int8_t offset = static_cast<int8_t>(memory[pc++]);
            uint16_t oldSP = static_cast<uint16_t>(SP & 0xFFFF);
            uint16_t uOffset = static_cast<uint16_t>(static_cast<uint8_t>(offset));

            Z = false;
            N = false;
            halfCarry = ((oldSP & 0x0F) + (uOffset & 0x0F)) > 0x0F;
            carry = ((oldSP & 0xFF) + uOffset) > 0xFF;
            SP = (oldSP + offset) & 0xFFFF;
            break;
        }
        case 0xF8: { // LD HL, SP+r8
            int8_t offset = static_cast<int8_t>(memory[pc++]);
            uint16_t oldSP = static_cast<uint16_t>(SP & 0xFFFF);
            uint16_t uOffset = static_cast<uint16_t>(static_cast<uint8_t>(offset));
            uint16_t result = (oldSP + offset) & 0xFFFF;

            Z = false;
            N = false;
            halfCarry = ((oldSP & 0x0F) + (uOffset & 0x0F)) > 0x0F;
            carry = ((oldSP & 0xFF) + uOffset) > 0xFF;
            H = (result >> 8) & 0xFF;
            L = result & 0xFF;
            break;
        }
        case 0x08: { // LD (nn), SP
            int low = memory[pc++];
            int high = memory[pc++];
            int addr = (high << 8) | low;
            memory[addr] = SP & 0xFF;
            memory[(addr + 1) & 0xFFFF] = (SP >> 8) & 0xFF;
            break;
        }
        case 0xBA: { // CP D
            Z = (A == D);
            N = true;
            halfCarry = (A & 0x0F) < (D & 0x0F);
            carry = A < D;
            break;
        }
        case 0xB9: { // CP C
            Z = (A == C);
            N = true;
            halfCarry = (A & 0x0F) < (C & 0x0F);
            carry = A < C;
            break;
        }
        case 0xB8: { // CP B
            Z = (A == B);
            N = true;
            halfCarry = (A & 0x0F) < (B & 0x0F);
            carry = A < B;
            break;
        }

        case 0xCB: {
            int cb = memory[pc];
            pc += 1;

            switch (cb) {
            case 0x38: {        // SRL B
                carry = (B & 1) != 0;      
                B = B >> 1;
                Z = (B == 0);
                halfCarry = false;
                
                break;
            }
            case 0x19: {        // RR C
                int oldCarry = carry ? 0x80 : 0x00;   
                carry = (C & 1) != 0;                 
                C = (C >> 1) | oldCarry;
                Z = (C == 0);
                halfCarry = false;
                
                break;
            }
            case 0x1A: {        // RR D
                int oldCarry = carry ? 0x80 : 0x00;
                carry = (D & 1) != 0;
                D = (D >> 1) | oldCarry;
                Z = (D == 0);
                halfCarry = false;
                
                break;
            }
            case 0x37: { // SCF - Set Carry Flag
                carry = true;
                N = false;
                halfCarry = false;
                break;
            }
            
            default:
                std::cout << "unknown CB: " << std::hex << cb
                    << " at " << pc - 2 << std::endl;
                running = false;
            }
            break;
        }
        default:
            std::cout << "unknown: " << std::hex << op
                << " at " << pc - 1 << std::endl;
            int count = 0;
            for (int i = 0x8000; i < 0xA000; i++) {
                if (memory[i] != 0) count++;
            }
            std::cout << std::dec << "vram = " << count << std::endl;
            std::cout << "LCD on = " << ((memory[0xFF40] & 0x80) != 0) << std::endl;
            running = false;
        }
    }
}