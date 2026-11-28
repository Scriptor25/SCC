#include <scc/ir/context.hpp>
#include <scc/ir/type.hpp>

#include <scc/platform.hpp>

scc::ir::PointerType::PointerType(Context &context)
    : Type(context, Kind::Pointer)
{
}

bool scc::ir::PointerType::Compare(Type *type) const
{
    return type->GetKind() == Kind::Pointer;
}

size_t scc::ir::PointerType::GetSize() const
{
    return m_Context.GetPlatform().ABI.DataLayout.PointerSize;
}

size_t scc::ir::PointerType::GetAlign() const
{
    return m_Context.GetPlatform().ABI.DataLayout.PointerAlign;
}

bool scc::ir::PointerType::IsElement() const
{
    return true;
}

std::ostream &scc::ir::PointerType::Print(std::ostream &stream) const
{
    return stream << "ptr";
}
