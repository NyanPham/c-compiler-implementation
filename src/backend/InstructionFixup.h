#ifndef INSTRUCTION_FIXUP_H
#define INSTRUCTION_FIXUP_H

#include <string>
#include <vector>
#include <set>

#include "Assembly.h"
#include "AssemblySymbols.h"
#include "../utils/ArenaAllocator.h"

class InstructionFixup
{
public:
    InstructionFixup(AssemblySymbols::AsmSymbolTable &asmSymbolTable, ArenaAllocator &arena) : _asmSymbolTable{asmSymbolTable}, _arena{arena} {};

    std::vector<Assembly::Instruction *> fixupInstruction(
        Assembly::Instruction *inst,
        const std::vector<Assembly::RegName> &calleeSavedRegs);

    Assembly::TopLevel *fixupTopLevel(Assembly::TopLevel *topLevel);
    Assembly::Program *fixupProgram(Assembly::Program *prog);

private:
    AssemblySymbols::AsmSymbolTable &_asmSymbolTable;
    ArenaAllocator &_arena;
};

#endif