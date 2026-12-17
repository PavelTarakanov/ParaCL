#ifndef PARACL_LEAF_NODES_HPP
#define PARACL_LEAF_NODES_HPP

#include "node.hpp"

#include "codegen_context.hpp"
#include <llvm/IR/Constants.h>
#include <llvm/IR/Type.h>

namespace paracl {

class NumberNode final : public Node {
private:
    int value_;

public:
    explicit NumberNode(int val) : value_(val) {}

    int eval(ExecutionContext& /*ctx*/) const override {
        return value_;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override{
		llvm::LLVMContext& llvm_context = ctx.get_context();

		llvm::IntegerType* int_type =
			llvm::Type::getInt32Ty(llvm_context);

		return llvm::ConstantInt::get(
			int_type,
			value_,
			true);
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"Number: " << value_ << "\", shape=box, color=lightblue, style=filled];\n";
        return id;
    }
};

class VariableNode final : public Node {
private:
    std::size_t var_id_;

public:
    explicit VariableNode(std::size_t var_id) : var_id_(var_id) {}

    std::size_t get_id() const { return var_id_; }

    int eval(ExecutionContext& ctx) const override {
        return ctx.get_variable(var_id_);
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override{
		llvm::AllocaInst* address = ctx.get_variable(var_id_);

		llvm::Type* int_type = llvm::Type::getInt32Ty(ctx.get_context());

		return ctx.get_builder().CreateLoad(
			int_type,
			address,
			"var"
		);
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"Var ID: " << var_id_ << "\", shape=ellipse, color=lightgreen, style=filled];\n";
        return id;
    }
};

} // namespace paracl

#endif // PARACL_LEAF_NODES_HPP
