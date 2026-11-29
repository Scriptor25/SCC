#include <scc/ir/instruction.hpp>

#include <scc/assert.hpp>

#include <ostream>

scc::ir::StoreInstruction::StoreInstruction(
    const Type *type,
    Block *block,
    Value *pointer,
    Value *value,
    const bool is_volatile)
    : Instruction(type, block),
      m_Pointer(pointer),
      m_Value(value),
      m_Volatile(is_volatile)
{
    m_Pointer->Use(this);
    m_Value->Use(this);
}

scc::ir::StoreInstruction::~StoreInstruction()
{
    DropAll();
}

void scc::ir::StoreInstruction::DropAll()
{
    if (m_Pointer)
    {
        m_Pointer->Drop(this);
        m_Pointer = {};
    }
    if (m_Value)
    {
        m_Value->Drop(this);
        m_Value = {};
    }
}

void scc::ir::StoreInstruction::Replace(Value *value, Value *with)
{
    if (m_Pointer == value)
    {
        value->Drop(this);
        if (with)
            with->Use(this);

        m_Pointer = with;
    }

    if (m_Value == value)
    {
        value->Drop(this);
        if (with)
            with->Use(this);

        m_Value = with;
    }
}

std::ostream &scc::ir::StoreInstruction::Print(std::ostream &stream) const
{
    stream << "store ";
    if (m_Volatile)
        stream << "volatile ";

    m_Pointer->PrintOperand(stream, false) << ", ";

    return m_Value->PrintOperand(stream, true);
}

std::ostream &scc::ir::StoreInstruction::PrintAssembly(std::ostream &stream, LoweringContext &context) const
{
    Error("TODO");
}

scc::ir::Value *scc::ir::StoreInstruction::GetPointer() const
{
    return m_Pointer;
}

scc::ir::Value *scc::ir::StoreInstruction::GetValue() const
{
    return m_Value;
}

bool scc::ir::StoreInstruction::IsVolatile() const
{
    return m_Volatile;
}
