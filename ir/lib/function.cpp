#include <iostream>
#include <queue>
#include <ranges>
#include <args/args.hxx>
#include <scc/ir/argument.hpp>
#include <scc/ir/block.hpp>
#include <scc/ir/empty_value.hpp>
#include <scc/ir/function.hpp>
#include <scc/ir/type.hpp>

#include <scc/assert.hpp>

scc::ir::Function::Function(const FunctionType *type, std::string name)
    : Global(type, std::move(name))
{
    m_Result = type->GetResult();
    m_Variadic = type->IsVariadic();

    for (const auto *argument : *type)
        m_Arguments.push_back(std::make_unique<Argument>(argument));
}

scc::ir::Function::~Function()
{
    for (auto &block : m_Blocks)
    {
        block->ReplaceWith({});
        block->DropAll();
        block.reset();
    }

    m_Blocks.clear();

    for (auto &argument : m_Arguments)
    {
        argument->ReplaceWith({});
        argument.reset();
    }

    m_Arguments.clear();
}

const scc::ir::Type *scc::ir::Function::GetResult() const
{
    return m_Result;
}

bool scc::ir::Function::IsVariadic() const
{
    return m_Variadic;
}

std::ostream &scc::ir::Function::Print(std::ostream &stream) const
{
    m_Result->Print(stream << "function ") << " @" << m_Name << '(';

    for (auto i = m_Arguments.begin(); i != m_Arguments.end(); ++i)
    {
        if (i != m_Arguments.begin())
            stream << ", ";
        (*i)->Print(stream);
    }

    if (m_Variadic)
    {
        if (!m_Arguments.empty())
            stream << ", ";

        stream << "...";
    }

    stream << ')';

    if (m_Blocks.empty())
        return stream;

    stream << " {" << std::endl;

    for (auto &block : m_Blocks)
        block->Print(stream) << std::endl;

    return stream << '}';
}

std::ostream &scc::ir::Function::PrintAssembly(std::ostream &stream, LoweringContext &context) const
{
    Error("TODO");
}

void scc::ir::Function::InsertBlock(std::unique_ptr<Block> block)
{
    Assert(!!block, "block must not be null");

    for (auto &entry : m_Blocks)
        Assert(entry != block, "duplicate insert block");

    m_Blocks.push_back(std::move(block));
}

scc::ir::Block *scc::ir::Function::CreateBlock(std::string name)
{
    m_Blocks.push_back(std::make_unique<Block>(std::move(name), this));

    return m_Blocks.back().get();
}

scc::ir::Block *scc::ir::Function::GetEntryBlock() const
{
    if (m_Blocks.empty())
        return nullptr;
    return m_Blocks.front().get();
}

scc::ir::Block *scc::ir::Function::FindBlock(const std::string &name) const
{
    for (auto &block : m_Blocks)
        if (block->GetName() == name)
            return block.get();

    return {};
}

scc::ir::Value *scc::ir::Function::CreateEmpty(const Type *type, std::string name)
{
    auto value = std::make_unique<EmptyValue>(type, std::move(name));
    auto *ptr = value.get();

    m_Empties.push_back(std::move(value));

    return ptr;
}

scc::ir::Value *scc::ir::Function::FindValue(const std::string &name) const
{
    for (auto &argument : m_Arguments)
        if (argument->GetName() == name)
            return argument.get();

    for (auto &block : m_Blocks)
        if (auto *value = block->FindValue(name))
            return value;

    for (auto &empty : m_Empties)
        if (empty->GetName() == name)
            return empty.get();

    return {};
}

unsigned scc::ir::Function::GetArgumentCount() const
{
    return m_Arguments.size();
}

scc::ir::Argument *scc::ir::Function::GetArgument(const unsigned index) const
{
    AssertInBounds(index, m_Arguments.size());

    return m_Arguments[index].get();
}

