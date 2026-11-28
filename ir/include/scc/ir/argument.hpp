#pragma once

#include <scc/ir/ir.hpp>
#include <scc/ir/value.hpp>

#include <iosfwd>
#include <string>

namespace scc::ir
{
    class Argument : public Value
    {
    public:
        explicit Argument(const Type *type);
        explicit Argument(const Type *type, std::string name);

        std::ostream &Print(std::ostream &stream) const override;
        std::ostream &PrintOperand(std::ostream &stream, bool print_type) const override;

        std::ostream &PrintAssembly(std::ostream &stream, LoweringContext &context) const override;
        std::ostream &PrintOperandAssembly(std::ostream &stream, LoweringContext &context, bool address) const override;

        void SetName(std::string name);
        [[nodiscard]] const std::string &GetName() const;

    private:
        std::string m_Name;
    };
}
