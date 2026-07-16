#ifndef TACKY_GEN_H
#define TACKY_GEN_H

#include <vector>
#include <utility>
#include <string>
#include "Tacky.h"
#include "AST.h"
#include "Symbols.h"
#include "Types.h"
#include "utils/ArenaAllocator.h"

struct PlainOperand
{
    TACKY::Val *val;
    std::string toString() const { return "PlainOperand"; }
};

struct DereferencedPointer
{
    TACKY::Val *val;
    std::string toString() const { return "DereferencedPointer"; }
};

struct SubObject
{
    std::string base;
    int offset;
    std::string toString() const { return "SubObject(base=" + base + ", offset=" + std::to_string(offset) + ")"; }
};

using ExpResult = std::variant<PlainOperand, DereferencedPointer, SubObject>;
std::string expResultToString(const ExpResult &expRes);

class TackyGen
{
public:
    TackyGen(Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena);

    int getMemberOffset(const std::string &member, const Types::DataType &type);
    int getMemberPointerOffset(const std::string &member, const Types::DataType &type);
    TACKY::Constant *evalSize(const Types::DataType &type);
    std::string createTmp(const std::optional<Types::DataType> &type);
    std::shared_ptr<Constants::Const> mkConst(const std::optional<Types::DataType> &type, int64_t i);
    AST::Constant *mkAstConst(const std::optional<Types::DataType> &type, int64_t i);
    TACKY::Instruction *getCastInst(TACKY::Val *src, TACKY::Val *dst, const Types::DataType &srcType, const Types::DataType &dstType);
    ssize_t getPtrScale(const Types::DataType &type);

    std::string breakLabel(const std::string &id);
    std::string continueLabel(const std::string &id);

    TACKY::UnaryOp convertUnop(AST::UnaryOp op);
    TACKY::BinaryOp convertBinop(AST::BinaryOp op);

    std::vector<TACKY::Instruction *> emitTackyForDoLoop(AST::DoWhile *doLoop);
    std::vector<TACKY::Instruction *> emitTackyForWhileLoop(AST::While *whileLoop);
    std::vector<TACKY::Instruction *> emitTackyForForLoop(AST::For *forLoop);

    std::vector<TACKY::Instruction *> emitStringInit(const std::string &s, const std::string &dst, int offset);
    std::vector<TACKY::Instruction *> emitCompoundInit(AST::Initializer *init, const std::string &name, ssize_t offset);

    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitDotOperator(AST::Dot *dot);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitArrowOperator(AST::Arrow *arrow);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitSubscript(AST::Subscript *subscript);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitPointerAddition(const Types::DataType &type, AST::Expression *exp1, AST::Expression *exp2);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitSubtractionFromPointer(const Types::DataType &type, AST::Expression *ptrExp, AST::Expression *indexExp);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitPointerDiff(const Types::DataType &type, AST::Expression *exp1, AST::Expression *exp2);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitDereference(AST::Dereference *dereference);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitAddrOf(AST::AddrOf *addrOf);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitAssignment(AST::Expression *lhs, AST::Expression *rhs);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitCastExp(AST::Cast *cast);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitFunCall(AST::FunctionCall *fnCall);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitConditionalExp(AST::Conditional *conditional);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitPostfix(const AST::BinaryOp &op, AST::Expression *var);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitCompoundExpression(const AST::BinaryOp &op, AST::Expression *lhs, AST::Expression *rhs, const std::optional<Types::DataType> &resultType);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitAndExp(AST::Binary *binary);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitOrExp(AST::Binary *binary);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitUnaryExp(AST::Unary *unary);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitBinaryExp(AST::Binary *binary);
    std::pair<std::vector<TACKY::Instruction *>, ExpResult *> emitTackyForExp(AST::Expression *exp);
    std::pair<std::vector<TACKY::Instruction *>, TACKY::Val *> emitTackyAndConvert(AST::Expression *exp);
    std::vector<TACKY::Instruction *> emitTackyForSwitch(AST::Switch *switchStmt);
    std::vector<TACKY::Instruction *> emitTackyForIfStatement(AST::If *ifStmt);
    std::vector<TACKY::Instruction *> emitTackyForStatement(AST::Statement *stmt);
    std::vector<TACKY::Instruction *> emitLocalDeclaration(AST::Declaration *decl);
    std::vector<TACKY::Instruction *> emitVarDeclaration(AST::VariableDeclaration *varDecl);
    std::vector<TACKY::Instruction *> emitTackyForBlockItem(AST::BlockItem *blockItem);
    TACKY::Function *emitFunDeclaration(AST::FunctionDeclaration *funDef);
    std::vector<TACKY::TopLevel *> convertSymbolsToTacky();
    TACKY::Program *gen(AST::Program *prog);

private:
    Symbols::SymbolTable &_symbolTable;
    TypeTableNS::TypeTable &_typeTable;
    ArenaAllocator &_arena;
    TACKY::Constant *_dummyOperand;
};

#endif