#include <scc/ir/function.hpp>
#include <scc/ir/lowering.hpp>
#include <scc/ir/module.hpp>
#include <scc/ir/type.hpp>
#include <scc/ir/variable.hpp>

#include <scc/assert.hpp>

#include <ostream>
#include <ranges>

scc::ir::Module::~Module()
{
    for (auto &symbol : m_Symbols)
    {
        symbol->ReplaceWith({});
        symbol->DropAll();
        symbol.reset();
    }
}

scc::ir::Module::Module(Module &&module) noexcept
    : m_Name(std::move(module.m_Name)),
      m_Symbols(std::move(module.m_Symbols))
{
}

scc::ir::Module &scc::ir::Module::operator=(Module &&module) noexcept
{
    std::swap(m_Name, module.m_Name);
    std::swap(m_Symbols, module.m_Symbols);

    return *this;
}

void scc::ir::Module::SetName(std::string name)
{
    m_Name = std::move(name);
}

std::string scc::ir::Module::GetName()
{
    return m_Name;
}

scc::ir::Global *scc::ir::Module::GetSymbol(const std::string &name) const
{
    for (auto &symbol : m_Symbols)
        if (symbol->GetName() == name)
            return symbol.get();

    return {};
}

scc::ir::Global *scc::ir::Module::GetOrCreateSymbol(const Type *type, std::string name)
{
    if (auto *symbol = GetSymbol(name))
        return symbol;

    if (const auto *fn_type = dynamic_cast<const FunctionType *>(type))
        return CreateFunction(fn_type, std::move(name));

    return CreateVariable(type, std::move(name), {});
}

scc::ir::Variable *scc::ir::Module::CreateVariable(
    const Type *type,
    std::string name,
    Constant *initializer)
{
    for (const auto &symbol : m_Symbols)
        Assert(symbol->GetName() != name, "variable {} does already exist", name);

    auto variable = std::make_unique<Variable>(type, std::move(name), initializer);
    auto *ptr = variable.get();

    m_Symbols.push_back(std::move(variable));

    return ptr;
}

scc::ir::Function *scc::ir::Module::CreateFunction(const FunctionType *type, std::string name)
{
    for (const auto &symbol : m_Symbols)
        Assert(symbol->GetName() != name, "function {} does already exist", name);

    auto function = std::make_unique<Function>(type, std::move(name));
    auto *ptr = function.get();

    m_Symbols.push_back(std::move(function));

    return ptr;
}

std::ostream &scc::ir::Module::Print(std::ostream &stream) const
{
    for (auto &symbol : m_Symbols)
        symbol->Print(stream) << std::endl;

    return stream;
}

std::ostream &scc::ir::Module::PrintAssembly(std::ostream &stream, const Platform &platform) const
{
    LoweringContext context
    {
        .TargetPlatform = platform,
    };

    for (auto &symbol : m_Symbols)
        symbol->PrintAssembly(stream, context) << std::endl;

    return stream;
}

std::string scc::ir::Module::GenerateSymbolName() const
{
    for (size_t i = 0;; ++i)
    {
        auto name = std::to_string(i);

        bool found{};
        for (auto &symbol : m_Symbols)
            if (symbol->GetName() == name)
            {
                found = true;
                break;
            }

        if (found)
            continue;

        return name;
    }
}

void scc::ir::Module::Optimize()
{
    for (const auto &symbol : m_Symbols)
    {
        auto *function = dynamic_cast<Function *>(symbol.get());
        if (!function)
            continue;

        function->Optimize();
    }
}
