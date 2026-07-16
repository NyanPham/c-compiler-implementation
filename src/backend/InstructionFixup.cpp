#include <string>
#include <vector>
#include <limits>
#include <algorithm>

#include "Assembly.h"
#include "InstructionFixup.h"
#include "../Rounding.h"

// Helper functions
inline bool isLargerThanByte(int64_t imm)
{
    return imm >= 256LL || imm < -128LL;
}

inline int64_t convertTo64Bit(int32_t value)
{
    return static_cast<int64_t>(value);
}

inline bool isLarge(const int64_t imm)
{
    int64_t int32Max = convertTo64Bit(std::numeric_limits<int32_t>::max());
    int64_t int32Min = convertTo64Bit(std::numeric_limits<int32_t>::min());
    return imm > int32Max || imm < int32Min;
}

bool isLargerThanUint(const int64_t imm)
{
    int64_t maxUnsigned32 = static_cast<int64_t>(std::numeric_limits<uint32_t>::max());
    int64_t int32Min = convertTo64Bit(std::numeric_limits<int32_t>::min());
    return imm > maxUnsigned32 || imm < int32Min;
}

bool isMemoryOperand(Assembly::Operand* operand)
{
    switch (operand->getType())
    {
    case Assembly::NodeType::Memory:
    case Assembly::NodeType::Data:
    case Assembly::NodeType::Indexed:
        return true;
    default:
        return false;
    }
}

bool isImmOperand(Assembly::Operand* operand)
{
    return operand->getType() == Assembly::NodeType::Imm;
}

bool isXmm(Assembly::Reg* reg)
{
    switch (reg->getName())
    {
    case Assembly::RegName::XMM0:
    case Assembly::RegName::XMM1:
    case Assembly::RegName::XMM2:
    case Assembly::RegName::XMM3:
    case Assembly::RegName::XMM4:
    case Assembly::RegName::XMM5:
    case Assembly::RegName::XMM6:
    case Assembly::RegName::XMM7:
    case Assembly::RegName::XMM8:
    case Assembly::RegName::XMM9:
    case Assembly::RegName::XMM10:
    case Assembly::RegName::XMM11:
    case Assembly::RegName::XMM12:
    case Assembly::RegName::XMM13:
    case Assembly::RegName::XMM14:
    case Assembly::RegName::XMM15:
        return true;
    default:
        return false;
    }
}

// Helper for stack adjustment
Assembly::Instruction*
emitStackAdjustment(int bytesForLocals, int calleeSavedCount, ArenaAllocator& _arena)
{
    int calleeSavedBytes = calleeSavedCount * 8;
    int totalStackBytes = calleeSavedBytes + bytesForLocals;
    int adjustedStackBytes = Rounding::roundAwayFromZero(16, totalStackBytes);
    int64_t stackAdjustment = static_cast<int64_t>(adjustedStackBytes - calleeSavedBytes);

    return _arena.alloc<Assembly::Binary>(
        Assembly::BinaryOp::Sub,
        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
        _arena.alloc<Assembly::Imm>(stackAdjustment),
        _arena.alloc<Assembly::Reg>(Assembly::RegName::SP));
}

