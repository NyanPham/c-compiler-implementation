#pragma once

#include "../AST.h"
#include "../Symbols.h"
#include "../TypeTable.h"
#include "../Tacky.h"
#include "../Assembly.h"
#include "../Settings.h"
#include "AssemblySymbols.h"
#include "../utils/ArenaAllocator.h"

class Backend
{
public:
    Backend(Settings &settings, Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena);

    std::pair<std::vector<Assembly::Program *>, AssemblySymbols::AsmSymbolTable> generate(TACKY::Program *tacky, const std::string &file);

private:
    Settings &_settings;
    Symbols::SymbolTable &_symbolTable;
    TypeTableNS::TypeTable &_typeTable;
    ArenaAllocator &_arena;
};