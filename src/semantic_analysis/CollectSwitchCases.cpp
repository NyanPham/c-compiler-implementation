#include <optional>
#include <string>
#include <map>
#include <cstdint>
#include <stdexcept>

#include "../AST.h"
#include "CollectSwitchCases.h"
#include "../UniqueIds.h"
#include "../Const.h"
#include "../ConstConvert.h"

std::tuple<OptSwitchCtx, AST::Statement *, std::string> CollectSwitchCases::analyzeCaseOrDefault(std::shared_ptr<Constants::Const> key, OptSwitchCtx optSwitchCtx, const std::string &lbl, AST::Statement *innerStmt)
{
    // Make sure we're in a switch statement
    if (!optSwitchCtx.has_value())
        throw std::runtime_error("Found case statement outside of switch");

    auto [switchType, caseMap] = optSwitchCtx.value();

    auto convertedKey = key != nullptr ? ConstConvert::convert(switchType, key) : nullptr;

    // Check for duplicates
    if (caseMap.find(convertedKey) != caseMap.end())
    {
        if (convertedKey != nullptr)
        {
            throw std::runtime_error("Duplicate case in switch statement");
        }
        else
        {
            throw std::runtime_error("Duplicate default in switch statement");
        }
    }

    // Generate new ID - lbl should be "case" or "default"
    auto caseId = UniqueIds::makeLabel(lbl);
    caseMap.insert_or_assign(convertedKey, caseId);

    OptSwitchCtx updatedCtx = std::make_optional(std::make_pair(switchType, caseMap));

    // Analyze inner statement
    auto [finalCtx, newInnerStatement] = analyzeStatement(innerStmt, updatedCtx);

    return {
        finalCtx,
        newInnerStatement,
        caseId,
    };
}

std::pair<OptSwitchCtx, AST::Statement *> CollectSwitchCases::analyzeStatement(AST::Statement *stmt, OptSwitchCtx optSwitchCtx)
{
    switch (stmt->getType())
    {
    case AST::NodeType::Default:
    {
        auto defaultStmt = static_cast<AST::Default *>(stmt);
        auto [newCtx, newStmt, defaultId] = analyzeCaseOrDefault(nullptr, optSwitchCtx, "default", defaultStmt->getBody());
        return {
            newCtx,
            _arena.alloc<AST::Default>(newStmt, defaultId),
        };
    }
    case AST::NodeType::Case:
    {
        auto caseStmt = static_cast<AST::Case *>(stmt);

        // Get integer value of this case
        if (caseStmt->getValue()->getType() != AST::NodeType::Constant)
            throw std::runtime_error("Non-constant value in case statement");

        auto constNode = static_cast<AST::Constant *>(caseStmt->getValue())->getConst();

        auto [newCtx, newStmt, caseId] = analyzeCaseOrDefault(constNode, optSwitchCtx, "case", caseStmt->getBody());
        return {
            newCtx,
            _arena.alloc<AST::Case>(caseStmt->getValue(), newStmt, caseId),
        };
    }
    case AST::NodeType::Switch:
    {
        auto switchStmt = static_cast<AST::Switch *>(stmt);

        // Use fresh map when traversing the switch body
        auto switchType = switchStmt->getControl()->getDataType();
        if (!switchType.has_value())
            throw std::runtime_error("Internal error: Ensure the pass TypeChecking is executed before CollectSwitchCases!");

        auto [newCtx, newBody] = analyzeStatement(switchStmt->getBody(), OptSwitchCtx(std::make_pair(switchType.value(), AST::CaseMap{})));

        // Annotate the switch with new case map
        // Do not pass the new case map to the caller
        return {
            optSwitchCtx,
            _arena.alloc<AST::Switch>(
                switchStmt->getControl(),
                newBody,
                std::make_optional(newCtx->second),
                switchStmt->getId()),
        };
    }
    // Just pass case map through to substatements
    case AST::NodeType::If:
    {
        auto ifStmt = static_cast<AST::If *>(stmt);
        auto [optSwichCtx1, newThenClause] = analyzeStatement(ifStmt->getThenClause(), optSwitchCtx);

        OptSwitchCtx optSwitchCtx2 = optSwichCtx1;
        AST::Statement *newElseClause = ifStmt->getElseClause();

        if (newElseClause != nullptr)
        {
            auto [newCtx, newStmt] = analyzeStatement(newElseClause, optSwitchCtx2);
            optSwitchCtx2 = newCtx;
            newElseClause = newStmt;
        }

        return {
            optSwitchCtx2,
            _arena.alloc<AST::If>(ifStmt->getCondition(), newThenClause, newElseClause),
        };
    }
    case AST::NodeType::Compound:
    {
        auto [newCtx, newBlock] = analyzeBlock(static_cast<AST::Compound *>(stmt)->getBlock(), optSwitchCtx);
        return {
            newCtx,
            _arena.alloc<AST::Compound>(newBlock),
        };
    }
    case AST::NodeType::While:
    {
        auto whileStmt = static_cast<AST::While *>(stmt);
        auto [newCaseMap, newBody] = analyzeStatement(whileStmt->getBody(), optSwitchCtx);

        return {
            newCaseMap,
            _arena.alloc<AST::While>(whileStmt->getCondition(), newBody, whileStmt->getId()),
        };
    }
    case AST::NodeType::DoWhile:
    {
        auto doWhileStmt = static_cast<AST::DoWhile *>(stmt);
        auto [newCtx, newBody] = analyzeStatement(doWhileStmt->getBody(), optSwitchCtx);

        return {
            newCtx,
            _arena.alloc<AST::DoWhile>(newBody, doWhileStmt->getCondition(), doWhileStmt->getId()),
        };
    }
    case AST::NodeType::For:
    {
        auto forStmt = static_cast<AST::For *>(stmt);
        auto [newCtx, newBody] = analyzeStatement(forStmt->getBody(), optSwitchCtx);

        return {
            newCtx,
            _arena.alloc<AST::For>(forStmt->getInit(), forStmt->getCondition(), forStmt->getPost(), newBody, forStmt->getId()),
        };
    }
    case AST::NodeType::LabeledStatement:
    {
        auto labeledStmt = static_cast<AST::LabeledStatement *>(stmt);
        auto [newCtx, newStmt] = analyzeStatement(labeledStmt->getStatement(), optSwitchCtx);

        return {
            newCtx,
            _arena.alloc<AST::LabeledStatement>(labeledStmt->getLabel(), newStmt),
        };
    }
    case AST::NodeType::Return:
    case AST::NodeType::Null:
    case AST::NodeType::ExpressionStmt:
    case AST::NodeType::Break:
    case AST::NodeType::Continue:
    case AST::NodeType::Goto:
        return {
            optSwitchCtx,
            stmt,
        };
    default:
        throw std::runtime_error("Internal error: unknown statement type");
    }
}

