#ifndef EMIT_H
#define EMIT_H

#include <string>
#include "Assembly.h"
#include "Initializers.h"
#include "./backend/AssemblySymbols.h"

enum class OperandSize
{
    Byte1,
    Byte4,
};

class Emit
{
public:
    Emit(AssemblySymbols::AsmSymbolTable &asmSymbolTable) : _asmSymbolTable{asmSymbolTable} {};

    std::string suffix(Assembly::AsmType *asmType);
    std::string escape(const std::string &s);
    std::string emitInit(const Initializers::StaticInit &init);
    std::string alignDirective();
    std::string emitGlobalDirective(bool global, const std::string &label);
    std::string showLongReg(Assembly::Reg *reg);
    std::string showOperand(Assembly::AsmType *asmType, Assembly::Operand *operand);
    std::string showByteReg(Assembly::Reg *reg);
    std::string showByteOperand(Assembly::Operand *operand);
    std::string showQuadwordReg(Assembly::Reg *reg);
    std::string showQuadwordOperand(Assembly::Operand *operand);
    std::string showDoubleReg(Assembly::Reg *reg);
    std::string showFunName(Assembly::Call *fnCall);
    std::string showUnaryOp(Assembly::UnaryOp op);
    std::string showBinaryOp(Assembly::BinaryOp op);
    std::string showLabel(const std::string &name);
    std::string showLocalLabel(const std::string &name);
    std::string showCondCode(Assembly::CondCode condCode);
    std::string emitInst(Assembly::Instruction *inst);
    std::string emitConstant(const std::string &name, size_t alignement, const Initializers::StaticInit &init);
    std::string emitTopLevel(Assembly::TopLevel *topLevel);
    std::string emitStackNote();
    void emit(Assembly::Program *prog, const std::string &output);

private:
    AssemblySymbols::AsmSymbolTable &_asmSymbolTable;
};

#endif