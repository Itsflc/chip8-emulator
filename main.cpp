#include "Chip8.h"
#include "Platform.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

std::string find_rom(const std::filesystem::path& path, const std::filesystem::path& directory) {
    if (path.is_relative() && !std::filesystem::is_regular_file(path)) {
        const std::filesystem::path local{ directory / path };
        if (std::filesystem::is_regular_file(local))
            return local.string();
    }

    return path.string();
}

std::string read_rom_path(int argc, char* argv[]) {
    const std::filesystem::path executable{ argv[0] };
    if (argc >= 2)
        return find_rom(argv[1], executable.parent_path());

    while (true) {
        std::cout << "ROM path: ";
        std::string input;
        if (!std::getline(std::cin, input) || input.empty())
            return {};

        if (input.size() >= 2 && input.front() == '"' && input.back() == '"')
            input = input.substr(1, input.size() - 2);

        const std::string path{ find_rom(input, executable.parent_path()) };
        if (std::filesystem::is_regular_file(path))
            return path;

        std::cout << "ROM not found.\n";
    }
}

int main(int argc, char* argv[]) {
    try {
        const std::string path{ read_rom_path(argc, argv) };
        if (path.empty())
            return 0;

        Chip8 chip;
        chip.loadRom(path);
        run_emulator(chip);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