std::unordered_set<scc::ir::Block *> scc::ir::Function::GetPredecessors(const Block *block) const
{
    std::unordered_set<Block *> predecessors;

    for (auto &entry : m_Blocks)
        if (entry->GetSuccessors().contains(const_cast<Block *>(block)))
            predecessors.insert(entry.get());

    return predecessors;
}

std::string scc::ir::Function::GenerateName() const
{
    for (size_t i = 0;; ++i)
    {
        auto name = std::to_string(i);

        auto found = false;
        for (auto &argument : m_Arguments)
            if (argument->GetName() == name)
            {
                found = true;
                break;
            }

        for (auto &block : m_Blocks)
            if (block->FindValue(name))
            {
                found = true;
                break;
            }

        for (auto &empty : m_Empties)
            if (empty->GetName() == name)
            {
                found = true;
                break;
            }

        if (!found)
            return std::move(name);
    }
}

template<typename T = scc::ir::Value>
using Allocation = std::unordered_map<
    scc::ir::AllocInstruction *,
    std::unordered_map<
        scc::ir::Block *,
        T *>>;

static void print_in_out(
    const std::string &name,
    const Allocation<> &in,
    const Allocation<> &out)
{
    std::cout << "in-out graph for '" << name << "'" << std::endl;

    std::cout << "in:" << std::endl;
    for (auto &[allocation, allocations] : in)
    {
        std::cout << '*' << allocation->GetName() << '*' << std::endl;

        for (auto &[block, value] : allocations)
        {
            std::cout << " - " << block->GetName() << " -> ";

            if (value)
                value->Print(std::cout);
            else
                std::cout << "null";

            std::cout << std::endl;
        }
    }

    std::cout << "out:" << std::endl;
    for (auto &[allocation, allocations] : out)
    {
        std::cout << '*' << allocation->GetName() << '*' << std::endl;

        for (auto &[block, value] : allocations)
        {
            std::cout << " - " << block->GetName() << " -> ";

            if (value)
                value->Print(std::cout);
            else
                std::cout << "null";

            std::cout << std::endl;
        }
    }
}

static bool recalculate(
    const std::unordered_set<scc::ir::AllocInstruction *> &promotable,
    Allocation<> &in,
    Allocation<> &out,
    Allocation<scc::ir::PhiInstruction> &phis,
    std::vector<std::unique_ptr<scc::ir::PhiInstruction>> &phi_instructions,
    scc::ir::Block *block
)
{
    bool change = false;
    for (auto *allocation : promotable)
    {
        std::unordered_map<scc::ir::Block *, scc::ir::Value *> values;
        for (auto *predecessor : block->GetPredecessors())
            values[predecessor] = out[allocation][predecessor];

        scc::ir::Value *merged{};
        bool first = true;
        bool identical = true;

        for (auto *value : values | std::views::values)
        {
            if (first)
            {
                merged = value;
                first = false;
            }
            else if (merged != value)
                identical = false;
        }

        scc::ir::Value *value;
        if (identical)
            value = merged;
        else
        {
            const scc::ir::Type *type{};

            std::vector<std::pair<scc::ir::Block *, scc::ir::Value *>> nodes;
            nodes.reserve(values.size());

            for (auto &[pre, val] : values)
            {
                nodes.emplace_back(pre, val);

                if (!val)
                    // TODO: instead mark as non-promotable
                    continue;

                const auto *val_type = val->GetType();

                if (!type)
                {
                    type = val_type;
                    continue;
                }

                // TODO: instead mark as non-promotable
                scc::Assert(type == val_type, "phi node type mismatch");
            }

            auto &phi = phis[allocation][block];

            if (!phi)
            {
                auto phi_instruction = std::make_unique<scc::ir::PhiInstruction>(
                    type,
                    block,
                    "phi-" + std::to_string(phi_instructions.size()),
                    std::move(nodes)
                );
                phi = phi_instruction.get();
                phi_instructions.push_back(std::move(phi_instruction));
            }
            else
            {
                if (nodes.size() == phi->GetNodeCount())
                    for (std::size_t i = 0; i < phi->GetNodeCount(); ++i)
                    {
                        auto &[fst1, snd1] = nodes[i];
                        auto &[fst2, snd2] = phi->GetNode(i);

                        if (fst1 != fst2 || snd1 != snd2)
                        {
                            change = true;
                            break;
                        }
                    }
                else
                    change = true;

                phi->SetNodes(std::move(nodes));
            }

            value = phi;
        }

        in[allocation][block] = value;

        for (auto *instruction : *block)
            if (const auto *store = dynamic_cast<scc::ir::StoreInstruction *>(instruction))
                if (store->GetPointer() == allocation)
                    value = store->GetValue();

        if (auto &ref = out[allocation][block]; ref != value)
        {
            ref = value;
            change = true;
        }
    }

    return change;
};

