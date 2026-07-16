#include "OptimizeUtils.h"

namespace OptimizeUtils
{

    std::optional<TACKY::Val *> getDst(TACKY::Instruction *instr)
    {
        using namespace TACKY;
        switch (instr->getType())
        {
        case NodeType::Copy:
            return static_cast<Copy *>(instr)->getDst();
        case NodeType::FunCall:
        {
            auto fn = static_cast<FunCall *>(instr);
            if (fn->getDst() != nullptr)
                return fn->getDst();
            return std::nullopt;
        }
        case NodeType::Unary:
            return static_cast<Unary *>(instr)->getDst();
        case NodeType::Binary:
            return static_cast<Binary *>(instr)->getDst();
        case NodeType::SignExtend:
            return static_cast<SignExtend *>(instr)->getDst();
        case NodeType::ZeroExtend:
            return static_cast<ZeroExtend *>(instr)->getDst();
        case NodeType::DoubleToInt:
            return static_cast<DoubleToInt *>(instr)->getDst();
        case NodeType::DoubleToUInt:
            return static_cast<DoubleToUInt *>(instr)->getDst();
        case NodeType::UIntToDouble:
            return static_cast<UIntToDouble *>(instr)->getDst();
        case NodeType::IntToDouble:
            return static_cast<IntToDouble *>(instr)->getDst();
        case NodeType::Truncate:
            return static_cast<Truncate *>(instr)->getDst();
        case NodeType::GetAddress:
            return static_cast<GetAddress *>(instr)->getDst();
        case NodeType::Load:
            return static_cast<Load *>(instr)->getDst();
        case NodeType::AddPtr:
            return static_cast<AddPtr *>(instr)->getDst();
        // Since CopyToOffset's dst is a string, it has no `TACKY::Val` destination directly
        // that we can return via this API easily, except by making a fake var. We skip it or adapt it
        // like the original:
        case NodeType::CopyToOffset:
        {
            // Note: Since we are using Raw Pointers with ArenaAllocator, we shouldn't dynamically
            // create new objects without the Arena here unless necessary.
            // In the original, it created a fake `Var(dst)`. For now we can return nullopt.
            // If optimization actually relies on this for CopyToOffset, we might need a workaround.
            // For now, let's keep it safe.
            return std::nullopt;
        }
        case NodeType::CopyFromOffset:
            return static_cast<CopyFromOffset *>(instr)->getDst();
        default:
            // Store, Return, Jump, JumpIfZero, JumpIfNotZero, Label, etc.
            return std::nullopt;
        }
    }

    bool isStatic(const std::string &varName, const Symbols::SymbolTable &symbolTable)
    {
        auto sym = symbolTable.get(varName);
        return Symbols::isStaticAttr(sym.attrs);
    }

}