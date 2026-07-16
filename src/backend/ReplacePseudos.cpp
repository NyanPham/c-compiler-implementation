#include <utility>
#include <map>
#include <string>

#include "Assembly.h"
#include "ReplacePseudos.h"
#include "../Rounding.h"

ReplacementState
ReplacePseudos::createInitState(int startingOffset)
{
    return {
        currOffset : startingOffset,
        offsetMap : {},
    };
}

std::pair<int, ReplacementState>
ReplacePseudos::calculateOffset(const std::string &name, ReplacementState &state)
{
    auto size = _asmSymbolTable.getSize(name);
    auto alignment = _asmSymbolTable.getAlignment(name);
    int newOffset = Rounding::roundAwayFromZero(alignment, state.currOffset - size);

    ReplacementState newState = {
        currOffset : newOffset,
        offsetMap : state.offsetMap,
    };

    newState.offsetMap[name] = newOffset;

    return {
        newOffset,
        newState,
    };
}

ReplaceOperandPair
ReplacePseudos::replaceOperand(Assembly::Operand *operand, ReplacementState &state)
{
    if (auto pseudo = dynamic_cast<Assembly::Pseudo *>(operand))
    {
        if (_asmSymbolTable.isStatic(pseudo->getName()))
        {
            return {
                _arena.alloc<Assembly::Data>(pseudo->getName(), 0),
                state,
            };
        }
        else
        {
            auto it = state.offsetMap.find(pseudo->getName());
            if (it != state.offsetMap.end())
            {
                return {
                    _arena.alloc<Assembly::Memory>(_arena.alloc<Assembly::Reg>(Assembly::RegName::BP), it->second),
                    state,
                };
            }
            else
            {
                auto [newOffset, newState] = calculateOffset(pseudo->getName(), state);

                return {
                    _arena.alloc<Assembly::Memory>(_arena.alloc<Assembly::Reg>(Assembly::RegName::BP), newOffset),
                    newState,
                };
            }
        }
    }
    else if (auto pseudoMem = dynamic_cast<Assembly::PseudoMem *>(operand))
    {
        if (_asmSymbolTable.isStatic(pseudoMem->getBase()))
        {
            return {
                _arena.alloc<Assembly::Data>(pseudoMem->getBase(), pseudoMem->getOffset()),
                state,
            };
        }
        else
        {
            auto it = state.offsetMap.find(pseudoMem->getBase());
            if (it != state.offsetMap.end())
            {
                // We've already assigned this operand a stack slot
                return {
                    _arena.alloc<Assembly::Memory>(_arena.alloc<Assembly::Reg>(Assembly::RegName::BP), it->second + pseudoMem->getOffset()),
                    state,
                };
            }
            else
            {
                // assign operand name a stack slot, and add its offset to the offset w/tin operand.name to get new operand
                auto [newOffset, newState] = calculateOffset(pseudoMem->getBase(), state);
                return {
                    _arena.alloc<Assembly::Memory>(_arena.alloc<Assembly::Reg>(Assembly::RegName::BP), newOffset + pseudoMem->getOffset()),
                    newState,
                };
            }
        }
    }
    else
    {
        return {operand, state};
    }
}

