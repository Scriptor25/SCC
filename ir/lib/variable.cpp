#include <scc/ir/variable.hpp>

#include <scc/assert.hpp>

scc::ir::Variable::Variable(const Type *type, std::string name, Constant *initializer)
    : Global(type, std::move(name)),
      m_Initializer(initializer)
{
}

std::ostream &scc::ir::Variable::Print(std::ostream &stream) const
{
    return m_Initializer->PrintOperand(stream << "variable @" << m_Name << " = ", true);
}

std::ostream &scc::ir::Variable::PrintAssembly(std::ostream &stream, LoweringContext &context) const
{
    Error("TODO");
}
