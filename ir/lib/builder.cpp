#include <scc/ir/block.hpp>
#include <scc/ir/builder.hpp>
#include <scc/ir/context.hpp>
#include <scc/ir/function.hpp>
#include <scc/ir/instruction.hpp>
#include <scc/ir/module.hpp>
#include <scc/ir/type.hpp>
#include <scc/ir/value.hpp>

#include <scc/assert.hpp>

#include <ranges>
#include <strings.h>

static void assert_type_match(const scc::ir::Type *a, const scc::ir::Type *b)
{
    scc::Assert(a == b, "type mismatch: {} != {}", a, b);
}

scc::ir::Builder::Builder(Context &context)
    : m_Context(context),
      m_InsertBlock(),
      m_InsertPoint()
{
}

scc::ir::Context &scc::ir::Builder::GetContext() const
{
    return m_Context;
}

scc::ir::Variable *scc::ir::Builder::CreateString(
    Module &module,
    const std::string_view value,
    std::string name) const
{
    std::string buffer;
    buffer += value;
    buffer += static_cast<char>(0);

    auto *initializer = m_Context.GetArray(buffer);
    const auto *type = initializer->GetType();

    if (name.empty())
        name = module.GenerateSymbolName();

    return module.CreateVariable(type, std::move(name), initializer);
}

scc::ir::Block *scc::ir::Builder::CreateBlock(Function *function, const std::string &name) const
{
    Assert(function, "function must not be null");
    Assert(!name.empty(), "name must not be empty");

    auto substitute = name;
    auto index = 0;

    while (function->FindBlock(substitute))
        substitute = name + std::to_string(++index);

    return function->CreateBlock(std::move(substitute));
}

scc::ir::Block *scc::ir::Builder::GetOrCreateBlock(Function *function, std::string name) const
{
    Assert(function, "function must not be null");
    Assert(!name.empty(), "name must not be empty");

    if (auto *block = function->FindBlock(name))
        return block;

    return function->CreateBlock(std::move(name));
}

void scc::ir::Builder::SetInsertBlock(Block *block)
{
    Assert(block, "block must not be null");

    m_InsertBlock = block;
    m_InsertPoint = nullptr;
}

void scc::ir::Builder::SetInsertPoint(Instruction *instruction)
{
    Assert(instruction, "instruction must not be null");

    auto *block = instruction->GetBlock();
    Assert(block, "instruction is not inserted into any block");

    m_InsertBlock = block;
    m_InsertPoint = instruction;
}

void scc::ir::Builder::SetInsertPointAfterAllocations(Function *function)
{
    Assert(function, "function must not be null");

    auto *block = function->GetEntryBlock();

    Assert(block, "function entry block must not be null");

    m_InsertBlock = block;
    m_InsertPoint = block->GetAfterAllocations();
}

void scc::ir::Builder::ClearInsertBlock()
{
    m_InsertBlock = nullptr;
    m_InsertPoint = nullptr;
}

scc::ir::Block *scc::ir::Builder::GetInsertBlock() const
{
    return m_InsertBlock;
}

scc::ir::Instruction *scc::ir::Builder::GetInsertPoint() const
{
    return m_InsertPoint;
}

scc::ir::Function *scc::ir::Builder::GetInsertFunction() const
{
    Assert(m_InsertBlock, "insert block must not be null");

    return m_InsertBlock->GetFunction();
}

const scc::ir::Type *scc::ir::Builder::GetInsertFunctionResult() const
{
    Assert(m_InsertBlock, "insert block must not be null");

    const auto *function = m_InsertBlock->GetFunction();

    return function->GetResult();
}

scc::ir::Value *scc::ir::Builder::CreateEmpty(const Type *type, std::string name) const
{
    Assert(m_InsertBlock, "insert block must not be null");

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return m_InsertBlock->CreateEmpty(type, std::move(name));
}

