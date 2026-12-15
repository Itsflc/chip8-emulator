#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>

class Chip8 {
public:
    static constexpr unsigned int width{ 64 };
    static constexpr unsigned int height{ 32 };

    std::array<std::uint8_t, width * height> screen{};
    std::array<bool, 16> keys{};

    std::uint8_t delayTimer{};
    std::uint8_t soundTimer{};

    Chip8();
    void loadRom(const std::string& path);
    void cycle();
    void updateTimers();

private:
    static constexpr std::uint16_t programStart{ 0x200 };
    static constexpr std::uint16_t fontStart{ 0x50 };

    std::array<std::uint8_t, 4096> memory{};
    std::array<std::uint8_t, 16> v{};
    std::array<std::uint16_t, 16> stack{};

    std::uint16_t index{};
    std::uint16_t pc{ programStart };
    std::size_t sp{};

    std::mt19937 randomEngine{ std::random_device{}() };
    std::uniform_int_distribution<int> randomByte{ 0, 255 };

    void executeArithmetic(unsigned int x, unsigned int y, std::uint16_t opcode);
    void executeFx(unsigned int x, std::uint16_t opcode);
    void drawSprite(std::uint8_t vx, std::uint8_t vy, unsigned int rows);
    void checkMemory(std::size_t address, std::size_t count) const;
    void unknownOpcode(std::uint16_t opcode) const;
};
