#include <iostream>
#include <fstream>

int main() {
    std::ifstream f(R"rom.gb", std::ios::binary);
    if (!f) {
        std::cout << "file not found" << std::endl;
        return 1;
    }

    f.seekg(0x147);              // «ﬁ›“ ·„ﬂ«‰ ‰Ê⁄ «·ﬂ«— —ÌœÃ

    char c;
    f.get(c);
    int type = static_cast<unsigned char>(c);

    // ”ÿ—Ì‰: «ﬁ—√ »«Ì   «‰Ì ÊŒ“‰Â »‹ int size

    std::cout << "type = " << type << std::endl;
    f.get(c);
    int size = static_cast<unsigned char>(c);
    std::cout << (32 << size) <<" kb" << std::endl;

    unsigned char memory[0x10000] = {};

    f.seekg(0);                  // «—Ã⁄ ·√Ê· «·„·›

    for (int i = 0; i < 32768; i++) {
        f.get(c);
        memory[i] = static_cast<unsigned char>(c);
    }

    std::cout << std::hex
        << static_cast<int>(memory[0x100]) << " "
        << static_cast<int>(memory[0x101]) << std::endl;

    bool carry = false;
    bool Z = false;
    bool IME = false;
    int steps = 0;
    int A = 0x01;
    int B = 0, C = 0;
    int D = 0, E = 0;
    int H = 0, L = 0;
    int pc = 0x100;
    int SP = 0;

    bool running = true;
    while (running) {
        memory[0xFF44] = (memory[0xFF44] + 1) % 154;
        int op = memory[pc];
        pc++;

        switch (op) {
        case 0x00:          // NOP
            break;

        case 0xC3: {        // JP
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
            int hl = (H << 8) | L;           // 1. «œ„Ã H Ê L
            A = memory[hl];                // 2. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ hl
            hl = (hl + 1) & 0xFFFF;  // 3. “Ìœ 1 (Ã«Â“…)
            H = hl >> 8;             // 4. —Ã¯⁄ «·Œ«‰… «·⁄·Ì«
            L = hl & 0x00ff;                // 5. —Ã¯⁄ «·Œ«‰… «·”›·Ï
            break;
        }
        case 0x12: {
            int de = (D << 8) | E;
            memory[de] = A;
            break;
        }
        case 0x1C:{
            E = (E + 1) & 0xff;
            Z = (E == 0);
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
            D = (D + 1) & 0xff;
            Z = (D == 0);
            break;
        }
        case 0x0d: {
            C = (C - 1) & 0xff;
            Z = (C == 0);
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
            pc += 1;
            break;
        }
        case 0xCD: {        // CALL nn
            int low = memory[pc];
            int high = memory[pc + 1];
            int address = (high << 8) | low;
            pc += 2;                            // pc ’«— ⁄‰Ê«‰ «·—ÃÊ⁄

            SP = (SP - 1) & 0xFFFF;
            memory[SP] = pc >> 8;               // «Õ›Ÿ «·Œ«‰… «·⁄·Ì« (c2)
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = pc & 0xFF;             // «Õ›Ÿ «·Œ«‰… «·”›·Ï (49)

            pc = address;                       // —ÊÕ ⁄·Ï «·œ«·…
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
        case 0xC9: {        // RET
            int low = memory[SP];                  // 1. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ SP
            SP = (SP + 1) & 0xFFFF;
            int high = memory[SP];                 // 2. «ﬁ—√ ﬂ„«‰ „—…
            SP = (SP + 1) & 0xFFFF;                            // 3. “Ìœ SP „—…  «‰Ì…
            pc = (high << 8) | low;                       // 4. «œ„Ã high Ê low
            break;
        }
        case 0xE5: {        // PUSH HL
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = H;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = L;
            break;
        }
        case 0xE1: {        // POP HL
            L = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            H = memory[SP];
            SP = (SP + 1) & 0xFFFF;
            break;
        }
        case 0xF5: {        // PUSH AF
            int F = Z ? 0x80 : 0x00;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = A;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = F;
            break;
        }
        case 0x23: {
            int hl = (H << 8) | L;           // 1. «œ„Ã H Ê L                // 2. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ hl
            hl = (hl + 1) & 0xFFFF;  // 3. “Ìœ 1 (Ã«Â“…)
            H = hl >> 8;             // 4. —Ã¯⁄ «·Œ«‰… «·⁄·Ì«
            L = hl & 0x00ff;                // 5. —Ã¯⁄ «·Œ«‰… «·”›·Ï
            break;
        }
        case 0xF1: {        // POP AF
            int F = memory[SP];                  // 1. «·”Õ»… «·√Ê·Ï
            SP = (SP + 1) & 0xFFFF;
            A = memory[SP];                          // 2. «·”Õ»… «· «‰Ì… ·‹ A
            SP = (SP + 1) & 0xFFFF;
            Z = (F & 0x80) != 0;           // Ã«Â“…: Â· «·»  7 „÷ÊÌø
            break;
        }
        case 0xC5: {        // PUSH BC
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
            int bc = (B << 8) | C;           // 1. «œ„Ã H Ê L                // 2. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ hl
            bc = (bc + 1) & 0xFFFF;  // 3. “Ìœ 1 (Ã«Â“…)
            B = bc >> 8;             // 4. —Ã¯⁄ «·Œ«‰… «·⁄·Ì«
            C = bc & 0x00ff;                // 5. —Ã¯⁄ «·Œ«‰… «·”›·Ï
            break;
        }
        case 0xb1: {
            A = A | C;
            Z = (A == 0);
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
        case 0xFE: {        // CP n
            int n = memory[pc];
            Z = (A == n);
            pc += 1;
            break;
        }
        case 0xc1: {        // POP bc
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
        case 0xE6: {        // AND n
            int n = memory[pc];
            A = A & n;
            Z = (A == 0);
            pc += 1;
            break;
        }
        case 0xC4: {        // CALL NZ, nn
            int low = memory[pc];
            int high = memory[pc + 1];
            int address = (high << 8) | low;
            pc += 2;

            if (Z != true) {
                SP = (SP - 1) & 0xFFFF;
                memory[SP] = pc >> 8;       // «·⁄·Ì« „‰ ⁄‰Ê«‰ «·—ÃÊ⁄
                SP = (SP - 1) & 0xFFFF;
                memory[SP] = pc & 0xFF;     // «·”›·Ï „‰ ⁄‰Ê«‰ «·—ÃÊ⁄

                pc = address;               // —ÊÕ ⁄·Ï «·œ«·…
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
            L = (L + 1) & 0xff;
            Z = (L == 0);
            break;
        }
        case 0x24: {
            H = (H + 1) & 0xff;
            Z = (H == 0);
            break;
        }
        case 0x05: {
            B = (B - 1) & 0xff;
            Z = (B == 0);
            break;
        }
        case 0x1a: {
            int de = (D << 8) | E;
            A = memory[de];
            break;
        }
        case 0x13: {
            int de = (D << 8) | E;           // 1. «œ„Ã H Ê L                // 2. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ hl
            de = (de + 1) & 0xFFFF;  // 3. “Ìœ 1 (Ã«Â“…)
            D = de >> 8;             // 4. —Ã¯⁄ «·Œ«‰… «·⁄·Ì«
            E = de & 0x00ff;                // 5. —Ã¯⁄ «·Œ«‰… «·”›·Ï
            break;
        }
        case 0xa9: {
            A = A ^ C;
            Z = (A == 0);
            break;
        }
        case 0x22: {
            int hl = (H << 8) | L;           // 1. «œ„Ã H Ê L
            memory[hl] = A;                // 2. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ hl
            hl = (hl + 1) & 0xFFFF;  // 3. “Ìœ 1 (Ã«Â“…)
            H = hl >> 8;             // 4. —Ã¯⁄ «·Œ«‰… «·⁄·Ì«
            L = hl & 0x00ff;                // 5. —Ã¯⁄ «·Œ«‰… «·”›·Ï
            break;
        }
        case 0xc6: {        // AND n
            int n = memory[pc];
            A = (A + n) & 0xff;
            Z = (A == 0);
            pc += 1;
            break;
        }
        case 0x32: {
            int hl = (H << 8) | L;           // 1. «œ„Ã H Ê L
            memory[hl] = A;                // 2. «ﬁ—√ „‰ «·–«ﬂ—… ⁄‰œ hl
            hl = (hl - 1) & 0xFFFF;  // 3. “Ìœ 1 (Ã«Â“…)
            H = hl >> 8;             // 4. —Ã¯⁄ «·Œ«‰… «·⁄·Ì«
            L = hl & 0x00ff;                // 5. —Ã¯⁄ «·Œ«‰… «·”›·Ï
            break;
        }
        case 0xd6: {        // AND n
            int n = memory[pc];
            A = (A - n) & 0xff;
            Z = (A == 0);
            pc += 1;
            break;
        }
        case 0xb7: {
            A = A | A;
            Z = (A == 0);
            break;
        }
        case 0xd5: {        // PUSH BC
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = D;
            SP = (SP - 1) & 0xFFFF;
            memory[SP] = E;
            break;
        }
        case 0x46: {        // LD B, (HL)
            int hl = (H << 8) | L;
            B = memory[hl];
            break;
        }
        case 0x2d: {
            L = (L - 1) & 0xff;
            Z = (L == 0);
            break;
        }
        case 0x4e: {        // LD B, (HL)
            int hl = (H << 8) | L;
            C = memory[hl];
            break;
        }
        case 0x56: {        // LD B, (HL)
            int hl = (H << 8) | L;
            D = memory[hl];
            break;
        }
        case 0xAE: {        // XOR (HL)
            int hl = (H << 8) | L;
            A = A ^ memory[hl];
            Z = (A == 0);
            break;
        }
        case 0x26: {
            H = memory[pc];
            pc += 1;
            break;
        }
        case 0xCB: {
            int cb = memory[pc];
            pc += 1;

            switch (cb) {
            case 0x38: {        // SRL B
                carry = (B & 1) != 0;      // «·»  «··Ì —Õ Ìÿ·⁄ («·√ŒÌ—)
                B = B >> 1;
                Z = (B == 0);
                break;
            }
            case 0x19: {        // RR C
                int oldCarry = carry ? 0x80 : 0x00;   // carry «·ﬁœÌ„ »„ﬂ«‰ «·»  7
                carry = (C & 1) != 0;                 // «·»  «··Ì —Õ Ìÿ·⁄
                C = (C >> 1) | oldCarry;
                Z = (C == 0);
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