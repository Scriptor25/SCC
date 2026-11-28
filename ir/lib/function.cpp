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
