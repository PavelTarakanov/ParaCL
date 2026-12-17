
#include "leaf_nodes.hpp"
#include "codegen_context.hpp"

#include <llvm/IR/Constants.h>
#include <llvm/IR/Type.h>

namespace paracl {

llvm::Value* NumberNode::generate_ir(CodegenContext& ctx) const {
    llvm::LLVMContext& llvm_context = ctx.get_context();

    llvm::IntegerType* int_type =
        llvm::Type::getInt32Ty(llvm_context);

    return llvm::ConstantInt::get(
        int_type,
        value_,
        true
    );
}

} // namespace paracl
