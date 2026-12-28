#pragma once
#include <cstdint>
#include <cstddef>
#define PROGMEM
#define pgm_read_byte(value) (*(value))
#define pgm_read_word(value) (*(value))
#define pgm_read_dword(value) (*(value))
