#ifndef CODEGEN_H
#define CODEGEN_H

#include <string>
#include <vector>
#include <unordered_map>
#include <tuple>

#include "Tacky.h"
#include "Assembly.h"
#include "Symbols.h"
#include "AssemblySymbols.h"
#include "./utils/RawDoubleHash.h"
#include "../utils/ArenaAllocator.h"

enum class CLS
{
    Mem,
    SSE,
    INTEGER,
};

class CodeGen
{
public:
    CodeGen(Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena)
        : _symbolTable(symbolTable), _typeTable{typeTable}, _arena(arena) {}

    // Helper to extract the tag from a struct or union type
    static std::string getTag(const Types::DataType &t);
    Assembly::AsmType getEightbyteType(size_t eightbyteIdx, size_t totalVarSize);
    Assembly::Operand *addOffset(int n, Assembly::Operand *operand);
    std::vector<Assembly::Instruction *> copyBytes(Assembly::Operand *srcVal, Assembly::Operand *dstVal, size_t byteCount);
    std::vector<Assembly::Instruction *> copyBytesToReg(Assembly::Operand *srcVal, Assembly::Reg *dstReg, int byteCount);
    std::vector<Assembly::Instruction *> copyBytesFromReg(Assembly::Reg *srcReg, Assembly::Operand *dstVal, int byteCount);
    std::vector<CLS> classifyNewType(const std::string &tag);
    std::vector<CLS> classifyType(const std::string &tag);
    std::vector<CLS> classifyTackyVal(TACKY::Val *val);
    bool returnsOnStack(const std::string &fnName);

    using RetClass = std::tuple<
        std::vector<std::pair<Assembly::AsmType *, Assembly::Operand *>>,
        std::vector<Assembly::Operand *>,
        bool>;
    RetClass classifyReturnVal(TACKY::Val *retVal);
    std::vector<Assembly::Instruction *> convertReturnInstruction(TACKY::Val *retVal);

    int getVarAlignment(const Types::DataType &type);
    Assembly::AsmType *convertVarType(const Types::DataType &type);
    std::vector<Assembly::Instruction *> convertDblComparison(TACKY::BinaryOp op, Assembly::AsmType *dstType, Assembly::Operand *&asmSrc1, Assembly::Operand *&asmSrc2, Assembly::Operand *asmDst);
    Assembly::StaticConstant *convertConstant(double key, const std::pair<std::string, size_t> &constant);
    std::tuple<
        std::vector<std::pair<Assembly::AsmType *, Assembly::Operand *>>,
        std::vector<Assembly::Operand *>,
        std::vector<std::pair<Assembly::AsmType *, Assembly::Operand *>>>
    classifyParameters(const std::vector<TACKY::Val *> &tackyVals, bool returnOnStack);
    std::string addConstant(double dbl, size_t alignment = 8);
    Types::DataType tackyType(TACKY::Val *operand);
    Assembly::AsmType *convertType(const Types::DataType &type);
    Assembly::AsmType *getAsmType(TACKY::Val *operand);
    std::vector<Assembly::Instruction *> passParams(const std::vector<TACKY::Val *> &params, bool returnOnStack);

    Assembly::Imm *zero() { return _arena.alloc<Assembly::Imm>(0); }

    Assembly::Operand *convertVal(TACKY::Val *val);
    Assembly::UnaryOp convertUnop(const TACKY::UnaryOp op);
    Assembly::BinaryOp convertBinop(const TACKY::BinaryOp op);
    Assembly::BinaryOp convertShiftOp(const TACKY::BinaryOp op, bool isSigned);
    Assembly::CondCode convertCondCode(const TACKY::BinaryOp op, bool isSigned);
    std::vector<Assembly::Instruction *> convertFunCall(TACKY::FunCall *fnCall);
    std::vector<Assembly::Instruction *> convertInstruction(TACKY::Instruction *inst);
    Assembly::TopLevel *convertTopLevel(TACKY::TopLevel *topLevel);
    void convertSymbol(const std::string &name, const Symbols::Symbol &symbol);
    Assembly::Program *gen(TACKY::Program *prog);

    AssemblySymbols::AsmSymbolTable &getAsmSymbolTable() { return _asmSymbolTable; }

private:
    Symbols::SymbolTable &_symbolTable;
    TypeTableNS::TypeTable &_typeTable;
    ArenaAllocator &_arena;
    AssemblySymbols::AsmSymbolTable _asmSymbolTable;

    std::unordered_map<double, std::pair<std::string, size_t>, RawDoubleHash, RawDoubleEq> _constants;

    const std::vector<Assembly::RegName> INT_PARAM_PASSING_REGS{
        Assembly::RegName::DI,
        Assembly::RegName::SI,
        Assembly::RegName::DX,
        Assembly::RegName::CX,
        Assembly::RegName::R8,
        Assembly::RegName::R9,
    };

    const std::vector<Assembly::RegName> DBL_PARAM_PASSING_REGS{
        Assembly::RegName::XMM0,
        Assembly::RegName::XMM1,
        Assembly::RegName::XMM2,
        Assembly::RegName::XMM3,
        Assembly::RegName::XMM4,
        Assembly::RegName::XMM5,
        Assembly::RegName::XMM6,
        Assembly::RegName::XMM7,
    };

    /* memoize results of classify_structure */
    std::unordered_map<std::string, std::vector<CLS>> _classifiedTypes{};

    std::pair<std::vector<Assembly::RegName>, bool> classifyReturnType(const Types::DataType &retType);
    std::vector<Assembly::RegName> classifyParamTypes(const std::vector<Types::DataType> &paramTypes, bool returnOnStack);
    std::tuple<
        std::vector<std::pair<Assembly::AsmType *, Assembly::Operand *>>,
        std::vector<Assembly::Operand *>,
        std::vector<std::pair<Assembly::AsmType *, Assembly::Operand *>>>
    classifyParamsHelper(const std::vector<std::pair<Types::DataType, Assembly::Operand *>> &typedAsmVals, bool returnOnStack);
    RetClass classifyReturnHelper(const Types::DataType &retType, Assembly::Operand *asmRetval);
};

#endif