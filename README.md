# Эмулятор CHIP-8

Эмулятор классического CHIP-8 на C++17 для Windows. Ядро выполняет инструкции ROM, а SFML 3 отвечает за окно, клавиатуру и звук. В папке [`roms`](roms) лежат игры **Dino Run** и **Br8kout**, скачанные для проверки эмулятора.

| Pong | Dino Run | Br8kout |
| :---: | :---: | :---: |
| ![Две ракетки и мяч](docs/pong.png) | ![Динозавр в прыжке](docs/dino.png) | ![Платформа, мяч и кирпичи](docs/br8kout.png) |
| Левая ракетка ↑ `1` ↓ `Q`<br>Правая ракетка ↑ `4` ↓ `R` | Прыжок `W` | Влево `A`<br>Вправо `D` |

Чтобы сыграть в **Pong**, [скачайте ROM из коллекции kripod](https://raw.githubusercontent.com/kripod/chip8-roms/master/games/Pong%20%5BPaul%20Vervalin%2C%201990%5D.ch8) и сохраните его как `roms\Pong.ch8`.

## Сборка и запуск

1. Установите Visual Studio 2022 с компонентами для разработки классических приложений на C++.
2. Скачайте [SFML 3.0.2 для Visual C++ 2022, 64-bit](https://www.sfml-dev.org/download/sfml/3.0.2/). Распакуйте папку `SFML-3.0.2` рядом с [Chip8.sln](Chip8.sln). Внутри неё должны быть `include`, `lib` и `bin`.
3. Откройте решение, выберите **Release · x64** и нажмите **Ctrl+F5**.
4. Когда в консоли появится `ROM path:`, введите `roms\DinoRun.ch8`. Для выхода из игры нажмите **Esc**.

Можно сразу передать путь к ROM из PowerShell. Выполните одну из команд в папке проекта после сборки.

```powershell
.\bin\x64\Release\Chip8.exe roms\DinoRun.ch8
.\bin\x64\Release\Chip8.exe roms\Br8kout.ch8
.\bin\x64\Release\Chip8.exe roms\test.ch8

# После скачивания Pong
.\bin\x64\Release\Chip8.exe roms\Pong.ch8
```

При сборке папка `roms` и библиотеки SFML копируются в каталог с `Chip8.exe`. Для быстрой проверки запустите [`roms\test.ch8`](roms/test.ch8). В центре экрана появится надпись **C0DE**.

## Клавиатура

Каждой клавише CHIP-8 соответствует физическая клавиша на компьютере. Переключать раскладку не нужно.

```text
   CHIP-8            Клавиатура
  1 2 3 C             1 2 3 4
  4 5 6 D             Q W E R
  7 8 9 E             A S D F
  A 0 B F             Z X C V
```

## Как устроен эмулятор

- [main.cpp](main.cpp) ищет ROM в рабочей папке, затем рядом с исполняемым файлом.
- [Chip8.cpp](Chip8.cpp) загружает программу с адреса `0x200`, выполняет команды и рисует спрайты на монохромном экране 64 × 32. Из 4096 байт памяти под ROM доступно 3584 байта.
- [Platform.cpp](Platform.cpp) выводит изображение в окно 640 × 320, опрашивает клавиатуру и воспроизводит звук. Процессор выполняет около 700 команд в секунду, таймеры обновляются с частотой 60 Гц.

Поддерживается базовый CHIP-8 без расширений Super-CHIP и XO-CHIP.

## Источники

- За основу проекта я взял статью Тобиаса Лангхоффа [Guide to making a CHIP-8 emulator](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/).
- [Pong](https://github.com/chip-8/chip-8-database/blob/master/database/programs.json#L673-L683) (Paul Vervalin, 1990). В репозиторий входит только [кадр игры](docs/pong.png).
- [Dino Run](roms/DinoRun.ch8) (Andrezinrc) и [Br8kout](roms/Br8kout.ch8) (SharpenedSpoon) взяты из [CHIP-8 Archive](https://github.com/JohnEarnest/chip8Archive#licensing) и распространяются на условиях [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

## Лицензия

Код эмулятора распространяется по [лицензии MIT](LICENSE).
