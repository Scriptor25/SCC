#pragma once

#include <scc/ir/argument.hpp>
#include <scc/ir/block.hpp>
#include <scc/ir/global.hpp>

#include <iosfwd>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace scc::ir
{
    class Function : public Global
    {
    public:
        explicit Function(const FunctionType *type, std::string name);
        ~Function() override;

        [[nodiscard]] const Type *GetResult() const;
        [[nodiscard]] bool IsVariadic() const;

        std::ostream &Print(std::ostream &stream) const override;

        std::ostream &PrintAssembly(std::ostream &stream, LoweringContext &context) const override;

        void InsertBlock(std::unique_ptr<Block> block);
        Block *CreateBlock(std::string name);

        Block *GetEntryBlock() const;
        [[nodiscard]] Block *FindBlock(const std::string &name) const;

        Value *CreateEmpty(const Type *type, std::string name);

        [[nodiscard]] Value *FindValue(const std::string &name) const;

        [[nodiscard]] unsigned GetArgumentCount() const;
        [[nodiscard]] Argument *GetArgument(unsigned index) const;

        [[nodiscard]] std::unordered_set<Block *> GetPredecessors(const Block *block) const;

        [[nodiscard]] std::string GenerateName() const;

        void Optimize();

    private:
        const Type *m_Result;
        bool m_Variadic;

        std::vector<std::unique_ptr<Argument>> m_Arguments;
        std::vector<std::unique_ptr<Block>> m_Blocks;

        std::vector<std::unique_ptr<EmptyValue>> m_Empties;
    };
}
