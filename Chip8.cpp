#include "Chip8.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

Chip8::Chip8() {
    constexpr std::array<std::uint8_t, 80> font{
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };

    for (std::size_t i{ 0 }; i < font.size(); ++i)
        memory[fontStart + i] = font[i];
}

void Chip8::loadRom(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file)
        throw std::runtime_error("Cannot open ROM: " + path);

    const std::streamoff size{ file.tellg() };
    const std::size_t available{ memory.size() - programStart };
    const std::streamoff capacity{ static_cast<std::streamoff>(available) };

    if (size <= 0 || size > capacity) throw std::runtime_error("Invalid ROM size.");

    file.seekg(0);

    std::uint8_t* start = memory.data();
    std::uint8_t* program = start + programStart;
    char* buffer = reinterpret_cast<char*>(program);
    std::streamsize count = static_cast<std::streamsize>(size);

    file.read(buffer, count);

    if (!file) throw std::runtime_error("Cannot read ROM.");
}

void Chip8::updateTimers() {
    if (delayTimer > 0)
        --delayTimer;

    if (soundTimer > 0)
        --soundTimer;
}

void Chip8::cycle() {
    checkMemory(pc, 2);

    std::uint16_t opcode{ memory[pc] };
    const std::uint8_t nn{ memory[pc + 1] };
    opcode <<= 8;
    opcode |= nn;
    pc += 2;

    const unsigned int x{ (opcode >> 8) & 0xFu };
    const unsigned int y{ (opcode >> 4) & 0xFu };
    const unsigned int n{ opcode & 0xFu };
    const std::uint16_t nnn{ static_cast<std::uint16_t>(opcode & 0xFFF) };

    switch (opcode & 0xF000) {
    case 0x0000:
        if (opcode == 0x00E0) {
            screen.fill(0);
        } else if (opcode == 0x00EE) {
            if (sp == 0)
                throw std::runtime_error("Stack underflow.");

            --sp;
            pc = stack[sp];
        } else {
            unknownOpcode(opcode);
        }
        break;

    case 0x1000:
        pc = nnn;
        break;

    case 0x2000:
        if (sp >= stack.size())
            throw std::runtime_error("Stack overflow.");

        stack[sp] = pc;
        ++sp;
        pc = nnn;
        break;

    case 0x3000:
        if (v[x] == nn)
            pc += 2;
        break;

    case 0x4000:
        if (v[x] != nn)
            pc += 2;
        break;

    case 0x5000:
        if (n != 0)
            unknownOpcode(opcode);

        if (v[x] == v[y])
            pc += 2;
        break;

    case 0x6000:
        v[x] = nn;
        break;

    case 0x7000:
        v[x] += nn;
        break;

    case 0x8000:
        executeArithmetic(x, y, opcode);
        break;

    case 0x9000:
        if (n != 0)
            unknownOpcode(opcode);

        if (v[x] != v[y])
            pc += 2;
        break;

    case 0xA000:
        index = nnn;
        break;

    case 0xB000:
        pc = nnn;
        pc += v[0];
        break;

    case 0xC000: {
        const int value{ randomByte(randomEngine) };
        v[x] = static_cast<std::uint8_t>(value & nn);
        break;
    }

    case 0xD000:
        if (n == 0)
            unknownOpcode(opcode);

        drawSprite(v[x], v[y], n);
        break;

    case 0xE000: {
        const std::uint8_t key{ v[x] };
        const bool pressed{ key < keys.size() && keys[key] };

        if (nn == 0x9E) {
            if (pressed)
                pc += 2;
        } else if (nn == 0xA1) {
            if (!pressed)
                pc += 2;
        } else {
            unknownOpcode(opcode);
        }
        break;
    }

    case 0xF000:
        executeFx(x, opcode);
        break;
    }
}

