#include "chip8.hpp"
#include <algorithm>
#include <cstddef>
#include <random>

CHIP8::CHIP8() { reset(); }

void CHIP8::reset() {
  running = true;
  opcode = 0;
  I = 0;
  pc = 0x200;
  sp = 0;
  delay_timer = 0;
  sound_timer = 0;
  memory.fill(0);
  V.fill(0);
  stack.fill(0);
  gfx.fill(0);
  keys.fill(false);

  std::array<std::uint8_t, 80> chip8_fontset{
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

  std::copy(chip8_fontset.begin(), chip8_fontset.end(), memory.begin() + 0x050);
}

bool CHIP8::loadROM(const std::vector<std::uint8_t> &rom) {

  constexpr std::size_t program_start = 0x200;
  constexpr std::size_t memory_size = 4096;

  if (rom.empty() || rom.size() > memory_size - program_start) {
    return false;
  }

  reset();

  std::copy(rom.begin(), rom.end(), memory.begin() + program_start);

  return true;
}

void CHIP8::cycle() {

  if (!running) {
    return;
  }

  if (pc >= memory.size() - 1) {
    running = false;
    return;
  }

  opcode = (static_cast<std::uint16_t>(memory[pc]) << 8) | memory[pc + 1];
  pc += 2;

  const std::uint8_t x = (opcode >> 8) & 0x0F;
  const std::uint8_t y = (opcode >> 4) & 0x0F;
  const std::uint8_t kk = opcode & 0x00FF;
  const std::uint16_t nnn = opcode & 0x0FFF;

  switch (opcode & 0xF000) {

  case 0x0000:
    if (opcode == 0x00E0) {
      gfx.fill(0);
    } else if (opcode == 0x00EE) {
      if (sp == 0) {
        running = false;
      } else {
        pc = stack[--sp];
      }
    }
    break;

  case 0x1000:
    pc = nnn;
    break;

  case 0x2000:
    if (sp >= stack.size()) {
      running = false;
    } else {
      stack[sp++] = pc;
      pc = nnn;
    }

  case 0x3000:
    if (V[x] == kk) {
      pc += 2;
    }
    break;

  case 0x4000:
    if (V[x] != kk) {
      pc += 2;
    }
    break;

  case 0x5000:
    if ((opcode & 0x000F) == 0x0000 && V[x] == V[y]) {
      pc += 2;
    }
    break;

  case 0x6000:
    V[x] = kk;
    break;

  case 0x7000:
    V[x] = static_cast<std::uint8_t>(V[x] + kk);
    break;

  case 0x8000:
    switch (opcode & 0x000F) {
    case 0x0:
      V[x] = V[y];
      break;

    case 0x1:
      V[x] |= V[y];
      break;

    case 0x2:
      V[x] &= V[y];
      break;

    case 0x3:
      V[x] ^= V[y];
      break;

    case 0x4: {
      const std::uint16_t sum = static_cast<std::uint16_t>(V[x]) + V[y];

      V[x] = static_cast<std::uint8_t>(sum & 0xFF);
      V[0xF] = (sum > 0xFF) ? 1 : 0;
      break;
    }

    case 0x5: {
      const std::uint8_t vx = V[x];
      const std::uint8_t vy = V[y];

      V[x] = static_cast<std::uint8_t>(vx - vy);
      V[0xF] = (vx >= vy) ? 1 : 0;
      break;
    }

    case 0x6: {
      const std::uint8_t old_vx = V[x];

      V[x] = static_cast<std::uint8_t>(old_vx >> 1);
      V[0xF] = old_vx & 0x01;
      break;
    }

    case 0x7: {
      const std::uint8_t vx = V[x];
      const std::uint8_t vy = V[y];

      V[x] = static_cast<std::uint8_t>(vy - vx);
      V[0xF] = (vy >= vx) ? 1 : 0;
      break;
    }

    case 0xE: {
      const std::uint8_t old_vx = V[x];

      V[x] = static_cast<std::uint8_t>(old_vx << 1);
      V[0xF] = (old_vx >> 7) & 0x01;
      break;
    }
    }
    break;
  case 0x9000:
    if ((opcode & 0x000F) == 0x0000 && V[x] != V[y]) {
      pc += 2;
    }
    break;

  case 0xA000:
    I = nnn;
    break;

  case 0xB000:
    pc = (opcode & 0x0FFF) + V[0];
    break;

  case 0xC000: {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<unsigned int> distribution(0, 255);

    const auto random_byte = static_cast<std::uint8_t>(distribution(rng));

    V[x] = random_byte & kk;
    break;
  }

  case 0xD000: {
    const std::uint8_t start_x = V[x];
    const std::uint8_t start_y = V[y];
    const std::uint8_t height = opcode & 0x000F;

    V[0xF] = 0;

    for (std::uint8_t row = 0; row < height; row++) {
      const std::size_t sprite_address = static_cast<std::size_t>(I) + row;
      if (sprite_address >= memory.size()) {
        running = false;
        break;
      }

      const std::uint8_t sprite_byte = memory[sprite_address];

      for (std::uint8_t col = 0; col < 8; ++col) {
        const bool sprite_pixel = (sprite_byte & (0x80 >> col)) != 0;

        if (!sprite_pixel) {
          continue;
        }

        const std::size_t screen_x = (start_x + col) % 64;
        const std::size_t screen_y = (start_y + row) % 32;
        const std::size_t pixel_index = screen_y * 64 + screen_x;

        if (gfx[pixel_index] != 0) {
          V[0xF] = 1;
        }
        gfx[pixel_index] ^= 1;
      }
    }
  } break;

  case 0xE000: {
    if ((opcode & 0x00FF) == 0x009E) {
      const std::uint8_t key = V[x];

      if (key < keys.size() && keys[key]) {
        pc += 2;
      }
    }

    if ((opcode & 0x00FF) == 0x00A1) {
      const std::uint8_t key = V[x];

      if (key < keys.size() && !keys[key]) {
        pc += 2;
      }
    }
  } break;

  case 0xF000: {

    if ((opcode & 0x000F) == 0x0007) {
      V[x] = delay_timer;
    }
    if ((opcode & 0x000F) == 0x000A) {
      bool key_found = false;

      for (std::uint8_t key = 0; key < keys.size(); ++key) {
        if (keys[key]) {
          V[x] = key;
          key_found = true;
          break;
        }
      }

      if (!key_found) {
        pc -= 2;
      }
    }
    if ((opcode & 0x00FF) == 0x0015) {
      delay_timer = V[x];
    }
    if ((opcode & 0x00FF) == 0x0018) {
      sound_timer = V[x];
    }
    if ((opcode & 0x00FF) == 0x001E) {
      I += V[x];
    }
    if ((opcode & 0x00FF) == 0x0029) {
      I = 0x050 + (V[x] * 5);
    }
    if ((opcode & 0x00FF) == 0x0033) {
      const std::uint8_t value = V[x];

      if (I + 2 < memory.size()) {
        memory[I] = value / 100;
        memory[I + 1] = (value / 10) % 10;
        memory[I + 2] = value % 10;
      } else {
        running = false;
      }
    }
    if ((opcode & 0x00FF) == 0x0055) {
      if (static_cast<std::size_t>(I) + x >= memory.size()) {
        running = false;
        break;
      }
      for (std::size_t i = 0; i <= x; ++i) {
        memory[I + i] = V[i];
      }
    } else if ((opcode & 0x00FF) == 0x0065) {
      if (static_cast<std::size_t>(I) + x >= memory.size()) {
        running = false;
        break;
      }
      for (std::size_t i = 0; i <= x; ++i) {
        V[i] = memory[I + i];
      }
    }
  }

  default:
    break;
  }
}

void CHIP8::setKey(std::uint8_t key, bool pressed) {
  if (key < keys.size()) {
    keys[key] = pressed;
  }
}

void CHIP8::tickTimers() {
  if (delay_timer > 0) {
    --delay_timer;
  }

  if (sound_timer > 0) {
    --sound_timer;
  }
}

const std::array<std::uint8_t, 64 * 32> &CHIP8::display() const { return gfx; }

bool CHIP8::isRunning() const { return running; }
