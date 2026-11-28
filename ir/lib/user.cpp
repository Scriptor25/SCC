#include <scc/ir/user.hpp>

scc::ir::User::User(const Type *type)
    : Value(type)
{
}

void scc::ir::User::DropAll()
{
}

void scc::ir::User::Replace(Value *value, Value *with)
{
}