void Chip8::executeArithmetic(unsigned int x, unsigned int y, std::uint16_t opcode) {
    const std::uint8_t vx{ v[x] };
    const std::uint8_t vy{ v[y] };

    switch (opcode & 0xF) {
    case 0x0:
        v[x] = vy;
        break;

    case 0x1:
        v[x] = vx | vy;
        break;

    case 0x2:
        v[x] = vx & vy;
        break;

    case 0x3:
        v[x] = vx ^ vy;
        break;

    case 0x4: {
        const int sum{ vx + vy };

        v[x] = static_cast<std::uint8_t>(sum);
        v[0xF] = sum > 255;
        break;
    }

    case 0x5:
        v[x] = static_cast<std::uint8_t>(vx - vy);
        v[0xF] = vx >= vy;
        break;

    case 0x6:
        v[x] = static_cast<std::uint8_t>(vx >> 1);
        v[0xF] = vx & 1;
        break;

    case 0x7:
        v[x] = static_cast<std::uint8_t>(vy - vx);
        v[0xF] = vy >= vx;
        break;

    case 0xE:
        v[x] = static_cast<std::uint8_t>(vx << 1);
        v[0xF] = vx >> 7;
        break;

    default:
        unknownOpcode(opcode);
    }
}

void Chip8::executeFx(unsigned int x, std::uint16_t opcode) {
    switch (opcode & 0xFF) {
    case 0x07:
        v[x] = delayTimer;
        break;

    case 0x0A: {
        const auto key = std::find(keys.begin(), keys.end(), true);

        if (key == keys.end())
            pc -= 2;
        else
            v[x] = static_cast<std::uint8_t>(key - keys.begin());

        break;
    }

    case 0x15:
        delayTimer = v[x];
        break;

    case 0x18:
        soundTimer = v[x];
        break;

    case 0x1E:
        index += v[x];
        break;

    case 0x29: {
        const int digit{ v[x] & 0xF };
        const int offset{ digit * 5 };
        index = static_cast<std::uint16_t>(fontStart + offset);
        break;
    }

    case 0x33:
        checkMemory(index, 3);

        memory[index] = v[x] / 100;
        memory[index + 1] = (v[x] / 10) % 10;
        memory[index + 2] = v[x] % 10;
        break;

    case 0x55:
        checkMemory(index, x + 1);

        for (unsigned int reg{ 0 }; reg <= x; ++reg)
            memory[index + reg] = v[reg];
        break;

    case 0x65:
        checkMemory(index, x + 1);

        for (unsigned int reg{ 0 }; reg <= x; ++reg)
            v[reg] = memory[index + reg];
        break;

    default:
        unknownOpcode(opcode);
    }
}

void Chip8::drawSprite(std::uint8_t vx, std::uint8_t vy, unsigned int rows) {
    checkMemory(index, rows);
    v[0xF] = 0;

    const unsigned int startX{ vx % width };
    const unsigned int startY{ vy % height };
    for (unsigned int row{ 0 }; row < rows; ++row) {
        const unsigned int y{ startY + row };
        if (y >= height)
            break;

        const std::uint8_t spriteByte{ memory[index + row] };
        const unsigned int offset{ y * width };

        for (unsigned int col{ 0 }; col < 8; ++col) {
            const unsigned int x{ startX + col };
            if (x >= width)
                break;

            const unsigned int mask{ 0x80u >> col };
            if ((spriteByte & mask) == 0)
                continue;

            std::uint8_t& pixel{ screen[offset + x] };
            if (pixel != 0)
                v[0xF] = 1;

            pixel ^= 1;
        }
    }
}

void Chip8::checkMemory(std::size_t address, std::size_t count) const {
    if (address >= memory.size() || count > memory.size() - address)
        throw std::runtime_error("Memory access out of range.");
}

[[noreturn]] void Chip8::unknownOpcode(std::uint16_t opcode) const {
    const int address{ pc - 2 };
    std::ostringstream message;
    message << std::hex;
    message << "Unsupported opcode: 0x" << opcode;
    message << " at address 0x" << address;

    throw std::runtime_error(message.str());
}
