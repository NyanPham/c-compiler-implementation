#ifndef LOOP_LABELING_H
#define LOOP_LABELING_H

#include <optional>
#include <string>

#include "../AST.h"
#include "../utils/ArenaAllocator.h"

class LoopLabeling
{
public:
    LoopLabeling(ArenaAllocator &arena) : _arena(arena) {}

    AST::Statement *labelStatement(AST::Statement *stmt, std::optional<std::string> currBreakId, std::optional<std::string> currContinueId);
    AST::BlockItem *labelBlockItem(AST::BlockItem *blockItem, std::optional<std::string> currBreakId, std::optional<std::string> currContinueId);
    AST::Block labelBlock(const AST::Block &block, std::optional<std::string> currBreakId, std::optional<std::string> currContinueId);
    AST::Declaration *labelDeclaration(AST::Declaration *decl);
    AST::Program *labelLoops(AST::Program *prog);

private:
    ArenaAllocator &_arena;
};

#endif