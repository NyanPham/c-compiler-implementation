#include "DeadStoreElim.h"
#include "../optimizations/OptimizeUtils.h"
#include "../utils/TackyPrettyPrint.h"
#include "../BackwardDataflow.h"
#include <set>
#include <map>
#include <vector>
#include <algorithm>
#include <variant>
#include <iostream>

namespace
{

    using StringSet = std::set<std::string>;
    using Instr = TACKY::Instruction;
    using ValPtr = TACKY::Val *;
    using Block = cfg::BasicBlock<StringSet, Instr>;
    using Graph = cfg::Graph<StringSet, Instr>;

    // Helper: add variable to set if it's a Var
    void addVar(ValPtr v, StringSet &set)
    {
        if (v && v->getType() == TACKY::NodeType::Var)
            set.insert(static_cast<TACKY::Var *>(v)->getName());
    }

    // Helper: remove variable from set if it's a Var
    void removeVar(ValPtr v, StringSet &set)
    {
        if (v && v->getType() == TACKY::NodeType::Var)
            set.erase(static_cast<TACKY::Var *>(v)->getName());
    }

    // Transfer function for a block (reverse order, with per-instruction annotation)
    Block transfer(const StringSet &staticAndAliasedVars, const Block &block, const StringSet &endLiveVars)
    {
        StringSet live = endLiveVars;
        std::vector<std::pair<StringSet, Instr *>> annotatedInstrs;

        for (auto it = block.instructions.rbegin(); it != block.instructions.rend(); ++it)
        {
            annotatedInstrs.emplace_back(live, it->second);
            const auto &instr = it->second;
            switch (instr->getType())
            {
            case TACKY::NodeType::Binary:
            {
                auto b = static_cast<TACKY::Binary *>(instr);
                removeVar(b->getDst(), live);
                addVar(b->getSrc1(), live);
                addVar(b->getSrc2(), live);
                break;
            }
            case TACKY::NodeType::Unary:
            {
                auto u = static_cast<TACKY::Unary *>(instr);
                removeVar(u->getDst(), live);
                addVar(u->getSrc(), live);
                break;
            }
            case TACKY::NodeType::JumpIfZero:
            {
                auto jz = static_cast<TACKY::JumpIfZero *>(instr);
                addVar(jz->getCond(), live);
                break;
            }
            case TACKY::NodeType::JumpIfNotZero:
            {
                auto jnz = static_cast<TACKY::JumpIfNotZero *>(instr);
                addVar(jnz->getCond(), live);
                break;
            }
            case TACKY::NodeType::Copy:
            {
                auto c = static_cast<TACKY::Copy *>(instr);
                removeVar(c->getDst(), live);
                addVar(c->getSrc(), live);
                break;
            }
            case TACKY::NodeType::Return:
            {
                auto r = static_cast<TACKY::Return *>(instr);
                if (r->getValue() != nullptr)
                    addVar(r->getValue(), live);
                break;
            }
            case TACKY::NodeType::FunCall:
            {
                auto f = static_cast<TACKY::FunCall *>(instr);
                if (f->getDst() != nullptr)
                    removeVar(f->getDst(), live);
                for (const auto arg : f->getArgs())
                    addVar(arg, live);
                live.insert(staticAndAliasedVars.begin(), staticAndAliasedVars.end());
                break;
            }
            case TACKY::NodeType::SignExtend:
            {
                auto sx = static_cast<TACKY::SignExtend *>(instr);
                removeVar(sx->getDst(), live);
                addVar(sx->getSrc(), live);
                break;
            }
            case TACKY::NodeType::ZeroExtend:
            {
                auto zx = static_cast<TACKY::ZeroExtend *>(instr);
                removeVar(zx->getDst(), live);
                addVar(zx->getSrc(), live);
                break;
            }
            case TACKY::NodeType::DoubleToInt:
            {
                auto d2i = static_cast<TACKY::DoubleToInt *>(instr);
                removeVar(d2i->getDst(), live);
                addVar(d2i->getSrc(), live);
                break;
            }
            case TACKY::NodeType::IntToDouble:
            {
                auto i2d = static_cast<TACKY::IntToDouble *>(instr);
                removeVar(i2d->getDst(), live);
                addVar(i2d->getSrc(), live);
                break;
            }
            case TACKY::NodeType::DoubleToUInt:
            {
                auto d2u = static_cast<TACKY::DoubleToUInt *>(instr);
                removeVar(d2u->getDst(), live);
                addVar(d2u->getSrc(), live);
                break;
            }
            case TACKY::NodeType::UIntToDouble:
            {
                auto u2d = static_cast<TACKY::UIntToDouble *>(instr);
                removeVar(u2d->getDst(), live);
                addVar(u2d->getSrc(), live);
                break;
            }
            case TACKY::NodeType::Truncate:
            {
                auto t = static_cast<TACKY::Truncate *>(instr);
                removeVar(t->getDst(), live);
                addVar(t->getSrc(), live);
                break;
            }
            case TACKY::NodeType::AddPtr:
            {
                auto ap = static_cast<TACKY::AddPtr *>(instr);
                removeVar(ap->getDst(), live);
                addVar(ap->getPtr(), live);
                addVar(ap->getIndex(), live);
                break;
            }
            case TACKY::NodeType::GetAddress:
            {
                auto ga = static_cast<TACKY::GetAddress *>(instr);
                removeVar(ga->getDst(), live);
                break;
            }
            case TACKY::NodeType::Load:
            {
                auto l = static_cast<TACKY::Load *>(instr);
                removeVar(l->getDst(), live);
                addVar(l->getSrcPtr(), live);
                live.insert(staticAndAliasedVars.begin(), staticAndAliasedVars.end());
                break;
            }
            case TACKY::NodeType::Store:
            {
                auto s = static_cast<TACKY::Store *>(instr);
                addVar(s->getSrc(), live);
                addVar(s->getDstPtr(), live);
                break;
            }
            case TACKY::NodeType::CopyToOffset:
            {
                auto c2o = static_cast<TACKY::CopyToOffset *>(instr);
                addVar(c2o->getSrc(), live);
                break;
            }
            case TACKY::NodeType::CopyFromOffset:
            {
                // Fake a var to remove from live set (since it's a string inside TACKY IR)
                // Just remove from live manually.
                auto cfo = static_cast<TACKY::CopyFromOffset *>(instr);
                removeVar(cfo->getDst(), live);
                live.insert(cfo->getSrc());
                break;
            }
            default:
                break; // Jump, Label, Return None, etc.
            }
        }
        std::reverse(annotatedInstrs.begin(), annotatedInstrs.end());
        Block out = block;
        out.instructions = std::move(annotatedInstrs);
        out.value = live;
        return out;
    }

