#include "chip8.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <raylib.h>
#include <vector>

auto main(int argc, char *argv[]) -> int {
  if (argc < 2) {
    std::cerr << "Usage: chip8 <rom-file>\n";
    return 1;
  }

  // Read rom-bytes
  std::ifstream file(argv[1], std::ios::binary);
  if (!file) {
    std::cerr << "Could not open ROM file: " << argv[1] << '\n';
    return 1;
  }

  std::vector<std::uint8_t> rom;
  char byte;
  while (file.get(byte)) {
    rom.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(byte)));
  }

  CHIP8 chip8;
  if (!chip8.loadROM(rom)) {
    std::cerr << "Could not load ROM. \n";
    return 1;
  }

  constexpr int scale = 10;
  constexpr int screen_width = 64 * scale;
  constexpr int screen_height = 32 * scale;

  InitWindow(screen_width, screen_height, "Chip-8 emulator");
  SetTargetFPS(60);

  const int key_map[16] = {KEY_X,    KEY_ONE, KEY_TWO, KEY_THREE, KEY_Q, KEY_W,
                           KEY_E,    KEY_A,   KEY_S,   KEY_D,     KEY_Z, KEY_C,
                           KEY_FOUR, KEY_R,   KEY_F,   KEY_V};

  double cycle_accumulator = 0.0;
  double timer_accumulator = 0.0;
  constexpr double cycles_per_second = 700.0;

  while (!WindowShouldClose() && chip8.isRunning()) {
    const double frame_time = GetFrameTime();

    for (int key = 0; key < 16; ++key) {
      chip8.setKey(static_cast<std::uint8_t>(key), IsKeyDown(key_map[key]));
    }

    cycle_accumulator += frame_time;
    while (cycle_accumulator >= 1) {
      chip8.cycle();
      cycle_accumulator -= 1.0 / cycles_per_second;
    }

    timer_accumulator += frame_time;
    while (timer_accumulator >= 1.0 / 60.0) {
      chip8.tickTimers();
      timer_accumulator -= 1.0 / 60.0;
    }

    BeginDrawing();
    ClearBackground(BLACK);

    const auto &pixels = chip8.display();
    for (int y = 0; y < 32; ++y) {
      for (int x = 0; x < 64; ++x) {
        if (pixels[y * 64 + x] != 0) {
          DrawRectangle(x * scale, y * scale, scale, scale, WHITE);
        }
      }
    }

    EndDrawing();
  }

  CloseWindow();

  return 0;
}