ReplaceInstPair
ReplacePseudos::replacePseudosInInstruction(Assembly::Instruction *inst, ReplacementState &state)
{
    switch (inst->getType())
    {
    case Assembly::NodeType::Mov:
    {
        auto mov = static_cast<Assembly::Mov *>(inst);

        auto [newSrc, state1] = replaceOperand(mov->getSrc(), state);
        auto [newDst, state2] = replaceOperand(mov->getDst(), state1);

        auto newMov = _arena.alloc<Assembly::Mov>(mov->getAsmType(), newSrc, newDst);

        return {
            newMov,
            state2,
        };
    }
    case Assembly::NodeType::Movsx:
    {
        auto movsx = static_cast<Assembly::Movsx *>(inst);

        auto [newSrc, state1] = replaceOperand(movsx->getSrc(), state);
        auto [newDst, state2] = replaceOperand(movsx->getDst(), state1);

        auto newMovsx = _arena.alloc<Assembly::Movsx>(movsx->getSrcType(), movsx->getDstType(), newSrc, newDst);

        return {
            newMovsx,
            state2,
        };
    }
    case Assembly::NodeType::MovZeroExtend:
    {
        auto movzx = static_cast<Assembly::MovZeroExtend *>(inst);

        auto [newSrc, state1] = replaceOperand(movzx->getSrc(), state);
        auto [newDst, state2] = replaceOperand(movzx->getDst(), state1);

        auto newMovzx = _arena.alloc<Assembly::MovZeroExtend>(movzx->getSrcType(), movzx->getDstType(), newSrc, newDst);

        return {
            newMovzx,
            state2,
        };
    }
    case Assembly::NodeType::Lea:
    {
        auto lea = static_cast<Assembly::Lea *>(inst);

        auto [newSrc, state1] = replaceOperand(lea->getSrc(), state);
        auto [newDst, state2] = replaceOperand(lea->getDst(), state1);

        auto newLea = _arena.alloc<Assembly::Lea>(newSrc, newDst);

        return {
            newLea,
            state2,
        };
    }
    case Assembly::NodeType::Unary:
    {
        auto unary = static_cast<Assembly::Unary *>(inst);

        auto [newDst, state1] = replaceOperand(unary->getOperand(), state);

        auto newUnary = _arena.alloc<Assembly::Unary>(unary->getOp(), unary->getAsmType(), newDst);

        return {
            newUnary,
            state1,
        };
    }
    case Assembly::NodeType::Binary:
    {
        auto binary = static_cast<Assembly::Binary *>(inst);

        auto [newSrc, state1] = replaceOperand(binary->getSrc(), state);
        auto [newDst, state2] = replaceOperand(binary->getDst(), state1);

        auto newBinary = _arena.alloc<Assembly::Binary>(binary->getOp(), binary->getAsmType(), newSrc, newDst);

        return {
            newBinary,
            state2,
        };
    }
    case Assembly::NodeType::Cmp:
    {
        auto cmp = static_cast<Assembly::Cmp *>(inst);

        auto [newSrc, state1] = replaceOperand(cmp->getSrc(), state);
        auto [newDst, state2] = replaceOperand(cmp->getDst(), state1);

        auto newCmp = _arena.alloc<Assembly::Cmp>(cmp->getAsmType(), newSrc, newDst);

        return {
            newCmp,
            state2,
        };
    }
    case Assembly::NodeType::Idiv:
    {
        auto idiv = static_cast<Assembly::Idiv *>(inst);

        auto [newOperand, state1] = replaceOperand(idiv->getOperand(), state);

        auto newIdiv = _arena.alloc<Assembly::Idiv>(idiv->getAsmType(), newOperand);

        return {
            newIdiv,
            state1,
        };
    }
    case Assembly::NodeType::Div:
    {
        auto div = static_cast<Assembly::Div *>(inst);

        auto [newOperand, state1] = replaceOperand(div->getOperand(), state);

        auto newDiv = _arena.alloc<Assembly::Div>(div->getAsmType(), newOperand);

        return {
            newDiv,
            state1,
        };
    }
    case Assembly::NodeType::SetCC:
    {
        auto setCC = static_cast<Assembly::SetCC *>(inst);

        auto [newOperand, state1] = replaceOperand(setCC->getOperand(), state);

        auto newSetCC = _arena.alloc<Assembly::SetCC>(setCC->getCondCode(), newOperand);

        return {
            newSetCC,
            state1,
        };
    }
    case Assembly::NodeType::Push:
    {
        auto push = static_cast<Assembly::Push *>(inst);

        auto [newOperand, state1] = replaceOperand(push->getOperand(), state);
        auto newPush = _arena.alloc<Assembly::Push>(newOperand);

        return {
            newPush,
            state1,
        };
    }
    case Assembly::NodeType::Cvttsd2si:
    {
        auto cvt = static_cast<Assembly::Cvttsd2si *>(inst);

        auto [newSrc, state1] = replaceOperand(cvt->getSrc(), state);
        auto [newDst, state2] = replaceOperand(cvt->getDst(), state1);
        auto newCvt = _arena.alloc<Assembly::Cvttsd2si>(cvt->getAsmType(), newSrc, newDst);

        return {
            newCvt,
            state2,
        };
    }
    case Assembly::NodeType::Cvtsi2sd:
    {
        auto cvt = static_cast<Assembly::Cvtsi2sd *>(inst);

        auto [newSrc, state1] = replaceOperand(cvt->getSrc(), state);
        auto [newDst, state2] = replaceOperand(cvt->getDst(), state1);
        auto newCvt = _arena.alloc<Assembly::Cvtsi2sd>(cvt->getAsmType(), newSrc, newDst);

        return {
            newCvt,
            state2,
        };
    }

    case Assembly::NodeType::Ret:
    case Assembly::NodeType::Cdq:
    case Assembly::NodeType::Label:
    case Assembly::NodeType::JmpCC:
    case Assembly::NodeType::Jmp:
    case Assembly::NodeType::Call:
    {
        return {
            inst,
            state,
        };
    }
    case Assembly::NodeType::Pop:
        throw std::runtime_error("Internal error");
    default:
        throw std::runtime_error("Invalid instruction to replace operand!");
    }
}

Assembly::TopLevel *
ReplacePseudos::replacePseudosInTopLevel(Assembly::TopLevel *topLevel)
{
    if (auto func = dynamic_cast<Assembly::Function *>(topLevel))
    {
        // should we stick returns_on_stack in the AST or symbol table?
        int startingOffset = 0;
        if (_asmSymbolTable.returnsOnStack(func->getName()))
        {
            startingOffset = -8;
        }

        auto currState{createInitState(startingOffset)};
        std::vector<Assembly::Instruction *> fixedInstructions{};

        for (auto inst : func->getInstructions())
        {
            auto [newInst, newState] = replacePseudosInInstruction(inst, currState);
            currState = newState;
            fixedInstructions.push_back(newInst);
        }
        _asmSymbolTable.setBytesRequired(func->getName(), currState.currOffset);

        return _arena.alloc<Assembly::Function>(func->getName(), func->isGlobal(), fixedInstructions);
    }
    else
        return topLevel;
}

Assembly::Program *
ReplacePseudos::replacePseudos(Assembly::Program *prog)
{
    std::vector<Assembly::TopLevel *> fixedTls{};

    for (auto tl : prog->getTopLevels())
    {
        auto fixedTl = replacePseudosInTopLevel(tl);
        fixedTls.push_back(fixedTl);
    }

    return _arena.alloc<Assembly::Program>(fixedTls);
}