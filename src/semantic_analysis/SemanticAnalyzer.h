#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "../AST.h"
#include "../Symbols.h"
#include "../TypeTable.h"
#include "../utils/ArenaAllocator.h"

class SemanticAnalyzer
{
public:
    SemanticAnalyzer(Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena);

    AST::Program *analyze(AST::Program *ast);

    Symbols::SymbolTable &getSymbolTable();
    TypeTableNS::TypeTable &getTypeTable();

private:
    Symbols::SymbolTable &_symbolTable;
    TypeTableNS::TypeTable &_typeTable;
    ArenaAllocator &_arena;
};

#endif