    // Meet function: union of live variables from all successors
    StringSet meet(const StringSet &staticVars, const Graph &cfg, const Block &block)
    {
        StringSet live;
        for (const auto &succ : block.succs)
        {
            if (succ.kind == cfg::NodeID::Kind::Exit)
            {
                live.insert(staticVars.begin(), staticVars.end());
            }
            else if (succ.kind == cfg::NodeID::Kind::Block)
            {
                const auto &succBlk = cfg.basicBlocks.at(succ.index);
                live.insert(succBlk.value.begin(), succBlk.value.end());
            }
        }
        return live;
    }

    // Print the annotated CFG for debugging
    void printLiveVarCFG(const Graph &cfg, const std::string &extraTag = "")
    {
        std::cout << "==== DeadStoreElim CFG with Live Variables ====" << std::endl;
        std::cout << "Debug label: " << cfg.debugLabel << "_dse" << extraTag << std::endl;
        for (const auto &[idx, block] : cfg.basicBlocks)
        {
            std::cout << "Block " << idx << ":\n";
            std::cout << "  Live variables: { ";
            bool first = true;
            for (const auto &var : block.value)
            {
                if (!first)
                    std::cout << ", ";
                std::cout << var;
                first = false;
            }
            std::cout << " }\n";
            std::cout << "  Instructions:\n";
            for (const auto &InstrPair : block.instructions)
            {
                std::cout << "    [Live before]: { ";
                bool first = true;
                for (const auto &var : InstrPair.first)
                {
                    if (!first)
                        std::cout << ", ";
                    std::cout << var;
                    first = false;
                }
                std::cout << " }\n";
                std::cout << "    ";
                TackyPrettyPrint printer;
                printer.visit(*InstrPair.second, false);
                std::cout << "\n";
            }
            std::cout << std::endl;
        }
    }

    // Is this a dead store?
    bool isDeadStore(const std::pair<StringSet, Instr *> &InstrPair)
    {
        const auto &liveVars = InstrPair.first;
        const auto &instr = InstrPair.second;
        if (instr->getType() == TACKY::NodeType::FunCall || instr->getType() == TACKY::NodeType::Store)
            return false;
        auto dst = OptimizeUtils::getDst(instr);
        if (dst.has_value() && dst.value()->getType() == TACKY::NodeType::Var)
        {
            auto v = static_cast<TACKY::Var *>(dst.value())->getName();
            return liveVars.count(v) == 0;
        }
        return false;
    }

    // Get all static variables from the symbol table
    StringSet getStaticVars(const Symbols::SymbolTable &symbolTable)
    {
        StringSet result;
        for (const auto &[name, sym] : symbolTable.getAllSymbols())
        {
            if (std::holds_alternative<Symbols::StaticAttr>(sym.attrs))
                result.insert(name);
        }
        return result;
    }

} // end anonymous namespace

cfg::Graph<std::monostate, TACKY::Instruction> eliminateDeadStores(
    const std::set<std::string> &aliasedVars,
    const cfg::Graph<std::monostate, TACKY::Instruction> &cfg,
    const Symbols::SymbolTable &symbolTable,
    bool debug)
{
    StringSet staticVars = getStaticVars(symbolTable);
    StringSet staticAndAliasedVars = staticVars;
    staticAndAliasedVars.insert(aliasedVars.begin(), aliasedVars.end());

    // Backward dataflow analysis using BackwardDataflow::analyze
    auto debugPrinter = [&](const Graph &g)
    {
        if (debug)
            printLiveVarCFG(g, "in_progress");
    };
    auto meetFn = [&](const Graph &g, const Block &blk)
    {
        return meet(staticVars, g, blk);
    };
    auto transferFn = [&](const Block &blk, const StringSet &endLiveVars)
    {
        return transfer(staticAndAliasedVars, blk, endLiveVars);
    };

    auto annotatedCfg = BackwardDataflow::analyze<std::string, Instr>(
        debugPrinter, meetFn, transferFn, cfg);

    if (debug)
        printLiveVarCFG(annotatedCfg, "annotated");

    // Remove dead stores
    auto transformedCfg = annotatedCfg;
    for (auto &[idx, block] : transformedCfg.basicBlocks)
    {
        std::vector<std::pair<StringSet, Instr *>> newInstrs;
        for (const auto &InstrPair : block.instructions)
        {
            if (!isDeadStore(InstrPair))
                newInstrs.push_back(InstrPair);
        }
        block.instructions = std::move(newInstrs);
    }

    if (debug)
        printLiveVarCFG(transformedCfg, "transformed");

    // Remove annotations
    return cfg::stripAnnotations(transformedCfg);
}