#pragma once

#include <vector>
#include <string>
#include "../Tacky.h"
#include "../utils/ArenaAllocator.h"

// Performs constant folding on a list of TACKY instructions.
std::vector<TACKY::Instruction *>
constantFold(const std::string &debugLabel,
             const std::vector<TACKY::Instruction *> &instructions,
             const Symbols::SymbolTable &symbolTable,
             ArenaAllocator &arena,
             bool debug);