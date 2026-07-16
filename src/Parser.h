#ifndef PARSER_H
#define PARSER_H

#include <optional>
#include <memory>
#include <stdexcept>
#include <string>
#include <set>
#include <vector>
#include <variant>

#include "Token.h"
#include "Lexer.h"
#include "AST.h"
#include "Types.h"
#include "utils/ArenaAllocator.h"

/*
    Defining the Declarators
*/

struct Ident;
struct PointerDeclarator;
struct ArrayDeclarator;
struct FunDeclarator;
struct Param;
struct AbstractPointer;
struct AbstractArray;
struct AbstractBase;

using Declarator = std::variant<Ident, PointerDeclarator, ArrayDeclarator, FunDeclarator>;
using AbstractDeclarator = std::variant<AbstractPointer, AbstractArray, AbstractBase>;

/*
    Defining Specifiers
*/

struct StructTag;
struct UnionTag;
struct OtherSpec;

using Specifier = std::variant<StructTag, UnionTag, OtherSpec>;

class Parser
{
public:
    Parser(ArenaAllocator& arena) : _arena(arena)
    {
        _lexer.defineTokenDefs();
    }

    std::string unescape(const std::string &str);
    std::string parseStringLiteral();

    int getPrecedence(TokenType tokenType);
    bool isBinop(TokenType tokenType);
    std::optional<AST::BinaryOp> getCompoundOperator(std::optional<Token> token);
    bool isAssignment(std::optional<Token> token);
    AST::UnaryOp parseUnop();
    AST::BinaryOp parseBinop();
    
    AST::Constant* parseConstant();
    std::string parseIdentifier();

    std::vector<AST::Initializer*> parseInitList();
    AST::Initializer* parseInitializer();

    size_t constToDim(const std::shared_ptr<Constants::Const> &c);
    std::vector<std::shared_ptr<Constants::Const>> parseArrayDimensions();

    std::shared_ptr<Declarator> parseSimpleDeclarator();
    std::shared_ptr<Declarator> parseDeclarator();
    std::shared_ptr<Declarator> parseDirectDeclarator();
    std::vector<std::shared_ptr<Param>> parseParamList();
    std::vector<std::shared_ptr<Param>> paramLoop();
    std::shared_ptr<Param> parseParam();
    std::tuple<std::string, std::shared_ptr<Types::DataType>, std::vector<std::string>> processDeclarator(const std::shared_ptr<Declarator> &decl, const std::shared_ptr<Types::DataType> &baseType);

    std::shared_ptr<AbstractDeclarator> parseAbstractDeclarator();
    std::shared_ptr<AbstractDeclarator> parseDirectAbstractDeclarator();
    std::shared_ptr<Types::DataType> processAbstractDeclarator(const std::shared_ptr<AbstractDeclarator> &decl, const std::shared_ptr<Types::DataType> &baseType);

    Specifier parseTypeSpecifier();
    Specifier parseSpecifier();
    Types::DataType parseTypeName();
    std::vector<Specifier> parseTypeSpecifierList();
    std::vector<Specifier> parseSpecifierList();
    AST::StorageClass parseStorageClass(const Token &spec);
    Types::DataType parseType(const std::vector<Specifier> &specs);
    std::pair<Types::DataType, std::optional<AST::StorageClass>> parseTypeAndStorageClass(const std::vector<Specifier> &specifierList);

    AST::Expression* parseOptionalExp(TokenType delim);
    AST::Switch* parseSwitchStatement();
    AST::Case* parseCaseStatement();
    AST::Default* parseDefaultStatement();
    AST::ForInit* parseForInit();
    AST::While* parseWhileLoop();
    AST::DoWhile* parseDoLoop();
    AST::For* parseForLoop();

    AST::Expression* parseConditionMiddle();
    AST::Expression* parsePostfixHelper(AST::Expression* primary);
    AST::Expression* parsePostfixExp();
    AST::Expression* parsePrimaryExp();
    AST::Expression* parseUnaryExp();
    AST::Expression* parseCastExp();
    AST::Expression* parseExp(int minPrec = 0);
    
    AST::Block parseBlock();
    AST::Statement* parseStatement();
    AST::Declaration* parseDeclaration();
    AST::BlockItem* parseBlockItem();
    
    std::vector<AST::Expression*> parseOptionalArgList();
    std::vector<AST::Expression*> parseArgList();
    std::vector<AST::MemberDeclaration*> parseMemberList();
    
    AST::MemberDeclaration* parseMember();
    AST::TypeDeclaration* parseTypeDeclaration();
    AST::FunctionDeclaration* finishParsingFunctionDeclaration(const std::string &name, const Types::DataType &funType, std::vector<std::string> params, std::optional<AST::StorageClass> storageClass);
    AST::VariableDeclaration* finishParsingVariableDeclaration(const std::string &name, const Types::DataType &varType, std::optional<AST::StorageClass> storageClass);
    AST::VariableDeclaration* parseVariableDeclaration();
    AST::FunctionDeclaration* parseFunctionDeclaration();
    
    std::vector<AST::Declaration*> parseDeclarationList();
    AST::Program* parseProgram();
    AST::Program* parse(const std::string &input);

    void raiseError(const std::string &expected, const std::string &actual);
    std::optional<Token> takeToken();
    std::optional<Token> peekToken();
    std::vector<std::optional<Token>> peekTokens(int n);
    void expect(TokenType expected);

private:
    Lexer _lexer;
    ArenaAllocator& _arena;
    std::optional<Token> _currToken;
    std::set<TokenType> _specifierTypes = {
        TokenType::KEYWORD_CHAR,
        TokenType::KEYWORD_INT,
        TokenType::KEYWORD_LONG,
        TokenType::KEYWORD_DOUBLE,
        TokenType::KEYWORD_SIGNED,
        TokenType::KEYWORD_UNSIGNED,
        TokenType::KEYWORD_STATIC,
        TokenType::KEYWORD_EXTERN,
        TokenType::KEYWORD_VOID,
        TokenType::KEYWORD_STRUCT,
        TokenType::KEYWORD_UNION,
    };

    std::set<TokenType> _typeSpecifierTypes = {
        TokenType::KEYWORD_CHAR,
        TokenType::KEYWORD_INT,
        TokenType::KEYWORD_LONG,
        TokenType::KEYWORD_DOUBLE,
        TokenType::KEYWORD_SIGNED,
        TokenType::KEYWORD_UNSIGNED,
        TokenType::KEYWORD_VOID,
        TokenType::KEYWORD_STRUCT,
        TokenType::KEYWORD_UNION,
    };

    bool isTypeSpecifier(const Token &token)
    {
        return _typeSpecifierTypes.find(token.getType()) != _typeSpecifierTypes.end();
    }

    bool isSpecifier(const Token &token)
    {
        return _specifierTypes.find(token.getType()) != _specifierTypes.end();
    }
};

class ParseError : public std::runtime_error
{
public:
    ParseError(const std::string &message)
        : std::runtime_error("Parse error: " + message)
    {
    }
};

#endif