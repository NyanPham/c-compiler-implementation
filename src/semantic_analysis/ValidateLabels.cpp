#include <string>
#include <set>
#include <functional>
#include <stdexcept>

#include "../AST.h"
#include "ValidateLabels.h"

AST::Statement *ValidateLabels::collectLabelsFromStatement(
    std::set<std::string> &definedLabels,
    std::set<std::string> &usedLabels,
    AST::Statement *stmt,
    std::function<std::string(const std::string &)> transformLabel)
{
    switch (stmt->getType())
    {
    case AST::NodeType::Goto:
    {
        auto gotoStmt = static_cast<AST::Goto *>(stmt);

        usedLabels.insert(gotoStmt->getLabel());
        return _arena.alloc<AST::Goto>(transformLabel(gotoStmt->getLabel()));
    }
    case AST::NodeType::LabeledStatement:
    {
        auto labeledStmt = static_cast<AST::LabeledStatement *>(stmt);

        if (definedLabels.find(labeledStmt->getLabel()) != definedLabels.end())
        {
            throw std::runtime_error("Duplicate label: " + labeledStmt->getLabel());
        }

        definedLabels.insert(labeledStmt->getLabel());
        auto newStmt = collectLabelsFromStatement(definedLabels, usedLabels, labeledStmt->getStatement(), transformLabel);
        return _arena.alloc<AST::LabeledStatement>(transformLabel(labeledStmt->getLabel()), newStmt);
    }
    case AST::NodeType::If:
    {
        auto ifStmt = static_cast<AST::If *>(stmt);
        auto newThenClause = collectLabelsFromStatement(definedLabels, usedLabels, ifStmt->getThenClause(), transformLabel);
        AST::Statement *newElseClause = nullptr;

        if (ifStmt->getElseClause() != nullptr)
        {
            newElseClause = collectLabelsFromStatement(definedLabels, usedLabels, ifStmt->getElseClause(), transformLabel);
        }

        return _arena.alloc<AST::If>(ifStmt->getCondition(), newThenClause, newElseClause);
    }
    case AST::NodeType::Compound:
    {
        auto compoundStmt = static_cast<AST::Compound *>(stmt);
        AST::Block newBlk;
        newBlk.reserve(compoundStmt->getBlock().size());

        for (auto blockItem : compoundStmt->getBlock())
        {
            auto newBlkItem = collectLabelsFromBlockItem(definedLabels, usedLabels, blockItem, transformLabel);
            newBlk.push_back(newBlkItem);
        }

        return _arena.alloc<AST::Compound>(newBlk);
    }
    case AST::NodeType::While:
    {
        auto whileStmt = static_cast<AST::While *>(stmt);
        auto newBody = collectLabelsFromStatement(definedLabels, usedLabels, whileStmt->getBody(), transformLabel);
        return _arena.alloc<AST::While>(whileStmt->getCondition(), newBody, whileStmt->getId());
    }
    case AST::NodeType::DoWhile:
    {
        auto doWhileStmt = static_cast<AST::DoWhile *>(stmt);
        auto newBody = collectLabelsFromStatement(definedLabels, usedLabels, doWhileStmt->getBody(), transformLabel);
        return _arena.alloc<AST::DoWhile>(newBody, doWhileStmt->getCondition(), doWhileStmt->getId());
    }
    case AST::NodeType::For:
    {
        auto forStmt = static_cast<AST::For *>(stmt);
        auto newBody = collectLabelsFromStatement(definedLabels, usedLabels, forStmt->getBody(), transformLabel);
        return _arena.alloc<AST::For>(forStmt->getInit(), forStmt->getCondition(), forStmt->getPost(), newBody, forStmt->getId());
    }
    case AST::NodeType::Switch:
    {
        auto switchStmt = static_cast<AST::Switch *>(stmt);
        auto newBody = collectLabelsFromStatement(definedLabels, usedLabels, switchStmt->getBody(), transformLabel);
        return _arena.alloc<AST::Switch>(switchStmt->getControl(), newBody, switchStmt->getOptCases(), switchStmt->getId());
    }
    case AST::NodeType::Case:
    {
        auto caseStmt = static_cast<AST::Case *>(stmt);
        auto newBody = collectLabelsFromStatement(definedLabels, usedLabels, caseStmt->getBody(), transformLabel);
        return _arena.alloc<AST::Case>(caseStmt->getValue(), newBody, caseStmt->getId());
    }
    case AST::NodeType::Default:
    {
        auto defaultStmt = static_cast<AST::Default *>(stmt);
        auto newBody = collectLabelsFromStatement(definedLabels, usedLabels, defaultStmt->getBody(), transformLabel);
        return _arena.alloc<AST::Default>(newBody, defaultStmt->getId());
    }
    default:
        return stmt;
    }
}

