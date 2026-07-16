#pragma once

#include <string>
#include "../Tacky.h"
#include "../Symbols.h"
#include "../Settings.h"
#include "../utils/ArenaAllocator.h"

// Main optimization pipeline for a TACKY program.
TACKY::Program *optimize(
    const Settings &settings,
    const std::string &srcFile,
    TACKY::Program *tackyProgram,
    const Symbols::SymbolTable &symbolTable,
    ArenaAllocator &arena);