scc::ir::NotNullInstruction *scc::ir::Builder::CreateNotNull(Value *value, std::string name)
{
    Assert(value, "value must not be null");

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<NotNullInstruction>(
        m_Context.GetInt1Type(),
        m_InsertBlock,
        std::move(name),
        value);
}

scc::ir::PointerDifferenceInstruction *scc::ir::Builder::CreatePointerDifference(
    const Type *type,
    const Type *element_type,
    Value *left,
    Value *right,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(element_type, "element type must not be null");
    Assert(left, "left must not be null");
    Assert(right, "right must not be null");

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<PointerDifferenceInstruction>(
        type,
        m_InsertBlock,
        std::move(name),
        element_type,
        left,
        right);
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperator(
    IOperator operator_,
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(operands.size() >= 2, "at least 2 operands are required");

    Assert(type->GetKind() == Kind::Int, "type {} is not a kind of integer", type);

    for (const auto *operand : operands)
        assert_type_match(operand->GetType(), type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<IOperatorInstruction>(
        type,
        m_InsertBlock,
        std::move(name),
        operator_,
        std::move(operands));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorADD(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::ADD, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorSUB(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::SUB, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorMUL(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::MUL, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorSDIV(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::SDIV, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorUDIV(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::UDIV, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorSREM(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::SREM, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorUREM(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::UREM, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorAND(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::AND, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorOR(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::OR, type, std::move(operands), std::move(name));
}

scc::ir::IOperatorInstruction *scc::ir::Builder::CreateIOperatorXOR(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateIOperator(IOperator::XOR, type, std::move(operands), std::move(name));
}

scc::ir::FOperatorInstruction *scc::ir::Builder::CreateFOperator(
    FOperator operator_,
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(operands.size() >= 2, "at least 2 operands are required");

    Assert(type->GetKind() == Kind::Float, "type {} is not a kind of floating point", type);

    for (const auto *operand : operands)
        assert_type_match(operand->GetType(), type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<FOperatorInstruction>(
        type,
        m_InsertBlock,
        std::move(name),
        operator_,
        std::move(operands));
}

scc::ir::FOperatorInstruction *scc::ir::Builder::CreateFOperatorADD(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateFOperator(FOperator::ADD, type, std::move(operands), std::move(name));
}

scc::ir::FOperatorInstruction *scc::ir::Builder::CreateFOperatorSUB(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateFOperator(FOperator::SUB, type, std::move(operands), std::move(name));
}

scc::ir::FOperatorInstruction *scc::ir::Builder::CreateFOperatorMUL(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateFOperator(FOperator::MUL, type, std::move(operands), std::move(name));
}

scc::ir::FOperatorInstruction *scc::ir::Builder::CreateFOperatorDIV(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateFOperator(FOperator::DIV, type, std::move(operands), std::move(name));
}

scc::ir::FOperatorInstruction *scc::ir::Builder::CreateFOperatorREM(
    const Type *type,
    std::vector<Value *> operands,
    std::string name)
{
    return CreateFOperator(FOperator::REM, type, std::move(operands), std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompare(
    ICompare comparator,
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(lhs, "lhs must not be null");
    Assert(rhs, "rhs must not be null");

    Assert(type->GetKind() == Kind::Int, "type {} is not a kind of integer", type);

    assert_type_match(lhs->GetType(), type);
    assert_type_match(rhs->GetType(), type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<ICompareInstruction>(
        m_Context.GetInt1Type(),
        m_InsertBlock,
        std::move(name),
        comparator,
        lhs,
        rhs);
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareSLT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::SLT, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareULT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::ULT, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareSGT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::SGT, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareUGT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::UGT, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareSLE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::SLE, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareULE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::ULE, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareSGE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::SGE, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareUGE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::UGE, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareEQU(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::EQU, type, lhs, rhs, std::move(name));
}

scc::ir::ICompareInstruction *scc::ir::Builder::CreateICompareNEQ(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateICompare(ICompare::NEQ, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompare(
    FCompare comparator,
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(lhs, "lhs must not be null");
    Assert(rhs, "rhs must not be null");

    Assert(type->GetKind() == Kind::Float, "type {} is not a kind of floating point", type);

    assert_type_match(lhs->GetType(), type);
    assert_type_match(rhs->GetType(), type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<FCompareInstruction>(
        m_Context.GetInt1Type(),
        m_InsertBlock,
        std::move(name),
        comparator,
        lhs,
        rhs);
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareOLT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::OLT, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareULT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::ULT, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareOGT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::OGT, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareUGT(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::UGT, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareOLE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::OLE, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareULE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::ULE, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareOGE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::OGE, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareUGE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::UGE, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareOEQ(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::OEQ, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareUEQ(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::UEQ, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareONE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::ONE, type, lhs, rhs, std::move(name));
}

scc::ir::FCompareInstruction *scc::ir::Builder::CreateFCompareUNE(
    const Type *type,
    Value *lhs,
    Value *rhs,
    std::string name)
{
    return CreateFCompare(FCompare::UNE, type, lhs, rhs, std::move(name));
}

scc::ir::DirectBranchInstruction *scc::ir::Builder::CreateBranch(Block *destination)
{
    Assert(destination, "destination must not be null");

    return Create<DirectBranchInstruction>(
        m_Context.GetVoidType(),
        m_InsertBlock,
        destination);
}

scc::ir::BranchInstruction *scc::ir::Builder::CreateBranch(
    Value *condition,
    Block *then,
    Block *else_)
{
    Assert(condition, "condition must not be null");
    Assert(then, "then must not be null");
    Assert(else_, "else must not be null");

    assert_type_match(condition->GetType(), m_Context.GetInt1Type());

    return Create<BranchInstruction>(
        m_Context.GetVoidType(),
        m_InsertBlock,
        condition,
        then,
        else_);
}

scc::ir::ReturnInstruction *scc::ir::Builder::CreateReturn()
{
    return Create<ReturnInstruction>(m_Context.GetVoidType(), m_InsertBlock);
}

scc::ir::ReturnInstruction *scc::ir::Builder::CreateReturn(Value *value)
{
    Assert(value, "value must not be null");

    assert_type_match(value->GetType(), GetInsertFunctionResult());

    return Create<ReturnInstruction>(m_Context.GetVoidType(), m_InsertBlock, value);
}

scc::ir::PhiInstruction *scc::ir::Builder::CreatePhi(
    const Type *type,
    std::vector<std::pair<Block *, Value *>> nodes,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(!nodes.empty(), "nodes must not be empty");

    for (const auto *value : nodes | std::views::values)
        assert_type_match(value->GetType(), type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<PhiInstruction>(
        type,
        m_InsertBlock,
        std::move(name),
        std::move(nodes));
}

scc::ir::AllocInstruction *scc::ir::Builder::CreateAlloc(const Type *element_type, uint64_t count, std::string name)
{
    Assert(element_type, "element type must not be null");
    Assert(count, "count must not be 0");

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<AllocInstruction>(
        m_Context.GetPointerType(),
        m_InsertBlock,
        std::move(name),
        element_type,
        count);
}

scc::ir::LoadInstruction *scc::ir::Builder::CreateLoad(
    const Type *type,
    Value *pointer,
    bool is_volatile,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(pointer, "pointer must not be null");

    auto *pointer_type = pointer->GetType();
    Assert(pointer_type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", pointer_type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<LoadInstruction>(
        type,
        m_InsertBlock,
        std::move(name),
        pointer,
        is_volatile);
}

scc::ir::StoreInstruction *scc::ir::Builder::CreateStore(Value *pointer, Value *element, bool is_volatile)
{
    Assert(pointer, "pointer must not be null");
    Assert(element, "element must not be null");

    auto *pointer_type = pointer->GetType();
    Assert(pointer_type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", pointer_type);

    return Create<StoreInstruction>(
        m_Context.GetVoidType(),
        m_InsertBlock,
        pointer,
        element,
        is_volatile);
}

scc::ir::ElementPointerInstruction *scc::ir::Builder::CreateElementPointer(
    const Type *element_type,
    Value *pointer,
    std::vector<Value *> indices,
    std::string name)
{
    Assert(element_type, "element type must not be null");
    Assert(pointer, "pointer must not be null");
    Assert(!indices.empty(), "indices must not be empty");

    auto *pointer_type = pointer->GetType();
    Assert(pointer_type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", pointer_type);

    const auto *type = element_type;

    // first index only moves pointer over elements
    for (std::size_t i = 1; i < indices.size(); ++i)
    {
        Assert(type->GetElementCount(), "type {} does not have any elements to index into", type);

        auto *index = indices[i];

        auto *index_type = index->GetType();
        Assert(index_type->GetKind() == Kind::Int, "type {} is not a kind of int", index_type);

        if (type->GetKind() == Kind::Struct)
        {
            const auto *constant_index = dynamic_cast<ConstantInt *>(index);

            Assert(constant_index, "index must be constant");

            const auto index_value = constant_index->GetValue();

            type = type->GetElement(index_value);
        }
        else
        {
            type = type->GetElement();
        }
    }

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<ElementPointerInstruction>(
        m_Context.GetPointerType(),
        m_InsertBlock,
        std::move(name),
        element_type,
        pointer,
        std::move(indices));
}

scc::ir::ElementPointerInstruction *scc::ir::Builder::CreateConstantElementPointer(
    const Type *element_type,
    Value *pointer,
    const std::vector<int64_t> &indices,
    std::string name)
{
    Assert(element_type, "element type must not be null");
    Assert(pointer, "pointer must not be null");
    Assert(!indices.empty(), "indices must not be empty");

    auto *pointer_type = pointer->GetType();
    Assert(pointer_type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", pointer_type);

    std::vector<Value *> values(indices.size());

    const auto *type = element_type;

    // first index only moves pointer over elements
    for (size_t i = 1; i < indices.size(); ++i)
    {
        const auto index = indices[i];

        type = type->GetElement(index);

        values[i] = m_Context.GetPtrSize(index);
    }

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<ElementPointerInstruction>(
        m_Context.GetPointerType(),
        m_InsertBlock,
        std::move(name),
        element_type,
        pointer,
        std::move(values));
}

scc::ir::CallInstruction *scc::ir::Builder::CreateCall(
    const FunctionType *function_type,
    Value *callee,
    std::vector<Value *> arguments,
    std::string name)
{
    Assert(function_type, "function type must not be null");
    Assert(callee, "callee must not be null");
    Assert(!arguments.empty(), "arguments must not be empty");

    auto *callee_type = callee->GetType();
    Assert(callee_type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", callee_type);

    const auto count = function_type->GetArgumentCount();

    Assert(count <= arguments.size(), "not enough arguments");
    Assert(function_type->IsVariadic() || count == arguments.size(), "too many arguments");

    for (size_t i = 0; i < count; ++i)
        assert_type_match(arguments[i]->GetType(), function_type->GetArgument(i));

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<CallInstruction>(
        function_type->GetResult(),
        m_InsertBlock,
        std::move(name),
        function_type,
        callee,
        std::move(arguments));
}

scc::ir::CastInstruction *scc::ir::Builder::CreateCast(
    const Type *type,
    Value *value,
    std::string name)
{
    Assert(type, "type must not be null");
    Assert(value, "value must not be null");

    Assert(type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", type);

    auto *value_type = value->GetType();

    Assert(value_type->GetKind() == Kind::Pointer, "type {} is not a kind of pointer", value_type);

    if (name.empty())
        name = m_InsertBlock->GenerateValueName();

    return Create<CastInstruction>(
        type,
        m_InsertBlock,
        std::move(name),
        value);
}
