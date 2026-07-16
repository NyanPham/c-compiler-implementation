#include <optional>
#include <string>
#include <stdexcept>

#include "../AST.h"
#include "LoopLabeling.h"
#include "../UniqueIds.h"

AST::Statement *LoopLabeling::labelStatement(AST::Statement *stmt, std::optional<std::string> currBreakId, std::optional<std::string> currContinueId)
{
    switch (stmt->getType())
    {
    case AST::NodeType::Break:
    {
        if (!currBreakId.has_value())
        {
            throw std::runtime_error("Break outside of loop!");
        }

        return _arena.alloc<AST::Break>(currBreakId.value());
    }
    case AST::NodeType::Continue:
    {
        if (!currContinueId.has_value())
        {
            throw std::runtime_error("Continue outside of loop!");
        }

        return _arena.alloc<AST::Continue>(currContinueId.value());
    }
    case AST::NodeType::While:
    {
        auto whileStmt = static_cast<AST::While *>(stmt);
        auto newId = UniqueIds::makeLabel("while");

        return _arena.alloc<AST::While>(whileStmt->getCondition(), labelStatement(whileStmt->getBody(), newId, newId), newId);
    }
    case AST::NodeType::DoWhile:
    {
        auto doWhileStmt = static_cast<AST::DoWhile *>(stmt);
        auto newId = UniqueIds::makeLabel("do_while");

        return _arena.alloc<AST::DoWhile>(
            labelStatement(doWhileStmt->getBody(), newId, newId),
            doWhileStmt->getCondition(),
            newId);
    }
    case AST::NodeType::For:
    {
        auto forStmt = static_cast<AST::For *>(stmt);
        auto newId = UniqueIds::makeLabel("for");

        return _arena.alloc<AST::For>(
            forStmt->getInit(),
            forStmt->getCondition(),
            forStmt->getPost(),
            labelStatement(forStmt->getBody(), newId, newId),
            newId);
    }
    case AST::NodeType::Compound:
    {
        auto compoundStmt = static_cast<AST::Compound *>(stmt);
        return _arena.alloc<AST::Compound>(labelBlock(compoundStmt->getBlock(), currBreakId, currContinueId));
    }
    case AST::NodeType::If:
    {
        auto ifStmt = static_cast<AST::If *>(stmt);
        return _arena.alloc<AST::If>(
            ifStmt->getCondition(),
            labelStatement(ifStmt->getThenClause(), currBreakId, currContinueId),
            ifStmt->getElseClause() != nullptr ? labelStatement(ifStmt->getElseClause(), currBreakId, currContinueId) : nullptr);
    }
    case AST::NodeType::LabeledStatement:
    {
        auto labeledStmt = static_cast<AST::LabeledStatement *>(stmt);
        return _arena.alloc<AST::LabeledStatement>(
            labeledStmt->getLabel(),
            labelStatement(labeledStmt->getStatement(), currBreakId, currContinueId));
    }
    case AST::NodeType::Switch:
    {
        auto switchStmt = static_cast<AST::Switch *>(stmt);
        auto newBreakId = UniqueIds::makeLabel("switch");

        return _arena.alloc<AST::Switch>(
            switchStmt->getControl(),
            labelStatement(switchStmt->getBody(), newBreakId, currContinueId),
            switchStmt->getOptCases(),
            newBreakId);
    }
    case AST::NodeType::Case:
    {
        auto caseStmt = static_cast<AST::Case *>(stmt);

        return _arena.alloc<AST::Case>(
            caseStmt->getValue(),
            labelStatement(caseStmt->getBody(), currBreakId, currContinueId),
            caseStmt->getId());
    }
    case AST::NodeType::Default:
    {
        auto defaultStmt = static_cast<AST::Default *>(stmt);

        return _arena.alloc<AST::Default>(
            labelStatement(defaultStmt->getBody(), currBreakId, currContinueId),
            defaultStmt->getId());
    }
    case AST::NodeType::Null:
    case AST::NodeType::Return:
    case AST::NodeType::ExpressionStmt:
    case AST::NodeType::Goto:
        return stmt;
    default:
        throw std::runtime_error("Internal Error: Unknown statement type!");
    }
}

AST::BlockItem *LoopLabeling::labelBlockItem(AST::BlockItem *blockItem, std::optional<std::string> currBreakId, std::optional<std::string> currContinueId)
{
    switch (blockItem->getType())
    {
    case AST::NodeType::FunctionDeclaration:
    case AST::NodeType::VariableDeclaration:
    case AST::NodeType::TypeDeclaration:
        return blockItem;
    default:
        return labelStatement(static_cast<AST::Statement *>(blockItem), currBreakId, currContinueId);
    }
}

AST::Block LoopLabeling::labelBlock(const AST::Block &block, std::optional<std::string> currBreakId, std::optional<std::string> currContinueId)
{
    auto labeledBlock = AST::Block{};

    for (auto blockItem : block)
    {
        auto labeledBlockitem = labelBlockItem(blockItem, currBreakId, currContinueId);
        labeledBlock.push_back(labeledBlockitem);
    }

    return labeledBlock;
}

AST::Declaration *LoopLabeling::labelDeclaration(AST::Declaration *decl)
{
    if (auto fnDecl = dynamic_cast<AST::FunctionDeclaration *>(decl))
    {
        if (fnDecl->getBody() == nullptr)
            return fnDecl;

        AST::Block *resolvedBody = _arena.alloc<AST::Block>(labelBlock(*fnDecl->getBody(), std::nullopt, std::nullopt));

        return _arena.alloc<AST::FunctionDeclaration>(
            fnDecl->getName(),
            fnDecl->getParams(),
            resolvedBody,
            fnDecl->getFunType(),
            fnDecl->getOptStorageClass());
    }
    else
    {
        return decl;
    }
}

AST::Program *LoopLabeling::labelLoops(AST::Program *prog)
{
    std::vector<AST::Declaration *> labeledDecls;
    labeledDecls.reserve(prog->getDeclarations().size());

    for (auto decl : prog->getDeclarations())
    {
        labeledDecls.push_back(labelDeclaration(decl));
    }

    return _arena.alloc<AST::Program>(labeledDecls);
}