AST::BlockItem *ValidateLabels::collectLabelsFromBlockItem(
    std::set<std::string> &definedLabels,
    std::set<std::string> &usedLabels,
    AST::BlockItem *blockItem,
    std::function<std::string(const std::string &)> transformLabel)
{
    if (blockItem->getType() == AST::NodeType::VariableDeclaration || blockItem->getType() == AST::NodeType::FunctionDeclaration || blockItem->getType() == AST::NodeType::TypeDeclaration)
        return blockItem;
    else
        return collectLabelsFromStatement(definedLabels, usedLabels, static_cast<AST::Statement *>(blockItem), transformLabel);
}

AST::FunctionDeclaration *ValidateLabels::validateLabelsInFun(AST::FunctionDeclaration *fnDecl)
{
    std::set<std::string> definedLabels{};
    std::set<std::string> usedLabels{};

    std::function<std::string(const std::string &)> transformLabel =
        [&fnDecl](const std::string &label)
    { return fnDecl->getName() + "." + label; };

    if (fnDecl->getBody() != nullptr)
    {
        AST::Block renamedBlock;
        renamedBlock.reserve(fnDecl->getBody()->size());

        for (auto blockItem : *fnDecl->getBody())
        {
            auto newItem = collectLabelsFromBlockItem(definedLabels, usedLabels, blockItem, transformLabel);
            renamedBlock.push_back(newItem);
        }

        std::set<std::string> undefinedLabels{};
        for (const auto &usedLabel : usedLabels)
        {
            if (definedLabels.find(usedLabel) == definedLabels.end())
            {
                undefinedLabels.insert(usedLabel);
            }
        }

        if (!undefinedLabels.empty())
        {
            std::string errMsg = "Found labels that are used but not defined: ";

            for (const auto &label : undefinedLabels)
            {
                errMsg += label + ", ";
            }

            throw std::runtime_error(errMsg);
        }

        AST::Block *resolvedBody = _arena.alloc<AST::Block>(renamedBlock);

        return _arena.alloc<AST::FunctionDeclaration>(
            fnDecl->getName(),
            fnDecl->getParams(),
            resolvedBody,
            fnDecl->getFunType(),
            fnDecl->getOptStorageClass());
    }
    else
    {
        return fnDecl;
    }
}

AST::Declaration *ValidateLabels::validateLabelsInDecl(AST::Declaration *decl)
{
    if (auto fnDecl = dynamic_cast<AST::FunctionDeclaration *>(decl))
        return validateLabelsInFun(fnDecl);
    else
        return decl;
}

AST::Program *ValidateLabels::validateLabels(AST::Program *prog)
{
    std::vector<AST::Declaration *> validatedDecls;
    validatedDecls.reserve(prog->getDeclarations().size());

    for (auto decl : prog->getDeclarations())
    {
        auto newDecl = validateLabelsInDecl(decl);
        validatedDecls.push_back(newDecl);
    }

    return _arena.alloc<AST::Program>(validatedDecls);
}