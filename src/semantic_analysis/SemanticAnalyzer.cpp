#include "SemanticAnalyzer.h"
#include "IdentifierResolution.h"
#include "ValidateLabels.h"
#include "LoopLabeling.h"
#include "CollectSwitchCases.h"
#include "TypeChecker.h"

SemanticAnalyzer::SemanticAnalyzer(Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena)
    : _symbolTable(symbolTable), _typeTable(typeTable), _arena(arena) {}

AST::Program *SemanticAnalyzer::analyze(AST::Program *ast)
{
    auto idResolver = IdentifierResolution(_arena);
    auto transformedAst = idResolver.resolve(ast);

    auto validateLabels = ValidateLabels(_arena);
    auto validatedAst = validateLabels.validateLabels(transformedAst);

    auto loopLabeler = LoopLabeling(_arena);
    auto labeledAst = loopLabeler.labelLoops(validatedAst);

    auto typeChecker = TypeChecker(_symbolTable, _typeTable, _arena);
    auto typeCheckedAst = typeChecker.typeCheck(labeledAst);

    auto switchCasesCollector = CollectSwitchCases(_arena);
    auto finalAst = switchCasesCollector.analyzeSwitches(typeCheckedAst);

    return finalAst;
}

Symbols::SymbolTable &SemanticAnalyzer::getSymbolTable()
{
    return _symbolTable;
}

TypeTableNS::TypeTable &SemanticAnalyzer::getTypeTable()
{
    return _typeTable;
}