std::pair<OptSwitchCtx, AST::BlockItem *> CollectSwitchCases::analyzeBlockItem(AST::BlockItem *blkItem, OptSwitchCtx optSwitchCtx)
{
    switch (blkItem->getType())
    {
    case AST::NodeType::FunctionDeclaration:
    case AST::NodeType::VariableDeclaration:
    case AST::NodeType::TypeDeclaration:
        return {
            optSwitchCtx,
            blkItem,
        };
    default:
    {
        auto [newCtx, newStmt] = analyzeStatement(static_cast<AST::Statement *>(blkItem), optSwitchCtx);

        return {
            newCtx,
            newStmt,
        };
    }
    }
}

std::pair<OptSwitchCtx, AST::Block> CollectSwitchCases::analyzeBlock(const AST::Block &blk, OptSwitchCtx optSwitchCtx)
{
    auto newOptSwitchCtx = optSwitchCtx;
    AST::Block newBlock;

    for (auto item : blk)
    {
        auto [updatedCtx, newBlockItem] = analyzeBlockItem(item, newOptSwitchCtx);
        newOptSwitchCtx = updatedCtx;
        newBlock.push_back(newBlockItem);
    }

    return {
        newOptSwitchCtx,
        newBlock,
    };
}

AST::FunctionDeclaration *CollectSwitchCases::analyzeFunctionDeclaration(AST::FunctionDeclaration *fnDecl)
{
    if (fnDecl->getBody() != nullptr)
    {
        auto [_, blk] = analyzeBlock(*fnDecl->getBody(), std::nullopt);
        AST::Block *resolvedBody = _arena.alloc<AST::Block>(blk);
        return _arena.alloc<AST::FunctionDeclaration>(fnDecl->getName(), fnDecl->getParams(), resolvedBody, fnDecl->getFunType(), fnDecl->getOptStorageClass());
    }
    else
    {
        return fnDecl;
    }
}

AST::Declaration *CollectSwitchCases::analyzeDeclaration(AST::Declaration *decl)
{
    if (auto fnDecl = dynamic_cast<AST::FunctionDeclaration *>(decl))
        return analyzeFunctionDeclaration(fnDecl);
    else
        return decl;
}

AST::Program *CollectSwitchCases::analyzeSwitches(AST::Program *prog)
{
    std::vector<AST::Declaration *> analyzedDecls;
    analyzedDecls.reserve(prog->getDeclarations().size());

    for (auto decl : prog->getDeclarations())
    {
        analyzedDecls.push_back(analyzeDeclaration(decl));
    }

    return _arena.alloc<AST::Program>(analyzedDecls);
}