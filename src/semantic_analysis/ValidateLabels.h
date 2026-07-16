#ifndef VALIDATE_LABELS_H
#define VALIDATE_LABELS_H

#include <string>
#include <set>
#include <functional>

#include "../AST.h"
#include "../utils/ArenaAllocator.h"

class ValidateLabels
{
public:
    ValidateLabels(ArenaAllocator &arena) : _arena(arena) {}

    AST::Statement *collectLabelsFromStatement(std::set<std::string> &definedLabels, std::set<std::string> &usedLabels, AST::Statement *stmt, std::function<std::string(const std::string &)> transformLabel);
    AST::BlockItem *collectLabelsFromBlockItem(std::set<std::string> &definedLabels, std::set<std::string> &usedLabels, AST::BlockItem *blockItem, std::function<std::string(const std::string &)> transformLabel);
    AST::FunctionDeclaration *validateLabelsInFun(AST::FunctionDeclaration *fnDecl);
    AST::Declaration *validateLabelsInDecl(AST::Declaration *decl);
    AST::Program *validateLabels(AST::Program *prog);

private:
    ArenaAllocator &_arena;
};

#endif