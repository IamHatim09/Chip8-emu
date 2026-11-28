#pragma once

#include <array>
#include <cstdint>
#include <vector>

class CHIP8 {
private:
  // simple flag to indicate if running or not
  bool running = false;

  // The CHIP-8 has 35 opcodes which are all 2 bytes long
  std::uint16_t opcode = 0;

  // The CHIP-8 has 4KB memory in total
  // The system memory map is as follows:
  //
  //   0x000-0x1FF - CHIP-8 interpreter (contains font set in emu)
  //   0x050-0x0A0 - Used for the built-in 4 x 5 pixel font set (0 to F)
  //   0x200-0xFFF - Program ROM and work RAM
  std::array<std::uint8_t, 4096> memory{};

  // The CHIP-8 has 15 8-bit general purpose registers named V0, V1, up to VE.
  std::array<std::uint8_t, 16> V{};

  // There is an Index register (I) and a program counter (pc)
  std::uint16_t I = 0;
  std::uint16_t pc = 0x200;

  std::array<std::uint16_t, 16> stack{};
  std::uint8_t sp = 0;

  // The graphics of CHIP-8 are black and white and the screen has a
  // total of 2048 pixels (64 x 32)
  std::array<std::uint8_t, 64 * 32> gfx{};
  std::array<bool, 16> keys{};

  // Timer for sound and game events
  std::uint8_t delay_timer = 0;
  std::uint8_t sound_timer = 0;

public:
  CHIP8(); // Constructor declaration
  // Clears registers, memory, timers, keys, and displays; Puts the emulator in
  // starting mode
  void reset();

  // Loads the ROM files
  bool loadROM(const std::vector<std::uint8_t> &rom);

  // Performs one CPU step; fetches an opcode from memory, decodes it, and
  // executes it.
  void cycle();

  // Updates display and sound timers
  void tickTimers();

  // Updates whether of the 16 CHIP-8 keys is currently pressed
  void setKey(std::uint8_t key, bool pressed);

  // Gives renderer read-only access to the 64 x 32 display buffer.
  const std::array<std::uint8_t, 64 * 32> &display() const;

  // Lets the main loop check whether the emulator should keep running.
  bool isRunning() const;
};
