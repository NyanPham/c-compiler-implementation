#ifndef TYPECHECKER_H
#define TYPECHECKER_H

#include "AST.h"
#include "Types.h"
#include "Symbols.h"
#include "TypeTable.h"
#include "../utils/ArenaAllocator.h"

class TypeChecker
{
public:
    TypeChecker(Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator& arena);

    Types::DataType getCommonType(const Types::DataType &t1, const Types::DataType &t2);
    TypeTableNS::TypeDef buildStructDef(const std::vector<AST::MemberDeclaration*> &members);
    TypeTableNS::TypeDef buildUnionDef(const std::vector<AST::MemberDeclaration*> &members);
    void validateTypeDefinition(AST::TypeDeclaration* strctDef);
    void validateType(const std::shared_ptr<Types::DataType> &type);
    AST::Expression* typeCheckScalar(AST::Expression* exp);
    AST::Dot* typeCheckDotOperator(AST::Dot* dot);
    AST::Arrow* typeCheckArrowOperator(AST::Arrow* arrow);
    AST::SizeOfT* typeCheckSizeOfT(AST::SizeOfT* sizeOfT);
    AST::SizeOf* typeCheckSizeOf(AST::SizeOf* sizeOf);
    AST::String* typeCheckString(AST::String* string);
    AST::Initializer* typeCheckInit(const Types::DataType &targetType, AST::Initializer* init);
    AST::Initializer* makeZeroInit(const Types::DataType &type);
    Symbols::InitialValue toStaticInit(const Types::DataType &varType, AST::Initializer* e);
    std::vector<std::shared_ptr<Initializers::StaticInit>> staticInitHelper(const std::shared_ptr<Types::DataType> &varType, AST::Initializer* init);
    AST::Expression* typeCheckAndConvert(AST::Expression* exp);
    AST::Subscript* typeCheckSubscript(AST::Subscript* subscript);
    AST::Cast* typeCheckCast(AST::Cast* cast);
    AST::Unary* typeCheckNot(AST::Unary* notUnary);
    AST::Unary* typeCheckComplement(AST::Unary* complementUnary);
    AST::Unary* typeCheckNegate(AST::Unary* negateUnary);
    AST::Unary* typeCheckIncrDecr(AST::Unary* incrDecrUnary);
    AST::Binary* typeCheckLogical(AST::Binary* logical);
    AST::Binary* typeCheckAddition(AST::Binary* addition);
    AST::Binary* typeCheckSubtraction(AST::Binary* subtraction);
    AST::Binary* typeCheckMultiplicative(AST::Binary* multiplicative);
    AST::Binary* typeCheckEquality(AST::Binary* equality);
    AST::Binary* typeCheckComparison(AST::Binary* comparison);
    AST::Binary* typeCheckBitwise(AST::Binary* bitwise);
    AST::Binary* typeCheckBitShift(AST::Binary* bitShift);
    AST::Dereference* typeCheckDereference(AST::Dereference* dereference);
    AST::AddrOf* typeCheckAddrOf(AST::AddrOf* addrOf);
    AST::Var* typeCheckVar(AST::Var* var);
    AST::Constant* typeCheckConstant(AST::Constant* c);
    AST::Assignment* typeCheckAssignment(AST::Assignment* assignment);
    AST::CompoundAssignment* typeCheckCompoundAssignment(AST::CompoundAssignment* compoundAssignment);
    AST::PostfixDecr* typeCheckPostfixDecr(AST::PostfixDecr* postfixDecr);
    AST::PostfixIncr* typeCheckPostfixIncr(AST::PostfixIncr* postfixIncr);
    AST::Conditional* typeCheckConditional(AST::Conditional* conditional);
    AST::FunctionCall* typeCheckFunctionCall(AST::FunctionCall* funCall);

    AST::Expression* typeCheckExp(AST::Expression* exp);
    AST::Block typeCheckBlock(const AST::Block &blk, const Types::DataType &retType);
    AST::BlockItem* typeCheckBlockItem(AST::BlockItem* blkItm, const Types::DataType &retType);
    AST::Statement* typeCheckStatement(AST::Statement* stmt, const Types::DataType &retType);
    AST::TypeDeclaration* typeCheckTypeDecl(AST::TypeDeclaration* typeDecl);
    AST::VariableDeclaration* typeCheckLocalVarDecl(AST::VariableDeclaration* varDecl);
    AST::Declaration* typeCheckLocalDecl(AST::Declaration* decl);
    AST::VariableDeclaration* typeCheckFileScopeVarDecl(AST::VariableDeclaration* varDecl);
    AST::FunctionDeclaration* typeCheckFunDecl(AST::FunctionDeclaration* funDecl);
    AST::Declaration* typeCheckGlobalDecl(AST::Declaration* decl);
    AST::Program* typeCheck(AST::Program* prog);

    Symbols::SymbolTable &getSymbolTable() { return _symbolTable; }
    TypeTableNS::TypeTable &getTypeTable() { return _typeTable; }

private:
    Symbols::SymbolTable &_symbolTable;
    TypeTableNS::TypeTable &_typeTable;
    ArenaAllocator& _arena;
};

#endif