void scc::ir::Function::Optimize()
{
    std::unordered_set<AllocInstruction *> promotable;

    Allocation<> in;
    Allocation<> out;

    Allocation<PhiInstruction> phis;

    std::vector<std::unique_ptr<PhiInstruction>> phi_instructions;

    for (const auto &block : m_Blocks)
        block->NormalizeElementPointers();

    for (const auto &block : m_Blocks)
        block->FindPromotableAllocInstructions(promotable);

    std::queue<Block *> worklist;
    std::unordered_set<Block *> queued;

    for (const auto &block : m_Blocks)
    {
        worklist.push(block.get());
        queued.insert(block.get());
    }

    for (; !worklist.empty(); worklist.pop())
    {
        auto *block = worklist.front();
        queued.erase(block);

        if (recalculate(
            promotable,
            in,
            out,
            phis,
            phi_instructions,
            block))
        {
            for (auto *successor : block->GetSuccessors())
                if (queued.insert(successor).second)
                    worklist.push(successor);
        }
    }

    // print_in_out(m_Name, in, out);
    (void) print_in_out;

    for (auto &phi_instruction : phi_instructions | std::views::reverse)
    {
        auto *block = phi_instruction->GetBlock();
        phi_instruction->SetName(block->GenerateValueName());
        block->InsertBegin(std::move(phi_instruction));
    }
    phi_instructions.clear();

    std::vector<Instruction *> erase;
    for (auto *allocation : promotable)
        for (const auto &block : m_Blocks)
        {
            auto *value = in[allocation][block.get()];

            for (auto *instruction : *block)
            {
                if (auto *store = dynamic_cast<StoreInstruction *>(instruction))
                {
                    if (store->GetPointer() == allocation)
                    {
                        value = store->GetValue();
                        erase.push_back(store);
                    }
                }
                else if (auto *load = dynamic_cast<LoadInstruction *>(instruction))
                {
                    if (load->GetPointer() == allocation)
                    {
                        if (load->IsUsed())
                        {
                            // TODO: replace null value with actual uninitialized value
                            // Assert(value, "uninitialized load");
                            load->ReplaceWith(value);
                        }

                        erase.push_back(load);
                    }
                }
            }
        }

    for (auto *instruction : erase)
        instruction->GetBlock()->Erase(instruction);
    erase.clear();

    while (true)
    {
        erase.clear();

        for (const auto &block : m_Blocks)
            for (auto *instruction : *block)
                if (auto *phi = dynamic_cast<PhiInstruction *>(instruction))
                    if (auto *value = phi->GetTrivialValue())
                    {
                        phi->ReplaceWith(value);
                        erase.push_back(phi);
                    }

        if (erase.empty())
            break;

        for (auto *instruction : erase)
            instruction->GetBlock()->Erase(instruction);
    }

    for (auto *allocation : promotable)
    {
        if (allocation->IsUsed())
            continue;
        allocation->GetBlock()->Erase(allocation);
    }
}
