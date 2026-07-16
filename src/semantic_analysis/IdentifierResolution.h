#ifndef IDENTIFIER_RESOLUTION_H
#define IDENTIFIER_RESOLUTION_H

#include <optional>
#include <string>
#include <map>
#include <vector>

#include "../AST.h"
#include "../utils/ArenaAllocator.h"

struct IdMapEntry
{
    std::string uniqueName;
    bool fromCurrentScope;
    bool hasLinkage;
};

using IdMap = std::map<std::string, IdMapEntry>;

/* Struct or Union tag */
struct TagEntry
{
    std::string uniqueTag;
    bool tagFromCurrentScope;
};

using TagMap = std::map<std::string, TagEntry>;

class IdentifierResolution
{
public:
    IdentifierResolution(ArenaAllocator &arena) : _arena(arena) {}

    IdMap copyIdentifierMap(const IdMap &idMap);
    TagMap copyTagMap(const TagMap &tagMap);

    Types::DataType resolveType(const Types::DataType &type, TagMap &tagMap);
    AST::Initializer *resolveInitializer(AST::Initializer *init, IdMap &idMap, TagMap &tagMap);
    AST::ForInit *resolveForInit(AST::ForInit *forInit, IdMap &idMap, TagMap &tagMap);
    AST::Expression *resolveExp(AST::Expression *exp, IdMap &idMap, TagMap &tagMap);
    AST::Statement *resolveStatement(AST::Statement *stmt, IdMap &idMap, TagMap &tagMap);
    std::string resolveLocalVarHelper(const std::string &name, std::optional<AST::StorageClass> storageClass, IdMap &idMap);
    AST::VariableDeclaration *resolveLocalVarDeclaration(AST::VariableDeclaration *decl, IdMap &idMap, TagMap &tagMap);
    AST::BlockItem *resolveBlockItem(AST::BlockItem *blockItem, IdMap &idMap, TagMap &tagMap);
    AST::Block resolveBlock(const AST::Block &block, IdMap &idMap, TagMap &tagMap);
    AST::Declaration *resolveLocalDeclaration(AST::Declaration *decl, IdMap &idMap, TagMap &tagMap);
    std::vector<std::string> resolveParams(const std::vector<std::string> &params, IdMap &idMap);
    AST::TypeDeclaration *resolveTagDeclaration(AST::TypeDeclaration *decl, TagMap &tagMap);
    AST::VariableDeclaration *resolveGlobalScopeVariableDeclaration(AST::VariableDeclaration *varDecl, IdMap &idMap, TagMap &tagMap);
    AST::FunctionDeclaration *resolveFunDeclaration(AST::FunctionDeclaration *decl, IdMap &idMap, TagMap &tagMap);
    AST::Declaration *resolveGlobalDeclaration(AST::Declaration *decl, IdMap &idMap, TagMap &tagMap);
    AST::Program *resolve(AST::Program *prog);

private:
    ArenaAllocator &_arena;
};

#endif