std::vector<Assembly::Instruction*>
InstructionFixup::fixupInstruction(
    Assembly::Instruction* inst,
    const std::vector<Assembly::RegName> &calleeSavedRegs)
{
    switch (inst->getType())
    {
    case Assembly::NodeType::Mov:
    {
        auto mov = static_cast<Assembly::Mov*>(inst);

        if (isMemoryOperand(mov->getSrc()) && isMemoryOperand(mov->getDst()))
        {
            auto scratchReg{
                _arena.alloc<Assembly::Reg>(Assembly::isAsmDouble(*mov->getAsmType())
                                                ? Assembly::RegName::XMM14
                                                : Assembly::RegName::R10)};

            return {
                _arena.alloc<Assembly::Mov>(mov->getAsmType(), mov->getSrc(), scratchReg),
                _arena.alloc<Assembly::Mov>(mov->getAsmType(), scratchReg, mov->getDst()),
            };
        }
        else if (
            Assembly::isAsmQuadword(*mov->getAsmType()) &&
            isImmOperand(mov->getSrc()) &&
            isMemoryOperand(mov->getDst()) &&
            isLarge(static_cast<Assembly::Imm*>(mov->getSrc())->getValue()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    mov->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                    mov->getDst()),
            };
        }
        else if (
            Assembly::isAsmLongword(*mov->getAsmType()) &&
            isImmOperand(mov->getSrc()) &&
            isLargerThanUint(static_cast<Assembly::Imm*>(mov->getSrc())->getValue()))
        {
            int64_t bitmask = convertTo64Bit(0xffffffff);
            int64_t reduced = static_cast<Assembly::Imm*>(mov->getSrc())->getValue() & bitmask;

            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Longword()),
                    _arena.alloc<Assembly::Imm>(reduced),
                    mov->getDst()),
            };
        }
        else if (
            Assembly::isAsmByte(*mov->getAsmType()) &&
            isImmOperand(mov->getSrc()) &&
            isLargerThanByte(static_cast<Assembly::Imm*>(mov->getSrc())->getValue()))
        {
            auto reduced = static_cast<uint8_t>(static_cast<Assembly::Imm*>(mov->getSrc())->getValue());
            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Byte()),
                    _arena.alloc<Assembly::Imm>(reduced),
                    mov->getDst()),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Movsx:
    {
        auto movsx = static_cast<Assembly::Movsx*>(inst);

        if (
            isImmOperand(movsx->getSrc()) &&
            isMemoryOperand(movsx->getDst()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    movsx->getSrcType(),
                    movsx->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Movsx>(
                    movsx->getSrcType(),
                    movsx->getDstType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                _arena.alloc<Assembly::Mov>(
                    movsx->getDstType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11),
                    movsx->getDst()),
            };
        }
        else if (movsx->getSrc()->getType() == Assembly::NodeType::Imm)
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    movsx->getSrcType(),
                    movsx->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Movsx>(
                    movsx->getSrcType(),
                    movsx->getDstType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                    movsx->getDst()),
            };
        }
        else if (isMemoryOperand(movsx->getDst()))
        {
            return {
                _arena.alloc<Assembly::Movsx>(
                    movsx->getSrcType(),
                    movsx->getDstType(),
                    movsx->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                _arena.alloc<Assembly::Mov>(
                    movsx->getDstType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11),
                    movsx->getDst()),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::MovZeroExtend:
    {
        auto movzx = static_cast<Assembly::MovZeroExtend*>(inst);

        auto byteType = _arena.alloc<Assembly::AsmType>(Assembly::Byte());
        auto longwordType = _arena.alloc<Assembly::AsmType>(Assembly::Longword());
        auto r10 = _arena.alloc<Assembly::Reg>(Assembly::RegName::R10);
        auto r11 = _arena.alloc<Assembly::Reg>(Assembly::RegName::R11);

        if (Assembly::isAsmByte(*movzx->getSrcType()) && isImmOperand(movzx->getSrc()))
        {
            if (isMemoryOperand(movzx->getDst()))
            {
                return {
                    _arena.alloc<Assembly::Mov>(byteType, movzx->getSrc(), r10),
                    _arena.alloc<Assembly::MovZeroExtend>(byteType, movzx->getDstType(), r10, r11),
                    _arena.alloc<Assembly::Mov>(movzx->getDstType(), r11, movzx->getDst()),
                };
            }
            else
            {
                return {
                    _arena.alloc<Assembly::Mov>(byteType, movzx->getSrc(), r10),
                    _arena.alloc<Assembly::MovZeroExtend>(byteType, movzx->getDstType(), r10, movzx->getDst()),
                };
            }
        }
        else if (Assembly::isAsmByte(*movzx->getSrcType()) && isMemoryOperand(movzx->getDst()))
        {
            return {
                _arena.alloc<Assembly::MovZeroExtend>(byteType, movzx->getDstType(), movzx->getSrc(), r11),
                _arena.alloc<Assembly::Mov>(movzx->getDstType(), r11, movzx->getDst()),
            };
        }
        else if (Assembly::isAsmLongword(*movzx->getSrcType()) && isMemoryOperand(movzx->getDst()))
        {
            return {
                _arena.alloc<Assembly::Mov>(longwordType, movzx->getSrc(), r11),
                _arena.alloc<Assembly::Mov>(movzx->getDstType(), r11, movzx->getDst()),
            };
        }
        else if (Assembly::isAsmLongword(*movzx->getSrcType()))
        {
            return {
                _arena.alloc<Assembly::Mov>(longwordType, movzx->getSrc(), movzx->getDst()),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Idiv:
    {
        auto idiv = static_cast<Assembly::Idiv*>(inst);

        if (isImmOperand(idiv->getOperand()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    idiv->getAsmType(),
                    static_cast<Assembly::Imm*>(idiv->getOperand()),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Idiv>(
                    idiv->getAsmType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Div:
    {
        auto div = static_cast<Assembly::Div*>(inst);

        if (isImmOperand(div->getOperand()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    div->getAsmType(),
                    static_cast<Assembly::Imm*>(div->getOperand()),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Div>(
                    div->getAsmType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Lea:
    {
        auto lea = static_cast<Assembly::Lea*>(inst);

        if (isMemoryOperand(lea->getDst()))
        {
            return {
                _arena.alloc<Assembly::Lea>(lea->getSrc(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                _arena.alloc<Assembly::Mov>(_arena.alloc<Assembly::AsmType>(Assembly::Quadword()), _arena.alloc<Assembly::Reg>(Assembly::RegName::R11), lea->getDst()),
            };
        }

        return {inst};
    }
    case Assembly::NodeType::Binary:
    {
        auto binary = static_cast<Assembly::Binary*>(inst);

        if (Assembly::isAsmDouble(*binary->getAsmType()))
        {
            if (binary->getDst()->getType() == Assembly::NodeType::Reg)
            {
                return {binary};
            }

            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Double()),
                    binary->getDst(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15)),
                _arena.alloc<Assembly::Binary>(
                    binary->getOp(),
                    _arena.alloc<Assembly::AsmType>(Assembly::Double()),
                    binary->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15)),
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Double()),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15),
                    binary->getDst()),
            };
        }

        switch (binary->getOp())
        {
        case Assembly::BinaryOp::Add:
        case Assembly::BinaryOp::Sub:
        case Assembly::BinaryOp::And:
        case Assembly::BinaryOp::Or:
        case Assembly::BinaryOp::Xor:
        {
            if (
                Assembly::isAsmQuadword(*binary->getAsmType()) &&
                isImmOperand(binary->getSrc()) &&
                isLarge(static_cast<Assembly::Imm*>(binary->getSrc())->getValue()))
            {
                return {
                    _arena.alloc<Assembly::Mov>(
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        binary->getSrc(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                    _arena.alloc<Assembly::Binary>(
                        binary->getOp(),
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                        binary->getDst()),
                };
            }

            if (isMemoryOperand(binary->getSrc()) && isMemoryOperand(binary->getDst()))
            {
                auto RegR10{_arena.alloc<Assembly::Reg>(Assembly::RegName::R10)};

                return {
                    _arena.alloc<Assembly::Mov>(binary->getAsmType(), binary->getSrc(), RegR10),
                    _arena.alloc<Assembly::Binary>(binary->getOp(), binary->getAsmType(), RegR10, binary->getDst()),
                };
            }
            else
            {
                return {binary};
            }
        }
        case Assembly::BinaryOp::Mult:
        {
            if (
                isMemoryOperand(binary->getDst()) &&
                Assembly::isAsmQuadword(*binary->getAsmType()) &&
                isImmOperand(binary->getSrc()) &&
                isLarge(static_cast<Assembly::Imm*>(binary->getSrc())->getValue()))
            {
                return {
                    _arena.alloc<Assembly::Mov>(
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        binary->getSrc(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                    _arena.alloc<Assembly::Mov>(
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        binary->getDst(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                    _arena.alloc<Assembly::Binary>(
                        Assembly::BinaryOp::Mult,
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                    _arena.alloc<Assembly::Mov>(
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R11),
                        binary->getDst()),
                };
            }

            if (
                Assembly::isAsmQuadword(*binary->getAsmType()) &&
                isImmOperand(binary->getSrc()) &&
                isLarge(static_cast<Assembly::Imm*>(binary->getSrc())->getValue()))
            {
                return {
                    _arena.alloc<Assembly::Mov>(
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        binary->getSrc(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                    _arena.alloc<Assembly::Binary>(
                        Assembly::BinaryOp::Mult,
                        _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                        binary->getDst()),
                };
            }

            if (isMemoryOperand(binary->getDst()))
            {
                return {
                    _arena.alloc<Assembly::Mov>(
                        binary->getAsmType(),
                        binary->getDst(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                    _arena.alloc<Assembly::Binary>(
                        Assembly::BinaryOp::Mult,
                        binary->getAsmType(),
                        binary->getSrc(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                    _arena.alloc<Assembly::Mov>(
                        binary->getAsmType(),
                        _arena.alloc<Assembly::Reg>(Assembly::RegName::R11),
                        binary->getDst()),
                };
            }
            else
            {
                return {binary};
            }
        }
        default:
            return {inst};
        }
    }
    case Assembly::NodeType::Cmp:
    {
        auto cmp = static_cast<Assembly::Cmp*>(inst);

        if (Assembly::isAsmDouble(*cmp->getAsmType()))
        {
            if (cmp->getDst()->getType() == Assembly::NodeType::Reg)
            {
                return {cmp};
            }

            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Double()),
                    cmp->getDst(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15)),
                _arena.alloc<Assembly::Cmp>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Double()),
                    cmp->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15)),
            };
        }

        if (isMemoryOperand(cmp->getSrc()) && isMemoryOperand(cmp->getDst()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    cmp->getAsmType(),
                    cmp->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Cmp>(
                    cmp->getAsmType(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                    cmp->getDst()),
            };
        }
        else if (
            Assembly::isAsmQuadword(*cmp->getAsmType()) &&
            isImmOperand(cmp->getSrc()) &&
            isImmOperand(cmp->getDst()) &&
            isLarge(static_cast<Assembly::Imm*>(cmp->getSrc())->getValue()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    cmp->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    cmp->getDst(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                _arena.alloc<Assembly::Cmp>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
            };
        }
        else if (
            Assembly::isAsmQuadword(*cmp->getAsmType()) &&
            isImmOperand(cmp->getSrc()) &&
            isLarge(static_cast<Assembly::Imm*>(cmp->getSrc())->getValue()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    cmp->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Cmp>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10),
                    cmp->getDst()),
            };
        }
        else if (isImmOperand(cmp->getDst()))
        {
            auto immVal = static_cast<Assembly::Imm*>(cmp->getDst())->getValue();

            return {
                _arena.alloc<Assembly::Mov>(
                    cmp->getAsmType(),
                    _arena.alloc<Assembly::Imm>(immVal),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                _arena.alloc<Assembly::Cmp>(
                    cmp->getAsmType(),
                    cmp->getSrc(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R11))};
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Push:
    {
        auto push = static_cast<Assembly::Push*>(inst);

        if (auto reg = dynamic_cast<Assembly::Reg*>(push->getOperand());
            reg && isXmm(reg))
        {
            return {
                _arena.alloc<Assembly::Binary>(
                    Assembly::BinaryOp::Sub,
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    _arena.alloc<Assembly::Imm>(8),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::SP)),
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Double()),
                    reg,
                    _arena.alloc<Assembly::Memory>(_arena.alloc<Assembly::Reg>(Assembly::RegName::SP), 0)),
            };
        }

        if (isImmOperand(push->getOperand()) && isLarge(static_cast<Assembly::Imm*>(push->getOperand())->getValue()))
        {
            return {
                _arena.alloc<Assembly::Mov>(
                    _arena.alloc<Assembly::AsmType>(Assembly::Quadword()),
                    push->getOperand(),
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Push>(
                    _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Cvttsd2si:
    {
        auto cvt = static_cast<Assembly::Cvttsd2si*>(inst);
        if (cvt->getDst()->getType() != Assembly::NodeType::Reg)
        {
            return {
                _arena.alloc<Assembly::Cvttsd2si>(cvt->getAsmType(), cvt->getSrc(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R11)),
                _arena.alloc<Assembly::Mov>(cvt->getAsmType(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R11), cvt->getDst()),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Cvtsi2sd:
    {
        auto cvt = static_cast<Assembly::Cvtsi2sd*>(inst);
        if (isImmOperand(cvt->getSrc()) && isMemoryOperand(cvt->getDst()))
        {
            return {
                _arena.alloc<Assembly::Mov>(cvt->getAsmType(), cvt->getSrc(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Cvtsi2sd>(cvt->getAsmType(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R10), _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15)),
                _arena.alloc<Assembly::Mov>(_arena.alloc<Assembly::AsmType>(Assembly::Double()), _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15), cvt->getDst()),
            };
        }
        else if (isImmOperand(cvt->getSrc()))
        {
            return {
                _arena.alloc<Assembly::Mov>(cvt->getAsmType(), cvt->getSrc(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R10)),
                _arena.alloc<Assembly::Cvtsi2sd>(cvt->getAsmType(), _arena.alloc<Assembly::Reg>(Assembly::RegName::R10), cvt->getDst()),
            };
        }
        else if (isMemoryOperand(cvt->getDst()))
        {
            return {
                _arena.alloc<Assembly::Cvtsi2sd>(cvt->getAsmType(), cvt->getSrc(), _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15)),
                _arena.alloc<Assembly::Mov>(_arena.alloc<Assembly::AsmType>(Assembly::Double()), _arena.alloc<Assembly::Reg>(Assembly::RegName::XMM15), cvt->getDst()),
            };
        }
        else
        {
            return {inst};
        }
    }
    case Assembly::NodeType::Ret:
    {
        // Restore callee-saved registers in reverse order, then Ret
        std::vector<Assembly::Instruction*> restores;
        for (auto it = calleeSavedRegs.rbegin(); it != calleeSavedRegs.rend(); ++it)
        {
            restores.push_back(_arena.alloc<Assembly::Pop>(
                _arena.alloc<Assembly::Reg>(*it)));
        }
        restores.push_back(inst);
        return restores;
    }
    default:
        return {inst};
    }
}

Assembly::TopLevel*
InstructionFixup::fixupTopLevel(Assembly::TopLevel* topLevel)
{
    if (auto fun = dynamic_cast<Assembly::Function*>(topLevel))
    {
        int stackBytes = -_asmSymbolTable.getBytesRequired(fun->getName());
        auto calleeSavedRegsSet = _asmSymbolTable.getCalleeSavedRegsUsed(fun->getName());
        std::vector<Assembly::RegName> calleeSavedRegs{calleeSavedRegsSet.begin(), calleeSavedRegsSet.end()};

        // Prologue: stack adjustment and pushes
        std::vector<Assembly::Instruction*> setupInstructions;
        setupInstructions.push_back(emitStackAdjustment(stackBytes, static_cast<int>(calleeSavedRegs.size()), _arena));
        for (auto r : calleeSavedRegs)
        {
            setupInstructions.push_back(_arena.alloc<Assembly::Push>(
                _arena.alloc<Assembly::Reg>(r)));
        }

        // Fixup all instructions, passing calleeSavedRegs
        std::vector<Assembly::Instruction*> fixedInstructions = setupInstructions;
        for (auto inst : fun->getInstructions())
        {
            auto innerFixedInsts = fixupInstruction(inst, calleeSavedRegs);
            fixedInstructions.insert(fixedInstructions.end(), innerFixedInsts.begin(), innerFixedInsts.end());
        }

        return _arena.alloc<Assembly::Function>(fun->getName(), fun->isGlobal(), fixedInstructions);
    }
    else
        return topLevel;
}

Assembly::Program*
InstructionFixup::fixupProgram(Assembly::Program* prog)
{
    std::vector<Assembly::TopLevel*> fixedTls{};
    for (auto tl : prog->getTopLevels())
    {
        fixedTls.push_back(fixupTopLevel(tl));
    }
    return _arena.alloc<Assembly::Program>(fixedTls);
}