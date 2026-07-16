#include "Backend.h"
#include "../TackyGen.h"
#include "../optimizations/Optimize.h"
#include "CodeGen.h"
#include "../optimizations/AddressTaken.h"
#include "RegAlloc.h"
#include "ReplacePseudos.h"
#include "InstructionFixup.h"

Backend::Backend(Settings &settings, Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena)
    : _settings(settings), _symbolTable(symbolTable), _typeTable(typeTable), _arena(arena) {}

std::pair<std::vector<Assembly::Program *>, AssemblySymbols::AsmSymbolTable> Backend::generate(TACKY::Program *tacky, const std::string &file)
{
    auto codeGen = CodeGen(_symbolTable, _typeTable, _arena);
    auto asmProg = codeGen.gen(tacky);

    auto aliasedPseudos = analyzeProgram(tacky->getTopLevels());
    auto regAllocedAsmProg = allocateRegisters(aliasedPseudos, asmProg, codeGen.getAsmSymbolTable(), _settings, _arena);

    auto replacePseudos = ReplacePseudos(codeGen.getAsmSymbolTable(), _arena);
    auto replacedAsm = replacePseudos.replacePseudos(regAllocedAsmProg);

    auto instructionFixup = InstructionFixup(codeGen.getAsmSymbolTable(), _arena);
    auto fixedupAsm = instructionFixup.fixupProgram(replacedAsm);

    return {
        {asmProg, regAllocedAsmProg, replacedAsm, fixedupAsm},
        codeGen.getAsmSymbolTable()};
}