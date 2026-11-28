#include <scc/ir/context.hpp>
#include <scc/ir/global.hpp>

#include <scc/assert.hpp>

scc::ir::Global::Global(const Type *type, std::string name)
    : Constant(type->GetContext().GetPointerType()),
      m_Name(std::move(name))
{
}

std::ostream &scc::ir::Global::PrintOperand(std::ostream &stream, const bool print_type) const
{
    if (print_type)
        m_Type->Print(stream) << ' ';

    return stream << '@' << m_Name;
}

std::ostream &scc::ir::Global::PrintOperandAssembly(
    std::ostream &stream,
    LoweringContext &context,
    const bool address) const
{
    if (address)
        return stream << '$' << m_Name;

    return stream << m_Name;
}

bool scc::ir::Global::Compare(Constant *value) const
{
    if (const auto *global_value = dynamic_cast<Global *>(value))
        return m_Name == global_value->m_Name;

    return false;
}

void scc::ir::Global::SetName(std::string name)
{
    m_Name = std::move(name);
}

const std::string &scc::ir::Global::GetName() const
{
    return m_Name;
}
