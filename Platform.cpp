#include "Platform.h"
#include "Chip8.h"

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace {
constexpr unsigned int scale{ 10 };
using Key = sf::Keyboard::Scancode;


constexpr std::array<Key, 16> keyMapping{
    Key::X,    Key::Num1, Key::Num2, Key::Num3, // 0–3
    Key::Q,    Key::W,    Key::E,    Key::A,    // 4–7
    Key::S,    Key::D,    Key::Z,    Key::C,    // 8–B
    Key::Num4, Key::R,    Key::F,    Key::V     // C–F
};

bool handle_events(sf::RenderWindow& window) {
    while (const auto event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>())
            return false;

        const auto* key = event->getIf<sf::Event::KeyPressed>();
        if (key && key->scancode == Key::Escape)
            return false;
    }

    return true;
}

void update_keyboard(Chip8& chip, const sf::RenderWindow& window) {
    if (!window.hasFocus()) {
        chip.keys.fill(false);
        return;
    }

    for (std::size_t key{ 0 }; key < chip.keys.size(); ++key)
        chip.keys[key] = sf::Keyboard::isKeyPressed(keyMapping[key]);
}

void draw_screen(sf::RenderWindow& window, const Chip8& chip) {
    sf::RectangleShape pixel({ scale, scale });
    pixel.setFillColor(sf::Color::White);
    window.clear(sf::Color::Black);

    for (unsigned int y{ 0 }; y < Chip8::height; ++y) {
        const unsigned int offset{ y * Chip8::width };
        const float pixelY{ static_cast<float>(y * scale) };

        for (unsigned int x{ 0 }; x < Chip8::width; ++x) {
            if (chip.screen[offset + x] == 0)
                continue;

            const float pixelX{ static_cast<float>(x * scale) };
            pixel.setPosition({ pixelX, pixelY });
            window.draw(pixel);
        }
    }

    window.display();
}

sf::SoundBuffer make_sound_buffer() {
    constexpr unsigned int sampleRate{ 44100 };
    constexpr unsigned int frequency{ 441 };
    constexpr unsigned int period{ sampleRate / frequency };
    constexpr std::int16_t amplitude{ 3000 };

    std::array<std::int16_t, sampleRate / 10> samples{};
    for (std::size_t i{ 0 }; i < samples.size(); ++i) {
        const std::size_t phase{ i % period };
        if (phase < period / 2)
            samples[i] = amplitude;
        else
            samples[i] = -amplitude;
    }

    sf::SoundBuffer buffer;
    const bool loaded{ buffer.loadFromSamples(
        samples.data(), samples.size(), 1, sampleRate, { sf::SoundChannel::Mono }
    ) };

    if (!loaded) throw std::runtime_error("Cannot create sound buffer.");

    return buffer;
}

void update_sound(sf::Sound& sound, bool shouldPlay) {
    const bool playing{ sound.getStatus() == sf::SoundSource::Status::Playing };
    if (playing == shouldPlay)
        return;

    if (shouldPlay)
        sound.play();
    else
        sound.stop();
}

void run_loop(Chip8& chip, sf::RenderWindow& window, sf::Sound& sound) {
    constexpr double cpuStep{ 1.0 / 700.0 };
    constexpr double timerStep{ 1.0 / 60.0 };
    double cpuAccumulator{};
    double timerAccumulator{};
    sf::Clock clock;

    while (handle_events(window)) {
        update_keyboard(chip, window);

        const sf::Time delta{ clock.restart() };
        double elapsed{ delta.asSeconds() };
        if (elapsed > 0.1)
            elapsed = 0.1;

        cpuAccumulator += elapsed;
        timerAccumulator += elapsed;

        while (cpuAccumulator >= cpuStep) {
            chip.cycle();
            cpuAccumulator -= cpuStep;
        }

        update_sound(sound, chip.soundTimer > 0);

        const bool frameDue{ timerAccumulator >= timerStep };
        while (timerAccumulator >= timerStep) {
            chip.updateTimers();
            timerAccumulator -= timerStep;
        }

        if (frameDue)
            draw_screen(window, chip);

        sf::sleep(sf::milliseconds(1));
    }
}
}

void run_emulator(Chip8& chip) {
    constexpr unsigned int width{ Chip8::width * scale };
    constexpr unsigned int height{ Chip8::height * scale };
    const sf::VideoMode mode({ width, height });
    sf::RenderWindow window(mode, "CHIP-8", sf::Style::Titlebar | sf::Style::Close);
    window.setKeyRepeatEnabled(false);

    const sf::SoundBuffer buffer{ make_sound_buffer() };
    sf::Sound sound(buffer);
    sound.setLooping(true);
    sound.setVolume(20.f);

    run_loop(chip, window, sound);
}
