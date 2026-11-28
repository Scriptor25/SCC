#include <scc/ir/instruction.hpp>
#include <scc/ir/type.hpp>

#include <scc/assert.hpp>

#include <ostream>

scc::ir::LoadInstruction::LoadInstruction(
    const Type *type,
    Block *block,
    std::string name,
    Value *pointer,
    const bool is_volatile)
    : Instruction(type, block, std::move(name)),
      m_Pointer(pointer),
      m_Volatile(is_volatile)
{
    m_Pointer->Use(this);
}

scc::ir::LoadInstruction::~LoadInstruction()
{
    DropAll();
}

void scc::ir::LoadInstruction::DropAll()
{
    if (m_Pointer)
    {
        m_Pointer->Drop(this);
        m_Pointer = {};
    }
}

void scc::ir::LoadInstruction::Replace(Value *value, Value *with)
{
    if (m_Pointer == value)
    {
        value->Drop(this);
        if (with)
            with->Use(this);

        m_Pointer = with;
    }
}

bool scc::ir::LoadInstruction::CanPrint() const
{
    return IsUsed() || m_Volatile;
}

std::ostream &scc::ir::LoadInstruction::Print(std::ostream &stream) const
{
    if (IsUsed())
        stream << '%' << m_Name << " = ";
    else if (!m_Volatile)
        return stream;

    m_Type->Print(stream) << " load ";
    if (m_Volatile)
        stream << "volatile ";

    return m_Pointer->PrintOperand(stream, false);
}

std::ostream &scc::ir::LoadInstruction::PrintAssembly(std::ostream &stream, LoweringContext &context) const
{
    Error("TODO");
}

scc::ir::Value *scc::ir::LoadInstruction::GetPointer() const
{
    return m_Pointer;
}
