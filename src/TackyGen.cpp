#include <vector>
#include <algorithm>
#include <iostream>

#include "TackyGen.h"
#include "Tacky.h"
#include "AST.h"
#include "UniqueIds.h"
#include "ConstConvert.h"
#include "TypeTable.h"
#include "Symbols.h"

TackyGen::TackyGen(Symbols::SymbolTable &symbolTable, TypeTableNS::TypeTable &typeTable, ArenaAllocator &arena)
    : _symbolTable(symbolTable), _typeTable(typeTable), _arena(arena)
{
    // use this as the "result" of void expressions that don't return a result
    _dummyOperand = _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeIntZero()));
}

std::string expResultToString(const ExpResult &expRes)
{
    return std::visit([](const auto &v)
                      { return v.toString(); }, expRes);
}

ssize_t TackyGen::getPtrScale(const Types::DataType &type)
{
    if (auto ptrType = Types::getPointerType(type))
    {
        return Types::getSize(*ptrType->referencedType, _typeTable);
    }
    else
    {
        throw std::runtime_error("Internal error: tried to get scale of non-pointer type");
    }
}

int TackyGen::getMemberOffset(const std::string &member, const Types::DataType &type)
{
    if (auto strctType = Types::getStructType(type))
    {
        if (_typeTable.has(strctType->tag))
        {
            auto members = _typeTable.getMembers(strctType->tag);
            auto m = members[member];
            return m.offset;
        }
        else
        {
            throw std::runtime_error("Internal error: failed to find member in struct");
        }
    }
    else if (Types::isUnionType(type))
    {
        return 0;
    }
    else
    {
        throw std::runtime_error("Internal error: tried to get offset of member within non-structure type");
    }
}

int TackyGen::getMemberPointerOffset(const std::string &member, const Types::DataType &type)
{
    if (auto ptrType = Types::getPointerType(type))
        return getMemberOffset(member, *ptrType->referencedType);
    else
        throw std::runtime_error("Internal error: trying to get member through pointer but is not a pointer type");
}

TACKY::Constant *TackyGen::evalSize(const Types::DataType &type)
{
    auto size = Types::getSize(type, _typeTable);
    return _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstLong(size)));
}

std::string TackyGen::createTmp(const std::optional<Types::DataType> &type)
{
    if (!type.has_value())
        throw std::runtime_error("Internal error: type is null");

    auto name = UniqueIds::makeTemporary();
    _symbolTable.addAutomaticVar(name, type.value());
    return name;
}

std::shared_ptr<Constants::Const> TackyGen::mkConst(const std::optional<Types::DataType> &type, int64_t i)
{
    if (!type.has_value())
        throw std::runtime_error("Internal error: type is not defined");

    auto asInt = std::make_shared<Constants::Const>(Constants::ConstInt(static_cast<int32_t>(i)));
    return ConstConvert::convert(*type, asInt);
}

AST::Constant *TackyGen::mkAstConst(const std::optional<Types::DataType> &type, int64_t i)
{
    return _arena.alloc<AST::Constant>(mkConst(type, i));
}

TACKY::Instruction *TackyGen::getCastInst(TACKY::Val *src, TACKY::Val *dst, const Types::DataType &srcType, const Types::DataType &dstType)
{
    if (Types::isDoubleType(dstType))
    {
        if (Types::isSigned(srcType))
            return _arena.alloc<TACKY::IntToDouble>(src, dst);
        else
            return _arena.alloc<TACKY::UIntToDouble>(src, dst);
    }
    else if (Types::isDoubleType(srcType))
    {
        if (Types::isSigned(dstType))
            return _arena.alloc<TACKY::DoubleToInt>(src, dst);
        else
            return _arena.alloc<TACKY::DoubleToUInt>(src, dst);
    }

    // Cast between int types. Note: assumes src and dst have different types
    if (Types::getSize(dstType, _typeTable) == Types::getSize(srcType, _typeTable))
        return _arena.alloc<TACKY::Copy>(src, dst);
    else if (Types::getSize(dstType, _typeTable) < Types::getSize(srcType, _typeTable))
        return _arena.alloc<TACKY::Truncate>(src, dst);
    else if (Types::isSigned(srcType))
        return _arena.alloc<TACKY::SignExtend>(src, dst);
    else
        return _arena.alloc<TACKY::ZeroExtend>(src, dst);
}

std::string TackyGen::breakLabel(const std::string &id)
{
    return "break." + id;
}

std::string TackyGen::continueLabel(const std::string &id)
{
    return "continue." + id;
}

TACKY::UnaryOp TackyGen::convertUnop(AST::UnaryOp op)
{
    switch (op)
    {
    case AST::UnaryOp::Complement:
        return TACKY::UnaryOp::Complement;
    case AST::UnaryOp::Negate:
        return TACKY::UnaryOp::Negate;
    case AST::UnaryOp::Not:
        return TACKY::UnaryOp::Not;
    case AST::UnaryOp::Incr:
    case AST::UnaryOp::Decr:
        throw std::runtime_error("Internal error: Should handle ++/-- operator separately!");
    default:
        throw std::invalid_argument("Internal error: Invalid operator");
    }
}

