
#include "../include/leaf_nodes.hpp"
#include "../include/codegen_context.hpp"
#include "../include/node.hpp"

#include <llvm/IR/Constants.h>
#include <llvm/IR/Instructions.h>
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

llvm::Value* VariableNode::generate_ir(CodegenContext& ctx) const {
	llvm::AllocaInst* address = ctx.get_variable(var_id_);

	llvm::Type* int_type = llvm::Type::getInt32Ty(ctx.get_context());

	return ctx.get_builder().CreateLoad(
        int_type,
        address,
        "var"
    );
}

} // namespace paracl
