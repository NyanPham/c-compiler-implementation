#ifndef COLLECT_SWITCH_CASES_H
#define COLLECT_SWITCH_CASES_H

#include <optional>
#include <string>
#include <map>

#include "../AST.h"
#include "../Types.h"
#include "../utils/ArenaAllocator.h"

using OptSwitchCtx = std::optional<std::pair<Types::DataType, AST::CaseMap>>;

class CollectSwitchCases
{
public:
    CollectSwitchCases(ArenaAllocator &arena) : _arena(arena) {}

    std::tuple<OptSwitchCtx, AST::Statement *, std::string> analyzeCaseOrDefault(std::shared_ptr<Constants::Const> key, OptSwitchCtx optSwitchCtx, const std::string &lbl, AST::Statement *innerStmt);
    std::pair<OptSwitchCtx, AST::Statement *> analyzeStatement(AST::Statement *stmt, OptSwitchCtx optSwitchCtx);
    std::pair<OptSwitchCtx, AST::BlockItem *> analyzeBlockItem(AST::BlockItem *blkItem, OptSwitchCtx optSwitchCtx);
    std::pair<OptSwitchCtx, AST::Block> analyzeBlock(const AST::Block &blk, OptSwitchCtx optSwitchCtx);
    AST::FunctionDeclaration *analyzeFunctionDeclaration(AST::FunctionDeclaration *funDef);
    AST::Declaration *analyzeDeclaration(AST::Declaration *decl);
    AST::Program *analyzeSwitches(AST::Program *prog);

private:
    ArenaAllocator &_arena;
};

#endif