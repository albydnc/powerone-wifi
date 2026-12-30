#pragma once
// Human-readable Aurora state and model names (protocol rel. 4.2, command 50/58).

#include <stdint.h>

namespace names {
const char* globalState(uint8_t code);
const char* inverterState(uint8_t code);
const char* dcdcState(uint8_t code);
const char* alarm(uint8_t code);
const char* model(char versionPart1);
}  // namespace names
