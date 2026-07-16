#ifndef REGALLOC_H
#define REGALLOC_H

#include <string>
#include <set>
#include "Assembly.h"
#include "AssemblySymbols.h"
#include "../utils/ArenaAllocator.h"

class Settings;
Assembly::Program *allocateRegisters(
    const std::set<std::string> &aliasedPseudos,
    Assembly::Program *program,
    AssemblySymbols::AsmSymbolTable &asmSymbol,
    Settings &settings,
    ArenaAllocator &arena);

#endif