TACKY::BinaryOp TackyGen::convertBinop(AST::BinaryOp op)
{
    switch (op)
    {
    case AST::BinaryOp::Add:
        return TACKY::BinaryOp::Add;
    case AST::BinaryOp::Subtract:
        return TACKY::BinaryOp::Subtract;
    case AST::BinaryOp::Multiply:
        return TACKY::BinaryOp::Multiply;
    case AST::BinaryOp::Divide:
        return TACKY::BinaryOp::Divide;
    case AST::BinaryOp::Remainder:
        return TACKY::BinaryOp::Remainder;
    case AST::BinaryOp::And:
        return TACKY::BinaryOp::And;
    case AST::BinaryOp::Or:
        return TACKY::BinaryOp::Or;
    case AST::BinaryOp::Equal:
        return TACKY::BinaryOp::Equal;
    case AST::BinaryOp::NotEqual:
        return TACKY::BinaryOp::NotEqual;
    case AST::BinaryOp::LessThan:
        return TACKY::BinaryOp::LessThan;
    case AST::BinaryOp::LessOrEqual:
        return TACKY::BinaryOp::LessOrEqual;
    case AST::BinaryOp::GreaterThan:
        return TACKY::BinaryOp::GreaterThan;
    case AST::BinaryOp::GreaterOrEqual:
        return TACKY::BinaryOp::GreaterOrEqual;
    case AST::BinaryOp::BitwiseAnd:
        return TACKY::BinaryOp::BitwiseAnd;
    case AST::BinaryOp::BitwiseOr:
        return TACKY::BinaryOp::BitwiseOr;
    case AST::BinaryOp::BitwiseXor:
        return TACKY::BinaryOp::BitwiseXor;
    case AST::BinaryOp::BitShiftLeft:
        return TACKY::BinaryOp::BitShiftLeft;
    case AST::BinaryOp::BitShiftRight:
        return TACKY::BinaryOp::BitShiftRight;
    default:
        throw std::runtime_error("Internal Error: Invalid Binary operator!");
    }
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForDoLoop(AST::DoWhile *doLoop)
{
    auto insts = std::vector<TACKY::Instruction *>{};

    auto startLabel = UniqueIds::makeLabel("do_loop_start");
    auto contLabel = continueLabel(doLoop->getId());
    auto brkLabel = breakLabel(doLoop->getId());
    auto bodyInsts = emitTackyForStatement(doLoop->getBody());
    auto [evalCond, c] = emitTackyAndConvert(doLoop->getCondition());

    insts.push_back(_arena.alloc<TACKY::Label>(startLabel));
    insts.insert(insts.end(), bodyInsts.begin(), bodyInsts.end());
    insts.push_back(_arena.alloc<TACKY::Label>(contLabel));
    insts.insert(insts.end(), evalCond.begin(), evalCond.end());
    insts.push_back(_arena.alloc<TACKY::JumpIfNotZero>(c, startLabel));
    insts.push_back(_arena.alloc<TACKY::Label>(brkLabel));

    return insts;
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForWhileLoop(AST::While *whileLoop)
{
    auto insts = std::vector<TACKY::Instruction *>{};

    auto contLabel = continueLabel(whileLoop->getId());
    auto brkLabel = breakLabel(whileLoop->getId());
    auto [evalCond, c] = emitTackyAndConvert(whileLoop->getCondition());
    auto bodyInsts = emitTackyForStatement(whileLoop->getBody());

    insts.push_back(_arena.alloc<TACKY::Label>(contLabel));
    insts.insert(insts.end(), evalCond.begin(), evalCond.end());
    insts.push_back(_arena.alloc<TACKY::JumpIfZero>(c, brkLabel));
    insts.insert(insts.end(), bodyInsts.begin(), bodyInsts.end());
    insts.push_back(_arena.alloc<TACKY::Jump>(contLabel));
    insts.push_back(_arena.alloc<TACKY::Label>(brkLabel));

    return insts;
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForForLoop(AST::For *forLoop)
{
    auto insts = std::vector<TACKY::Instruction *>{};

    auto startLabel = UniqueIds::makeLabel("for_start");
    auto contLabel = continueLabel(forLoop->getId());
    auto brkLabel = breakLabel(forLoop->getId());
    auto bodyInsts = emitTackyForStatement(forLoop->getBody());

    auto forInitInsts = std::vector<TACKY::Instruction *>{};
    if (auto initDecl = dynamic_cast<AST::InitDecl *>(forLoop->getInit()))
    {
        auto innerInsts = emitVarDeclaration(initDecl->getDecl());
        forInitInsts.insert(forInitInsts.end(), innerInsts.begin(), innerInsts.end());
    }
    else if (auto initExp = dynamic_cast<AST::InitExp *>(forLoop->getInit()))
    {
        if (initExp->getExp() != nullptr)
        {
            auto [innerInsts, _] = emitTackyForExp(initExp->getExp());
            forInitInsts.insert(forInitInsts.end(), innerInsts.begin(), innerInsts.end());
        }
    }

    auto testCondInsts = std::vector<TACKY::Instruction *>{};
    if (forLoop->getCondition() != nullptr)
    {
        auto [innerInsts, c] = emitTackyAndConvert(forLoop->getCondition());
        testCondInsts.insert(testCondInsts.end(), innerInsts.begin(), innerInsts.end());
        testCondInsts.push_back(_arena.alloc<TACKY::JumpIfZero>(c, brkLabel));
    }

    auto postInsts = std::vector<TACKY::Instruction *>{};
    if (forLoop->getPost() != nullptr)
    {
        auto [innerInsts, _] = emitTackyForExp(forLoop->getPost());
        postInsts.insert(postInsts.end(), innerInsts.begin(), innerInsts.end());
    }

    insts.insert(insts.end(), forInitInsts.begin(), forInitInsts.end());
    insts.push_back(_arena.alloc<TACKY::Label>(startLabel));
    insts.insert(insts.end(), testCondInsts.begin(), testCondInsts.end());
    insts.insert(insts.end(), bodyInsts.begin(), bodyInsts.end());
    insts.push_back(_arena.alloc<TACKY::Label>(contLabel));
    insts.insert(insts.end(), postInsts.begin(), postInsts.end());
    insts.push_back(_arena.alloc<TACKY::Jump>(startLabel));
    insts.push_back(_arena.alloc<TACKY::Label>(brkLabel));

    return insts;
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitFunCall(AST::FunctionCall *fnCall)
{
    TACKY::Val *dst = nullptr;

    if (Types::isVoidType(*fnCall->getDataType()))
    {
        dst = nullptr;
    }
    else
    {
        auto dstName = createTmp(fnCall->getDataType());
        dst = _arena.alloc<TACKY::Var>(dstName);
    }

    std::vector<TACKY::Instruction *> argInsts{};
    std::vector<TACKY::Val *> argVal{};

    for (const auto arg : fnCall->getArgs())
    {
        auto [insts, v] = emitTackyAndConvert(arg);
        argInsts.insert(argInsts.end(), insts.begin(), insts.end());
        argVal.push_back(v);
    }

    auto insts = std::vector<TACKY::Instruction *>{};
    insts.insert(insts.end(), argInsts.begin(), argInsts.end());
    insts.push_back(_arena.alloc<TACKY::FunCall>(fnCall->getName(), argVal, dst));

    TACKY::Val *dstVal = dst != nullptr ? static_cast<TACKY::Val *>(dst) : static_cast<TACKY::Val *>(_dummyOperand);

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dstVal}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitConditionalExp(AST::Conditional *conditional)
{
    std::vector<TACKY::Instruction *> insts{};

    auto [evalCond, v] = emitTackyAndConvert(conditional->getCondition());
    auto [evalV1, v1] = emitTackyAndConvert(conditional->getThen());
    auto [evalV2, v2] = emitTackyAndConvert(conditional->getElse());

    auto e2Label = UniqueIds::makeLabel("conditional_else");
    auto endLabel = UniqueIds::makeLabel("conditional_end");

    TACKY::Val *dst = nullptr;

    if (Types::isVoidType(*conditional->getDataType()))
    {
        dst = _dummyOperand;
    }
    else
    {
        auto dstName = createTmp(conditional->getDataType());
        dst = _arena.alloc<TACKY::Var>(dstName);
    }

    // common instructions
    insts.insert(insts.end(), evalCond.begin(), evalCond.end());
    insts.push_back(_arena.alloc<TACKY::JumpIfZero>(v, e2Label));
    insts.insert(insts.end(), evalV1.begin(), evalV1.end());

    // remaining instructions
    if (Types::isVoidType(*conditional->getDataType()))
    {
        insts.push_back(_arena.alloc<TACKY::Jump>(endLabel));
        insts.push_back(_arena.alloc<TACKY::Label>(e2Label));
        insts.insert(insts.end(), evalV2.begin(), evalV2.end());
        insts.push_back(_arena.alloc<TACKY::Label>(endLabel));
    }
    else
    {
        insts.push_back(_arena.alloc<TACKY::Copy>(v1, dst));
        insts.push_back(_arena.alloc<TACKY::Jump>(endLabel));
        insts.push_back(_arena.alloc<TACKY::Label>(e2Label));
        insts.insert(insts.end(), evalV2.begin(), evalV2.end());
        insts.push_back(_arena.alloc<TACKY::Copy>(v2, dst));
        insts.push_back(_arena.alloc<TACKY::Label>(endLabel));
    }

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitPostfix(const AST::BinaryOp &op, AST::Expression *exp)
{
    auto dst = _arena.alloc<TACKY::Var>(createTmp(exp->getDataType()));
    auto [innerEval, lval] = emitTackyForExp(exp);

    auto doOp = [this, exp](const AST::BinaryOp op, TACKY::Val *src, TACKY::Val *dst) -> TACKY::Instruction *
    {
        TACKY::Constant *index = nullptr;

        if (op == AST::BinaryOp::Add)
            index = _arena.alloc<TACKY::Constant>(mkConst(std::make_optional(Types::makeLongType()), 1));
        else if (op == AST::BinaryOp::Subtract)
            index = _arena.alloc<TACKY::Constant>(mkConst(std::make_optional(Types::makeLongType()), -1));
        else
            throw std::runtime_error("Internal error");

        if (Types::isPointerType(*exp->getDataType()))
            return _arena.alloc<TACKY::AddPtr>(src, index, getPtrScale(*exp->getDataType()), dst);
        else
        {
            auto one = _arena.alloc<TACKY::Constant>(mkConst(exp->getDataType(), 1));
            return _arena.alloc<TACKY::Binary>(convertBinop(op), src, one, dst);
        }
    };

    auto operInsts = std::vector<TACKY::Instruction *>{};

    if (auto plainOperand = std::get_if<PlainOperand>(lval))
    {
        operInsts.push_back(_arena.alloc<TACKY::Copy>(plainOperand->val, dst));
        operInsts.push_back(doOp(op, plainOperand->val, plainOperand->val));
    }
    else if (auto derefPtr = std::get_if<DereferencedPointer>(lval))
    {
        auto tmp = _arena.alloc<TACKY::Var>(createTmp(exp->getDataType()));
        operInsts.push_back(_arena.alloc<TACKY::Load>(derefPtr->val, dst));
        operInsts.push_back(doOp(op, dst, tmp));
        operInsts.push_back(_arena.alloc<TACKY::Store>(tmp, derefPtr->val));
    }
    else if (auto subObj = std::get_if<SubObject>(lval))
    {
        auto tmp = _arena.alloc<TACKY::Var>(createTmp(exp->getDataType()));
        operInsts.push_back(_arena.alloc<TACKY::CopyFromOffset>(subObj->base, subObj->offset, dst));
        operInsts.push_back(doOp(op, dst, tmp));
        operInsts.push_back(_arena.alloc<TACKY::CopyToOffset>(tmp, subObj->base, subObj->offset));
    }

    auto insts = std::vector<TACKY::Instruction *>{};
    insts.insert(insts.end(), innerEval.begin(), innerEval.end());
    insts.insert(insts.end(), operInsts.begin(), operInsts.end());

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitCompoundExpression(const AST::BinaryOp &op, AST::Expression *lhs, AST::Expression *rhs, const std::optional<Types::DataType> &resultType)
{
    auto lhsType = lhs->getDataType().value();
    auto [evalLhs, _lhs] = emitTackyForExp(lhs);
    auto [evalRhs, _rhs] = emitTackyAndConvert(rhs);

    TACKY::Val *dst = nullptr;
    auto loadInst = std::vector<TACKY::Instruction *>{};
    auto storeInst = std::vector<TACKY::Instruction *>{};

    if (auto plainOperand = std::get_if<PlainOperand>(_lhs))
    {
        dst = plainOperand->val;
    }
    else if (auto derefPtr = std::get_if<DereferencedPointer>(_lhs))
    {
        dst = _arena.alloc<TACKY::Var>(createTmp(lhsType));
        loadInst.push_back(_arena.alloc<TACKY::Load>(derefPtr->val, dst));
        storeInst.push_back(_arena.alloc<TACKY::Store>(dst, derefPtr->val));
    }
    else if (auto subObj = std::get_if<SubObject>(_lhs))
    {
        dst = _arena.alloc<TACKY::Var>(createTmp(lhsType));
        loadInst.push_back(_arena.alloc<TACKY::CopyFromOffset>(subObj->base, subObj->offset, dst));
        storeInst.push_back(_arena.alloc<TACKY::CopyToOffset>(dst, subObj->base, subObj->offset));
    }

    TACKY::Val *resultVar = nullptr;
    auto castTo = std::vector<TACKY::Instruction *>{};
    auto castFrom = std::vector<TACKY::Instruction *>{};

    if (lhsType == resultType.value())
    {
        resultVar = dst;
    }
    else
    {
        auto tmp = _arena.alloc<TACKY::Var>(createTmp(resultType));
        auto castLhsToTmp = getCastInst(dst, tmp, lhsType, resultType.value());
        auto castTmpToLhs = getCastInst(tmp, dst, resultType.value(), lhsType);

        resultVar = tmp;
        castTo.push_back(castLhsToTmp);
        castFrom.push_back(castTmpToLhs);
    }

    auto doOperation = [this, resultType, op, resultVar, _rhs]() -> std::vector<TACKY::Instruction *>
    {
        if (Types::isPointerType(*resultType))
        {
            auto scale = getPtrScale(*resultType);
            if (op == AST::BinaryOp::Add)
            {
                return {
                    _arena.alloc<TACKY::AddPtr>(resultVar, _rhs, scale, resultVar),
                };
            }
            else if (op == AST::BinaryOp::Subtract)
            {
                auto negatedIndex = _arena.alloc<TACKY::Var>(createTmp(Types::makeLongType()));
                return {
                    _arena.alloc<TACKY::Unary>(TACKY::UnaryOp::Negate, _rhs, negatedIndex),
                    _arena.alloc<TACKY::AddPtr>(resultVar, negatedIndex, scale, resultVar),
                };
            }
            else
            {
                throw std::runtime_error("Internal error in compound assignment");
            }
        }
        else
        {
            return {
                _arena.alloc<TACKY::Binary>(convertBinop(op), resultVar, _rhs, resultVar),
            };
        }
    };

    auto insts = std::vector<TACKY::Instruction *>{};
    auto operationInst = doOperation();

    insts.insert(insts.end(), evalLhs.begin(), evalLhs.end());
    insts.insert(insts.end(), evalRhs.begin(), evalRhs.end());
    insts.insert(insts.end(), loadInst.begin(), loadInst.end());
    insts.insert(insts.end(), castTo.begin(), castTo.end());
    insts.insert(insts.end(), operationInst.begin(), operationInst.end());
    insts.insert(insts.end(), castFrom.begin(), castFrom.end());
    insts.insert(insts.end(), storeInst.begin(), storeInst.end());

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitPointerAddition(const Types::DataType &type, AST::Expression *exp1, AST::Expression *exp2)
{
    auto [eval1, v1] = emitTackyAndConvert(exp1);
    auto [eval2, v2] = emitTackyAndConvert(exp2);
    auto dstName = createTmp(std::make_optional(type));
    auto dst = _arena.alloc<TACKY::Var>(dstName);

    TACKY::Val *ptr = nullptr;
    TACKY::Val *index = nullptr;

    if (type == *exp1->getDataType())
    {
        ptr = v1;
        index = v2;
    }
    else
    {
        ptr = v2;
        index = v1;
    }

    auto scale = getPtrScale(type);
    auto insts = std::vector<TACKY::Instruction *>{};

    insts.insert(insts.end(), eval1.begin(), eval1.end());
    insts.insert(insts.end(), eval2.begin(), eval2.end());
    insts.push_back(_arena.alloc<TACKY::AddPtr>(ptr, index, scale, dst));

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitSubtractionFromPointer(const Types::DataType &type, AST::Expression *ptrExp, AST::Expression *indexExp)
{
    auto [eval1, ptr] = emitTackyAndConvert(ptrExp);
    auto [eval2, index] = emitTackyAndConvert(indexExp);
    auto dstName = createTmp(std::make_optional(type));
    auto dst = _arena.alloc<TACKY::Var>(dstName);
    auto negatedIndex = _arena.alloc<TACKY::Var>(createTmp(Types::makeLongType()));
    auto scale = getPtrScale(type);

    auto insts = std::vector<TACKY::Instruction *>{};
    insts.insert(insts.end(), eval1.begin(), eval1.end());
    insts.insert(insts.end(), eval2.begin(), eval2.end());
    insts.push_back(_arena.alloc<TACKY::Unary>(TACKY::UnaryOp::Negate, index, negatedIndex));
    insts.push_back(_arena.alloc<TACKY::AddPtr>(ptr, negatedIndex, scale, dst));

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitPointerDiff(const Types::DataType &type, AST::Expression *exp1, AST::Expression *exp2)
{
    auto [eval1, v1] = emitTackyAndConvert(exp1);
    auto [eval2, v2] = emitTackyAndConvert(exp2);
    auto ptrDiff = _arena.alloc<TACKY::Var>(createTmp(Types::makeLongType()));
    auto dstName = createTmp(std::make_optional(type));
    auto dst = _arena.alloc<TACKY::Var>(dstName);
    auto scale = _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstLong(static_cast<int64_t>(getPtrScale(*exp1->getDataType())))));

    auto insts = std::vector<TACKY::Instruction *>{};
    insts.insert(insts.end(), eval1.begin(), eval1.end());
    insts.insert(insts.end(), eval2.begin(), eval2.end());
    insts.push_back(_arena.alloc<TACKY::Binary>(TACKY::BinaryOp::Subtract, v1, v2, ptrDiff));
    insts.push_back(_arena.alloc<TACKY::Binary>(TACKY::BinaryOp::Divide, ptrDiff, scale, dst));

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitDotOperator(AST::Dot *dot)
{
    auto t = dot->getDataType().value();
    auto strct = dot->getStructOrUnion();
    auto member = dot->getMember();

    auto memberOffset = getMemberOffset(member, *strct->getDataType());
    auto [insts, innerObj] = emitTackyForExp(strct);

    auto plainOper = std::get_if<PlainOperand>(innerObj);
    auto subObj = std::get_if<SubObject>(innerObj);
    auto derefPtr = std::get_if<DereferencedPointer>(innerObj);

    if (plainOper && plainOper->val->getType() == TACKY::NodeType::Var)
    {
        auto v = static_cast<TACKY::Var *>(plainOper->val)->getName();
        return {
            insts,
            _arena.alloc<ExpResult>(SubObject{v, memberOffset}),
        };
    }

    if (subObj)
    {
        return {
            insts,
            _arena.alloc<ExpResult>(SubObject{subObj->base, subObj->offset + memberOffset}),
        };
    }

    if (derefPtr)
    {
        if (memberOffset == 0)
        {
            return {
                insts,
                innerObj,
            };
        }
        else
        {
            auto dst = _arena.alloc<TACKY::Var>(
                createTmp(
                    std::make_optional(
                        Types::makePointerType(std::make_shared<Types::DataType>(t)))));
            auto index = _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstLong(memberOffset)));
            auto addPtrInst = _arena.alloc<TACKY::AddPtr>(derefPtr->val, index, 1, dst);
            insts.push_back(addPtrInst);

            return {
                insts,
                _arena.alloc<ExpResult>(DereferencedPointer{dst}),
            };
        }
    }

    throw std::runtime_error("Internal error: found dot operator applied to constant");
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitArrowOperator(AST::Arrow *arrow)
{
    auto t = arrow->getDataType().value();
    auto strct = arrow->getStructOrUnion();
    auto member = arrow->getMember();

    auto memberOffset = getMemberPointerOffset(member, *strct->getDataType());
    auto [insts, ptr] = emitTackyAndConvert(strct);

    if (memberOffset == 0)
    {
        return {
            insts,
            _arena.alloc<ExpResult>(DereferencedPointer{ptr}),
        };
    }
    else
    {
        auto dst = _arena.alloc<TACKY::Var>(
            createTmp(
                std::make_optional(
                    Types::makePointerType(std::make_shared<Types::DataType>(t)))));
        auto index = _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstLong(memberOffset)));
        auto addPtrInst = _arena.alloc<TACKY::AddPtr>(ptr, index, 1, dst);
        insts.push_back(addPtrInst);

        return {
            insts,
            _arena.alloc<ExpResult>(DereferencedPointer{dst}),
        };
    }
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitSubscript(AST::Subscript *subscript)
{
    auto [insts, result] = emitPointerAddition(Types::makePointerType(std::make_shared<Types::DataType>(*subscript->getDataType())), subscript->getExp1(), subscript->getExp2());

    if (auto plainOperand = std::get_if<PlainOperand>(result))
    {
        return {
            insts,
            _arena.alloc<ExpResult>(DereferencedPointer{plainOperand->val}),
        };
    }
    else
    {
        throw std::runtime_error("Internal error: expected result of pointer addition to be lvalue converted");
    }
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitDereference(AST::Dereference *dereference)
{
    auto [insts, result] = emitTackyAndConvert(dereference->getInnerExp());
    return {
        insts,
        _arena.alloc<ExpResult>(DereferencedPointer{result}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitAddrOf(AST::AddrOf *addrOf)
{
    auto [insts, result] = emitTackyForExp(addrOf->getInnerExp());
    if (auto plainOperand = std::get_if<PlainOperand>(result))
    {
        auto dst = _arena.alloc<TACKY::Var>(createTmp(addrOf->getDataType()));
        insts.push_back(
            _arena.alloc<TACKY::GetAddress>(plainOperand->val, dst));
        return {
            insts,
            _arena.alloc<ExpResult>(PlainOperand{dst}),
        };
    }
    else if (auto derefPtr = std::get_if<DereferencedPointer>(result))
    {
        return {
            insts,
            _arena.alloc<ExpResult>(PlainOperand{derefPtr->val})};
    }
    else if (auto subObj = std::get_if<SubObject>(result))
    {
        auto dst = _arena.alloc<TACKY::Var>(createTmp(addrOf->getDataType()));
        auto getAddr = _arena.alloc<TACKY::GetAddress>(_arena.alloc<TACKY::Var>(subObj->base), dst);
        insts.push_back(getAddr);
        if (subObj->offset == 0)
        {
            return {
                insts,
                _arena.alloc<ExpResult>(PlainOperand{dst}),
            };
        }
        else
        {
            auto index = _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstLong(subObj->offset)));
            auto addPtr = _arena.alloc<TACKY::AddPtr>(dst, index, 1, dst);
            insts.push_back(addPtr);
            return {
                insts,
                _arena.alloc<ExpResult>(PlainOperand{dst}),
            };
        }
    }

    throw std::runtime_error("Internal error: Invalid expression for address of");
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitAndExp(AST::Binary *binary)
{
    std::vector<TACKY::Instruction *> innerEval{};

    auto [innerEval1, v1] = emitTackyAndConvert(binary->getExp1());
    auto [innerEval2, v2] = emitTackyAndConvert(binary->getExp2());

    auto falseLabel = UniqueIds::makeLabel("and_false");
    auto endLabel = UniqueIds::makeLabel("and_end");

    auto dstName = createTmp(std::make_optional(Types::makeIntType()));
    auto dst = _arena.alloc<TACKY::Var>(dstName);

    innerEval.insert(innerEval.end(), innerEval1.begin(), innerEval1.end());
    innerEval.push_back(_arena.alloc<TACKY::JumpIfZero>(v1, falseLabel));
    innerEval.insert(innerEval.end(), innerEval2.begin(), innerEval2.end());
    innerEval.push_back(_arena.alloc<TACKY::JumpIfZero>(v2, falseLabel));
    innerEval.push_back(_arena.alloc<TACKY::Copy>(_arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstInt(1))), dst));
    innerEval.push_back(_arena.alloc<TACKY::Jump>(endLabel));
    innerEval.push_back(_arena.alloc<TACKY::Label>(falseLabel));
    innerEval.push_back(_arena.alloc<TACKY::Copy>(_arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstInt(0))), dst));
    innerEval.push_back(_arena.alloc<TACKY::Label>(endLabel));

    return {
        innerEval,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitOrExp(AST::Binary *binary)
{
    std::vector<TACKY::Instruction *> innerEval{};

    auto [innerEval1, v1] = emitTackyAndConvert(binary->getExp1());
    auto [innerEval2, v2] = emitTackyAndConvert(binary->getExp2());

    auto trueLabel = UniqueIds::makeLabel("or_true");
    auto endLabel = UniqueIds::makeLabel("or_end");

    auto dstName = createTmp(std::make_optional(Types::makeIntType()));
    auto dst = _arena.alloc<TACKY::Var>(dstName);

    innerEval.insert(innerEval.end(), innerEval1.begin(), innerEval1.end());
    innerEval.push_back(_arena.alloc<TACKY::JumpIfNotZero>(v1, trueLabel));
    innerEval.insert(innerEval.end(), innerEval2.begin(), innerEval2.end());
    innerEval.push_back(_arena.alloc<TACKY::JumpIfNotZero>(v2, trueLabel));
    innerEval.push_back(_arena.alloc<TACKY::Copy>(_arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstInt(0))), dst));
    innerEval.push_back(_arena.alloc<TACKY::Jump>(endLabel));
    innerEval.push_back(_arena.alloc<TACKY::Label>(trueLabel));
    innerEval.push_back(_arena.alloc<TACKY::Copy>(_arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstInt(1))), dst));
    innerEval.push_back(_arena.alloc<TACKY::Label>(endLabel));

    return {
        innerEval,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitCastExp(AST::Cast *cast)
{
    auto [innerEval, res] = emitTackyAndConvert(cast->getExp());
    auto optSrcType = cast->getExp()->getDataType();
    if (!optSrcType.has_value())
        throw std::runtime_error("Internal error: Cast to funtion type");

    if (optSrcType.value() == cast->getTargetType() || Types::isVoidType(cast->getTargetType()))
    {
        return {
            innerEval,
            _arena.alloc<ExpResult>(PlainOperand{res}),
        };
    }

    auto dstName = createTmp(cast->getTargetType());
    auto dst = _arena.alloc<TACKY::Var>(dstName);
    auto castInst = getCastInst(res, dst, *optSrcType, cast->getTargetType());

    auto insts = std::vector<TACKY::Instruction *>{};
    insts.insert(insts.end(), innerEval.begin(), innerEval.end());
    insts.push_back(castInst);

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitAssignment(AST::Expression *lhs, AST::Expression *rhs)
{
    auto [lhsInsts, lval] = emitTackyForExp(lhs);
    auto [rhsInsts, rval] = emitTackyAndConvert(rhs);

    auto insts = std::vector<TACKY::Instruction *>{};
    insts.insert(insts.end(), lhsInsts.begin(), lhsInsts.end());
    insts.insert(insts.end(), rhsInsts.begin(), rhsInsts.end());

    if (auto plainOperand = std::get_if<PlainOperand>(lval))
    {
        insts.push_back(_arena.alloc<TACKY::Copy>(rval, plainOperand->val));
    }
    else if (auto derefPtr = std::get_if<DereferencedPointer>(lval))
    {
        insts.push_back(_arena.alloc<TACKY::Store>(rval, derefPtr->val));
    }
    else if (auto subObj = std::get_if<SubObject>(lval))
    {
        insts.push_back(_arena.alloc<TACKY::CopyToOffset>(rval, subObj->base, subObj->offset));
    }

    return {
        insts,
        _arena.alloc<ExpResult>(PlainOperand{rval}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitUnaryExp(AST::Unary *unary)
{
    auto [innerEval, src] = emitTackyAndConvert(unary->getExp());

    auto dstName = createTmp(unary->getDataType());
    auto dst = _arena.alloc<TACKY::Var>(dstName);
    auto op = convertUnop(unary->getOp());

    innerEval.push_back(_arena.alloc<TACKY::Unary>(op, src, dst));

    return {
        innerEval,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitBinaryExp(AST::Binary *binary)
{
    std::vector<TACKY::Instruction *> innerEval{};

    auto [innerEval1, src1] = emitTackyAndConvert(binary->getExp1());
    auto [innerEval2, src2] = emitTackyAndConvert(binary->getExp2());

    innerEval.insert(innerEval.end(), innerEval1.begin(), innerEval1.end());
    innerEval.insert(innerEval.end(), innerEval2.begin(), innerEval2.end());

    auto dstName = createTmp(binary->getDataType());
    auto dst = _arena.alloc<TACKY::Var>(dstName);
    auto tackyOp = convertBinop(binary->getOp());

    innerEval.push_back(_arena.alloc<TACKY::Binary>(tackyOp, src1, src2, dst));

    return {
        innerEval,
        _arena.alloc<ExpResult>(PlainOperand{dst}),
    };
}

std::pair<std::vector<TACKY::Instruction *>, TACKY::Val *> TackyGen::emitTackyAndConvert(AST::Expression *exp)
{
    auto [insts, result] = emitTackyForExp(exp);
    if (auto plainOperand = std::get_if<PlainOperand>(result))
    {
        return {
            insts,
            plainOperand->val,
        };
    }
    else if (auto derefPtr = std::get_if<DereferencedPointer>(result))
    {
        auto dst = _arena.alloc<TACKY::Var>(createTmp(exp->getDataType()));
        insts.push_back(_arena.alloc<TACKY::Load>(derefPtr->val, dst));
        return {
            insts,
            dst,
        };
    }
    else if (auto subObj = std::get_if<SubObject>(result))
    {
        auto dst = _arena.alloc<TACKY::Var>(createTmp(exp->getDataType()));
        insts.push_back(_arena.alloc<TACKY::CopyFromOffset>(subObj->base, subObj->offset, dst));
        return {
            insts,
            dst,
        };
    }

    throw std::runtime_error("Internal error: Invalid expression for emitTackyAndConvert");
}

std::pair<std::vector<TACKY::Instruction *>, ExpResult *> TackyGen::emitTackyForExp(AST::Expression *exp)
{
    switch (exp->getType())
    {
    case AST::NodeType::Constant:
    {
        return {
            {},
            _arena.alloc<ExpResult>(PlainOperand{_arena.alloc<TACKY::Constant>(dynamic_cast<AST::Constant *>(exp)->getConst())})};
    }
    case AST::NodeType::Var:
    {
        return {
            {},
            _arena.alloc<ExpResult>(PlainOperand{_arena.alloc<TACKY::Var>(dynamic_cast<AST::Var *>(exp)->getName())}),
        };
    }
    case AST::NodeType::String:
    {
        auto string = dynamic_cast<AST::String *>(exp);
        auto strId = _symbolTable.addString(string->getStr());

        return {
            {},
            _arena.alloc<ExpResult>(PlainOperand{_arena.alloc<TACKY::Var>(strId)}),
        };
    }
    case AST::NodeType::Unary:
    {
        auto unary = dynamic_cast<AST::Unary *>(exp);

        switch (unary->getOp())
        {
        case AST::UnaryOp::Incr:
        {
            auto constType = Types::isPointerType(*unary->getDataType()) ? std::make_optional(Types::makeLongType()) : unary->getDataType();
            return emitCompoundExpression(AST::BinaryOp::Add, unary->getExp(), mkAstConst(constType, 1), unary->getDataType());
        }
        case AST::UnaryOp::Decr:
        {
            auto constType = Types::isPointerType(*unary->getDataType()) ? std::make_optional(Types::makeLongType()) : unary->getDataType();
            return emitCompoundExpression(AST::BinaryOp::Subtract, unary->getExp(), mkAstConst(constType, 1), unary->getDataType());
        }
        default:
        {
            return emitUnaryExp(unary);
        }
        }
    }
    case AST::NodeType::Cast:
        return emitCastExp(dynamic_cast<AST::Cast *>(exp));
    case AST::NodeType::Binary:
    {
        auto binary = dynamic_cast<AST::Binary *>(exp);
        switch (binary->getOp())
        {
        case AST::BinaryOp::And:
        {
            return emitAndExp(binary);
        }
        case AST::BinaryOp::Or:
        {
            return emitOrExp(binary);
        }
        default:
        {
            if (binary->getOp() == AST::BinaryOp::Add && Types::isPointerType(*binary->getDataType()))
                return emitPointerAddition(*binary->getDataType(), binary->getExp1(), binary->getExp2());
            else if (binary->getOp() == AST::BinaryOp::Subtract && Types::isPointerType(*binary->getDataType()))
                return emitSubtractionFromPointer(*binary->getDataType(), binary->getExp1(), binary->getExp2());
            else if (binary->getOp() == AST::BinaryOp::Subtract && Types::isPointerType(*binary->getExp1()->getDataType()))
                // at least one operand is pointer, but result isn't, must be subtracting one pointer from another
                return emitPointerDiff(*binary->getDataType(), binary->getExp1(), binary->getExp2());

            return emitBinaryExp(binary);
        }
        }
    }
    case AST::NodeType::Assignment:
    {
        auto assignment = dynamic_cast<AST::Assignment *>(exp);
        return emitAssignment(assignment->getLeftExp(), assignment->getRightExp());
    }

    case AST::NodeType::CompoundAssignment:
    {
        auto compoundAssignment = dynamic_cast<AST::CompoundAssignment *>(exp);
        return emitCompoundExpression(compoundAssignment->getOp(), compoundAssignment->getLeftExp(), compoundAssignment->getRightExp(), compoundAssignment->getResultType());
    }
    case AST::NodeType::PostfixIncr:
    {
        auto postfixIncr = dynamic_cast<AST::PostfixIncr *>(exp);
        return emitPostfix(AST::BinaryOp::Add, postfixIncr->getExp());
    }
    case AST::NodeType::PostfixDecr:
    {
        auto postfixDecr = dynamic_cast<AST::PostfixDecr *>(exp);
        return emitPostfix(AST::BinaryOp::Subtract, postfixDecr->getExp());
    }
    case AST::NodeType::Conditional:
    {
        return emitConditionalExp(dynamic_cast<AST::Conditional *>(exp));
    }
    case AST::NodeType::FunctionCall:
    {
        return emitFunCall(dynamic_cast<AST::FunctionCall *>(exp));
    }
    case AST::NodeType::Dereference:
    {
        return emitDereference(dynamic_cast<AST::Dereference *>(exp));
    }
    case AST::NodeType::AddrOf:
    {
        return emitAddrOf(dynamic_cast<AST::AddrOf *>(exp));
    }
    case AST::NodeType::Subscript:
    {
        return emitSubscript(dynamic_cast<AST::Subscript *>(exp));
    }
    case AST::NodeType::SizeOfT:
    {
        return {
            std::vector<TACKY::Instruction *>{},
            _arena.alloc<ExpResult>(PlainOperand{evalSize(*dynamic_cast<AST::SizeOfT *>(exp)->getTypeName())}),
        };
    }
    case AST::NodeType::SizeOf:
    {
        return {
            std::vector<TACKY::Instruction *>{},
            _arena.alloc<ExpResult>(PlainOperand{evalSize(*dynamic_cast<AST::SizeOf *>(exp)->getInnerExp()->getDataType())}),
        };
    }
    case AST::NodeType::Dot:
    {
        return emitDotOperator(dynamic_cast<AST::Dot *>(exp));
    }
    case AST::NodeType::Arrow:
    {
        return emitArrowOperator(dynamic_cast<AST::Arrow *>(exp));
    }
    default:
        throw std::invalid_argument("Internal error: Invalid expression");
    }
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForIfStatement(AST::If *ifStmt)
{
    std::vector<TACKY::Instruction *> insts{};

    if (ifStmt->getElseClause() == nullptr)
    {
        auto endLabel = UniqueIds::makeLabel("if_end");

        auto [evalCond, c] = emitTackyAndConvert(ifStmt->getCondition());
        auto evalThen = emitTackyForStatement(ifStmt->getThenClause());

        insts.insert(insts.end(), evalCond.begin(), evalCond.end());
        insts.push_back(_arena.alloc<TACKY::JumpIfZero>(c, endLabel));
        insts.insert(insts.end(), evalThen.begin(), evalThen.end());
        insts.push_back(_arena.alloc<TACKY::Label>(endLabel));
    }
    else
    {
        auto elseLabel = UniqueIds::makeLabel("if_else");
        auto endLabel = UniqueIds::makeLabel("if_end");

        auto [evalCond, c] = emitTackyAndConvert(ifStmt->getCondition());
        auto evalThen = emitTackyForStatement(ifStmt->getThenClause());
        auto evalElse = emitTackyForStatement(ifStmt->getElseClause());

        insts.insert(insts.end(), evalCond.begin(), evalCond.end());
        insts.push_back(_arena.alloc<TACKY::JumpIfZero>(c, elseLabel));
        insts.insert(insts.end(), evalThen.begin(), evalThen.end());
        insts.push_back(_arena.alloc<TACKY::Jump>(endLabel));
        insts.push_back(_arena.alloc<TACKY::Label>(elseLabel));
        insts.insert(insts.end(), evalElse.begin(), evalElse.end());
        insts.push_back(_arena.alloc<TACKY::Label>(endLabel));
    }

    return insts;
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForSwitch(AST::Switch *switchStmt)
{
    auto brkLabel = breakLabel(switchStmt->getId());
    auto [evalControl, c] = emitTackyAndConvert(switchStmt->getControl());
    auto cmpResult = _arena.alloc<TACKY::Var>(createTmp(switchStmt->getControl()->getDataType()));

    if (!switchStmt->getOptCases().has_value())
    {
        throw std::runtime_error("Switch case map is not defined!");
    }

    auto cases = switchStmt->getOptCases().value();

    std::vector<TACKY::Instruction *> jumpToCases{};

    std::optional<std::string> defaultCaseId = std::nullopt;
    for (const auto &[key, id] : cases)
    {
        if (key != nullptr) // It's a case statement
        {
            jumpToCases.push_back(
                _arena.alloc<TACKY::Binary>(
                    TACKY::BinaryOp::Equal,
                    _arena.alloc<TACKY::Constant>(key),
                    c,
                    cmpResult));

            jumpToCases.push_back(
                _arena.alloc<TACKY::JumpIfNotZero>(cmpResult, id));
        }
        else
        {
            // A default case, we'll treat it later below
            defaultCaseId = std::make_optional(id);
        }
    }

    TACKY::Instruction *defaultTacky = nullptr;

    if (defaultCaseId.has_value())
        defaultTacky = _arena.alloc<TACKY::Jump>(defaultCaseId.value());

    auto bodyTacky = emitTackyForStatement(switchStmt->getBody());

    std::vector<TACKY::Instruction *> insts{};

    insts.insert(insts.end(), evalControl.begin(), evalControl.end());
    insts.insert(insts.end(), jumpToCases.begin(), jumpToCases.end());
    if (defaultTacky != nullptr)
        insts.push_back(defaultTacky);
    insts.push_back(_arena.alloc<TACKY::Jump>(brkLabel));
    insts.insert(insts.end(), bodyTacky.begin(), bodyTacky.end());
    insts.push_back(_arena.alloc<TACKY::Label>(brkLabel));

    return insts;
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForStatement(AST::Statement *stmt)
{
    switch (stmt->getType())
    {
    case AST::NodeType::Return:
    {
        auto returnStmt = dynamic_cast<AST::Return *>(stmt);

        std::vector<TACKY::Instruction *> insts{};
        TACKY::Val *val = nullptr;

        if (returnStmt->getValue() != nullptr)
        {
            auto [evalExp, v] = emitTackyAndConvert(returnStmt->getValue());
            insts = evalExp;
            val = v;
        }
        else
        {
            insts = {};
            val = nullptr;
        }

        insts.push_back(_arena.alloc<TACKY::Return>(val));
        return insts;
    }
    case AST::NodeType::ExpressionStmt:
    {
        auto [insts, _] = emitTackyForExp(dynamic_cast<AST::ExpressionStmt *>(stmt)->getExp()); // Discard the evaluated v destination, we only care the side effect
        return insts;
    }
    case AST::NodeType::If:
    {
        return emitTackyForIfStatement(dynamic_cast<AST::If *>(stmt));
    }
    case AST::NodeType::Compound:
    {
        auto compoundStmt = dynamic_cast<AST::Compound *>(stmt);
        auto insts = std::vector<TACKY::Instruction *>{};

        for (auto blockItem : compoundStmt->getBlock())
        {
            auto innerInsts = emitTackyForBlockItem(blockItem);
            insts.insert(insts.end(), innerInsts.begin(), innerInsts.end());
        }

        return insts;
    }
    case AST::NodeType::LabeledStatement:
    {
        auto labeledStmt = dynamic_cast<AST::LabeledStatement *>(stmt);

        auto insts = emitTackyForStatement(labeledStmt->getStatement());
        insts.insert(insts.begin(), _arena.alloc<TACKY::Label>(labeledStmt->getLabel()));

        return insts;
    }
    case AST::NodeType::Goto:
    {
        return {
            _arena.alloc<TACKY::Jump>(dynamic_cast<AST::Goto *>(stmt)->getLabel()),
        };
    }
    case AST::NodeType::Break:
    {
        return {
            _arena.alloc<TACKY::Jump>(breakLabel(dynamic_cast<AST::Break *>(stmt)->getId())),
        };
    }
    case AST::NodeType::Continue:
    {
        return {
            _arena.alloc<TACKY::Jump>(continueLabel(dynamic_cast<AST::Continue *>(stmt)->getId())),
        };
    }
    case AST::NodeType::While:
    {
        return emitTackyForWhileLoop(dynamic_cast<AST::While *>(stmt));
    }
    case AST::NodeType::DoWhile:
    {
        return emitTackyForDoLoop(dynamic_cast<AST::DoWhile *>(stmt));
    }
    case AST::NodeType::For:
    {
        return emitTackyForForLoop(dynamic_cast<AST::For *>(stmt));
    }
    case AST::NodeType::Switch:
    {
        return emitTackyForSwitch(dynamic_cast<AST::Switch *>(stmt));
    }
    case AST::NodeType::Case:
    {
        auto caseStmt = dynamic_cast<AST::Case *>(stmt);
        auto insts = std::vector<TACKY::Instruction *>{};

        insts.push_back(_arena.alloc<TACKY::Label>(caseStmt->getId()));
        auto innerInsts = emitTackyForStatement(caseStmt->getBody());
        insts.insert(insts.end(), innerInsts.begin(), innerInsts.end());

        return insts;
    }
    case AST::NodeType::Default:
    {
        auto defaultStmt = dynamic_cast<AST::Default *>(stmt);
        auto insts = std::vector<TACKY::Instruction *>{};

        insts.push_back(_arena.alloc<TACKY::Label>(defaultStmt->getId()));
        auto innerInsts = emitTackyForStatement(defaultStmt->getBody());
        insts.insert(insts.end(), innerInsts.begin(), innerInsts.end());

        return insts;
    }
    case AST::NodeType::Null:
    {
        return {};
    }
    default:
        throw std::invalid_argument("Internal error: Invalid statement");
    }
}

std::vector<TACKY::Instruction *> TackyGen::emitStringInit(const std::string &s, const std::string &dst, int offset)
{
    std::vector<TACKY::Instruction *> insts;
    size_t len_s = s.size();
    size_t i = 0;

    while (i < len_s)
    {
        if (len_s - i >= 8)
        {
            // Pack 8 chars into a 64-bit integer (little-endian)
            uint64_t l = 0;
            for (int j = 0; j < 8; ++j)
            {
                l |= (static_cast<uint64_t>(static_cast<unsigned char>(s[i + j])) << (8 * j));
            }
            insts.push_back(
                _arena.alloc<TACKY::CopyToOffset>(
                    _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstLong(static_cast<int64_t>(l)))),
                    dst,
                    offset + static_cast<int>(i)));
            i += 8;
        }
        else if (len_s - i >= 4)
        {
            // Pack 4 chars into a 32-bit integer (little-endian)
            uint32_t val = 0;
            for (int j = 0; j < 4; ++j)
            {
                val |= (static_cast<uint32_t>(static_cast<unsigned char>(s[i + j])) << (8 * j));
            }
            insts.push_back(
                _arena.alloc<TACKY::CopyToOffset>(
                    _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstInt(static_cast<int32_t>(val)))),
                    dst,
                    offset + static_cast<int>(i)));
            i += 4;
        }
        else
        {
            // Single char
            int8_t c = static_cast<int8_t>(s[i]);
            insts.push_back(
                _arena.alloc<TACKY::CopyToOffset>(
                    _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstChar(c))),
                    dst,
                    offset + static_cast<int>(i)));
            i += 1;
        }
    }

    return insts;
}

std::vector<TACKY::Instruction *> TackyGen::emitCompoundInit(AST::Initializer *init, const std::string &name, ssize_t offset)
{
    if (auto singleInit = dynamic_cast<AST::SingleInit *>(init))
    {
        if (singleInit->getExp()->getType() == AST::NodeType::String && Types::isArrayType(singleInit->getDataType().value()))
        {
            auto string = dynamic_cast<AST::String *>(singleInit->getExp());
            auto arrayType = Types::getArrayType(singleInit->getDataType().value());

            auto str = string->getStr();
            auto arraySize = arrayType->size;
            auto strLen = str.size();
            auto paddingLen = arraySize - strLen;
            std::string paddedStr = str + std::string(paddingLen, '\0');
            return emitStringInit(paddedStr, name, offset);
        }

        auto [evalInit, v] = emitTackyAndConvert(singleInit->getExp());
        evalInit.push_back(_arena.alloc<TACKY::CopyToOffset>(v, name, offset));
        return evalInit;
    }
    else if (auto compoundInit = dynamic_cast<AST::CompoundInit *>(init))
    {
        auto newInits = std::vector<TACKY::Instruction *>{};

        if (compoundInit->getDataType().has_value() && Types::isArrayType(compoundInit->getDataType().value()))
        {
            auto arrayType = Types::getArrayType(compoundInit->getDataType().value());
            for (size_t i = 0; i < compoundInit->getInits().size(); ++i)
            {
                auto elemInit = compoundInit->getInits()[i];
                auto newOffset = offset + (i * Types::getSize(*arrayType->elemType, _typeTable));
                auto innerInits = emitCompoundInit(elemInit, name, newOffset);
                newInits.insert(newInits.end(), innerInits.begin(), innerInits.end());
            }
            return newInits;
        }
        else if (compoundInit->getDataType().has_value() && Types::isStructType(compoundInit->getDataType().value()))
        {
            auto structType = Types::getStructType(compoundInit->getDataType().value());
            auto membersMap = _typeTable.getMembers(structType->tag);
            std::vector<TypeTableNS::MemberEntry> members;
            for (const auto &kv : membersMap)
            {
                members.push_back(kv.second);
            }
            for (size_t i = 0; i < compoundInit->getInits().size(); ++i)
            {
                auto innit = compoundInit->getInits()[i];
                auto memb = members[i];
                auto memOffset = offset + memb.offset;
                auto innerInits = emitCompoundInit(innit, name, memOffset);
                newInits.insert(newInits.end(), innerInits.begin(), innerInits.end());
            }
            return newInits;
        }
        else if (compoundInit->getDataType().has_value() && Types::isUnionType(compoundInit->getDataType().value()))
        {
            auto unionType = Types::getUnionType(compoundInit->getDataType().value());

            if (compoundInit->getInits().size() != 1)
                throw std::runtime_error("Internal error: compound init for union doesn't have exactly one element");
            else
                return emitCompoundInit(compoundInit->getInits()[0], name, offset);
        }
        else
        {
            throw std::runtime_error("Internal error: compound init has non-array type");
        }
    }
    else
    {
        throw std::invalid_argument("Internal error: Invalid initializer type");
    }
}

std::vector<TACKY::Instruction *> TackyGen::emitLocalDeclaration(AST::Declaration *decl)
{
    if (auto varDecl = dynamic_cast<AST::VariableDeclaration *>(decl))
    {
        if (varDecl->getOptStorageClass().has_value())
        {
            // With storage class in local declaration, variable should have been processed in TypeChecking pass
            // thus it should be already in symbol table
            // We don't process them here.
            return {};
        }
        return emitVarDeclaration(dynamic_cast<AST::VariableDeclaration *>(decl));
    }
    else // FunDecl or StructDecl
        return {};
}

std::vector<TACKY::Instruction *> TackyGen::emitVarDeclaration(AST::VariableDeclaration *varDecl)
{
    if (varDecl->getInit() != nullptr)
    {
        if (auto singleInit = dynamic_cast<AST::SingleInit *>(varDecl->getInit()))
        {
            if (singleInit->getExp()->getType() == AST::NodeType::String && Types::isArrayType(singleInit->getDataType().value()))
            {
                return emitCompoundInit(singleInit, varDecl->getName(), 0);
            }

            // Treat declaration with initializer as assignment
            auto lhs = _arena.alloc<AST::Var>(varDecl->getName());
            lhs->setDataType(std::make_optional(varDecl->getVarType()));
            auto [evalAssignment, _] = emitAssignment(lhs, singleInit->getExp());

            return evalAssignment;
        }
        else if (auto compoundInit = dynamic_cast<AST::CompoundInit *>(varDecl->getInit()))
        {
            return emitCompoundInit(compoundInit, varDecl->getName(), 0);
        }
    }

    return {};
}

std::vector<TACKY::Instruction *> TackyGen::emitTackyForBlockItem(AST::BlockItem *blockItem)
{
    switch (blockItem->getType())
    {
    case AST::NodeType::FunctionDeclaration:
    case AST::NodeType::VariableDeclaration:
    case AST::NodeType::TypeDeclaration:
        return emitLocalDeclaration(dynamic_cast<AST::Declaration *>(blockItem));
    default:
        return emitTackyForStatement(dynamic_cast<AST::Statement *>(blockItem));
    }
}

TACKY::Function *TackyGen::emitFunDeclaration(AST::FunctionDeclaration *fnDecl)
{
    auto insts = std::vector<TACKY::Instruction *>{};

    if (fnDecl->getBody() != nullptr)
    {
        bool global = _symbolTable.isGlobal(fnDecl->getName());

        for (auto blockItem : *fnDecl->getBody())
        {
            auto innerInsts = emitTackyForBlockItem(blockItem);
            insts.insert(insts.end(), innerInsts.begin(), innerInsts.end());
        }

        auto extraReturn = _arena.alloc<TACKY::Return>(
            _arena.alloc<TACKY::Constant>(std::make_shared<Constants::Const>(Constants::makeConstInt(0))));
        insts.push_back(extraReturn);

        return _arena.alloc<TACKY::Function>(fnDecl->getName(), global, fnDecl->getParams(), insts);
    }

    return nullptr;
}

std::vector<TACKY::TopLevel *> TackyGen::convertSymbolsToTacky()
{
    std::vector<TACKY::TopLevel *> staticVars{};

    for (const auto &[name, symbol] : _symbolTable.getAllSymbols())
    {
        if (auto staticAttrs = Symbols::getStaticAttr(symbol.attrs))
        {
            if (auto initial = Symbols::getInitial(staticAttrs->init))
            {
                staticVars.push_back(
                    _arena.alloc<TACKY::StaticVariable>(
                        name,
                        staticAttrs->global,
                        symbol.type,
                        initial.value().staticInits));
            }
            else if (auto tentative = Symbols::getTentative(staticAttrs->init))
            {
                staticVars.push_back(
                    _arena.alloc<TACKY::StaticVariable>(
                        name,
                        staticAttrs->global,
                        symbol.type,
                        Initializers::zero(symbol.type, _typeTable)));
            }
            else
            {
                // staticAttrs is a NoInitializer, do nothing
            }
        }
        else if (auto constAttr = Symbols::getConstAttr(symbol.attrs))
        {
            staticVars.push_back(
                _arena.alloc<TACKY::StaticConstant>(
                    name,
                    symbol.type,
                    constAttr->init));
        }
        else
        {
            // Do nothing
        }
    }

    return staticVars;
}

TACKY::Program *TackyGen::gen(AST::Program *prog)
{
    auto tackyFnDefs = std::vector<TACKY::Function *>{};

    for (const auto decl : prog->getDeclarations())
    {
        if (auto fnDecl = dynamic_cast<AST::FunctionDeclaration *>(decl))
        {
            auto newFn = emitFunDeclaration(fnDecl);
            if (newFn != nullptr)
                tackyFnDefs.push_back(newFn);
        }
    }

    auto tackyVarDefs = std::vector<TACKY::TopLevel *>{convertSymbolsToTacky()};

    auto tackyDefs = std::vector<TACKY::TopLevel *>{};
    std::copy(tackyVarDefs.begin(), tackyVarDefs.end(), std::back_inserter(tackyDefs));
    std::copy(tackyFnDefs.begin(), tackyFnDefs.end(), std::back_inserter(tackyDefs));

    return _arena.alloc<TACKY::Program>(tackyDefs);
}