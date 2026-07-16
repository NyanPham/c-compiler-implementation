#ifndef REPLACE_PSEUDO_H
#define REPLACE_PSEUDO_H

#include <utility>
#include <map>
#include <string>

#include "Assembly.h"
#include "AssemblySymbols.h"
#include "../utils/ArenaAllocator.h"

struct ReplacementState
{
    int currOffset;
    std::map<std::string, int> offsetMap;
};

using ReplaceOperandPair = std::pair<Assembly::Operand *, ReplacementState>;
using ReplaceInstPair = std::pair<Assembly::Instruction *, ReplacementState>;

class ReplacePseudos
{
public:
    ReplacePseudos(AssemblySymbols::AsmSymbolTable &asmSymbolTable, ArenaAllocator &arena) : _asmSymbolTable{asmSymbolTable}, _arena{arena} {};

    std::pair<int, ReplacementState> calculateOffset(const std::string &name, ReplacementState &state);
    ReplacementState createInitState(int statingOffset = 0);
    ReplaceOperandPair replaceOperand(Assembly::Operand *operand, ReplacementState &state);
    ReplaceInstPair replacePseudosInInstruction(Assembly::Instruction *inst, ReplacementState &state);
    Assembly::TopLevel *replacePseudosInTopLevel(Assembly::TopLevel *topLevel);
    Assembly::Program *replacePseudos(Assembly::Program *prog);

private:
    AssemblySymbols::AsmSymbolTable &_asmSymbolTable;
    ArenaAllocator &_arena;
};

#endif