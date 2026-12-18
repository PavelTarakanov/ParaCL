#ifndef PARACL_OPERATOR_NODES_HPP
#define PARACL_OPERATOR_NODES_HPP

#include "node.hpp"
#include "codegen_context.hpp"
#include <llvm/IR/Type.h>
#include <llvm/IR/Instructions.h>
#include <iostream>
#include <llvm/IR/Value.h>
#include <utility>

namespace paracl {

enum class BinaryOpType {
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Equal,
    NotEqual,
    Less,
    Greater,
    LessEq,
    GreaterEq
};

class BinaryOpNode final : public Node {
private:
    BinaryOpType op_;
    NodePtr left_;
    NodePtr right_;

public:
    BinaryOpNode(BinaryOpType op, NodePtr left, NodePtr right)
        : op_(op), left_(std::move(left)), right_(std::move(right)) {}

	llvm::Value* generate_ir(CodegenContext& ctx) const override{
		llvm::Value* left = left_->generate_ir(ctx);
		llvm::Value* right = right_->generate_ir(ctx);

		llvm::IRBuilder<>& builder = ctx.get_builder();

		switch (op_){
			case BinaryOpType::Add:
				return builder.CreateAdd(left, right, "add");

			case BinaryOpType::Sub:
				return builder.CreateSub(left, right, "sub");

			case BinaryOpType::Mul:
				return builder.CreateMul(left, right, "mul");

			case BinaryOpType::Div:
				return builder.CreateSDiv(left, right, "div");

			case BinaryOpType::Mod:
				return builder.CreateSRem(left, right, "mod");

			case BinaryOpType::Equal:
				return builder.CreateZExt(
					builder.CreateICmpEQ(left, right, "eq"),
					llvm::Type::getInt32Ty(ctx.get_context()),
					"eq_int"
				);

			case BinaryOpType::NotEqual:
				return builder.CreateZExt(
					builder.CreateICmpNE(left, right, "ne"),
					llvm::Type::getInt32Ty(ctx.get_context()),
					"ne_int"
				);

			case BinaryOpType::Less:
				return builder.CreateZExt(
					builder.CreateICmpSLT(left, right, "lt"),
					llvm::Type::getInt32Ty(ctx.get_context()),
					"lt_int"
				);

			case BinaryOpType::Greater:
				return builder.CreateZExt(
					builder.CreateICmpSGT(left, right, "gt"),
					llvm::Type::getInt32Ty(ctx.get_context()),
					"gt_int"
				);

			case BinaryOpType::LessEq:
				return builder.CreateZExt(
					builder.CreateICmpSLE(left, right, "le"),
					llvm::Type::getInt32Ty(ctx.get_context()),
					"le_int"
				);

			case BinaryOpType::GreaterEq:
				return builder.CreateZExt(
					builder.CreateICmpSGE(left, right, "ge"),
					llvm::Type::getInt32Ty(ctx.get_context()),
					"ge_int"
				);
		}

		throw std::runtime_error("Unknown binary operator");
	}

    int eval(ExecutionContext& ctx) const override {
        int l_val = left_->eval(ctx);
        int r_val = right_->eval(ctx);

        switch (op_) {
            case BinaryOpType::Add:       return l_val + r_val;
            case BinaryOpType::Sub:       return l_val - r_val;
            case BinaryOpType::Mul:       return l_val * r_val;
            case BinaryOpType::Div:
                if (r_val == 0) throw std::runtime_error("Division by zero");
                return l_val / r_val;
            case BinaryOpType::Mod:
                if (r_val == 0) throw std::runtime_error("Modulo by zero");
                return l_val % r_val;
            case BinaryOpType::Equal:     return l_val == r_val;
            case BinaryOpType::NotEqual:  return l_val != r_val;
            case BinaryOpType::Less:      return l_val < r_val;
            case BinaryOpType::Greater:   return l_val > r_val;
            case BinaryOpType::LessEq:    return l_val <= r_val;
            case BinaryOpType::GreaterEq: return l_val >= r_val;
        }
        throw std::runtime_error("Unknown binary operator");
    }

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        std::string op_str;
        switch (op_) {
            case BinaryOpType::Add: op_str = "+"; break;
            case BinaryOpType::Sub: op_str = "-"; break;
            case BinaryOpType::Mul: op_str = "*"; break;
            case BinaryOpType::Div: op_str = "/"; break;
            case BinaryOpType::Mod: op_str = "%"; break;
            case BinaryOpType::Equal: op_str = "=="; break;
            case BinaryOpType::NotEqual: op_str = "!="; break;
            case BinaryOpType::Less: op_str = "<"; break;
            case BinaryOpType::Greater: op_str = ">"; break;
            case BinaryOpType::LessEq: op_str = "<="; break;
            case BinaryOpType::GreaterEq: op_str = ">="; break;
        }
        out << "    node" << id << " [label=\"Op: " << op_str << "\", shape=circle, color=orange, style=filled];\n";
        int left_id = left_->dump_dot(out, next_id);
        int right_id = right_->dump_dot(out, next_id);
        out << "    node" << id << " -> node" << left_id << ";\n";
        out << "    node" << id << " -> node" << right_id << ";\n";
        return id;
    }
};

class AssignNode final : public Node {
private:
    std::size_t var_id_;
    NodePtr expr_;

public:
    AssignNode(std::size_t var_id, NodePtr expr)
        : var_id_(var_id), expr_(std::move(expr)) {}

    int eval(ExecutionContext& ctx) const override {
        int val = expr_->eval(ctx);
        ctx.set_variable(var_id_, val);
        return val;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override {
		llvm::Value* value = expr_->generate_ir(ctx);

		llvm::AllocaInst* address =
			ctx.get_or_create_variable(var_id_);

		return ctx.get_builder().CreateStore(value, address);
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"Assign\\n(Var ID: " << var_id_ << ")\", shape=box, color=yellow, style=filled];\n";
        int expr_id = expr_->dump_dot(out, next_id);
        out << "    node" << id << " -> node" << expr_id << ";\n";
        return id;
    }
};

class PrintNode final : public Node {
private:
    NodePtr expr_;

public:
    explicit PrintNode(NodePtr expr) : expr_(std::move(expr)) {}

    int eval(ExecutionContext& ctx) const override {
        int val = expr_->eval(ctx);
        std::cout << val << std::endl;
        return val;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override {
		llvm::IRBuilder<>& builder = ctx.get_builder();
		llvm::LLVMContext& llvm_context = ctx.get_context();
		llvm::Module& module = ctx.get_module();

		llvm::Value* value = expr_->generate_ir(ctx);

		llvm::FunctionType* printf_type =
			llvm::FunctionType::get(
				builder.getInt32Ty(),
				{llvm::PointerType::getUnqual(llvm_context)},
				true
			);

		llvm::FunctionCallee printf_function =
			module.getOrInsertFunction("printf", printf_type);

		llvm::Value* format = builder.CreateGlobalString(
			"%d\n", "print_format"
		);

		return builder.CreateCall(
			printf_function,
			{format, value},
			"print_result"
		);
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"Print\", shape=box, color=pink, style=filled];\n";
        int expr_id = expr_->dump_dot(out, next_id);
        out << "    node" << id << " -> node" << expr_id << ";\n";
        return id;
    }
};

class ReadNode final : public Node {
public:
    int eval(ExecutionContext& /*ctx*/) const override {
        int val = 0;
        if (!(std::cin >> val)) {
            throw std::runtime_error("Failed to read integer from stdin");
        }
        return val;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override {
		llvm::IRBuilder<>& builder = ctx.get_builder();
		llvm::LLVMContext& llvm_context = ctx.get_context();
		llvm::Module& module = ctx.get_module();

		llvm::FunctionType* scanf_type =
			llvm::FunctionType::get(
				builder.getInt32Ty(),
				{llvm::PointerType::getUnqual(llvm_context)},
				true
			);

		llvm::FunctionCallee scanf_function =
			module.getOrInsertFunction("scanf", scanf_type);

		llvm::Value* format = builder.CreateGlobalString(
			"%d", "read_format"
		);

		llvm::BasicBlock* current_block = builder.GetInsertBlock();

		if (current_block == nullptr) {
			throw std::runtime_error(
				"Cannot generate read: insertion block is not set"
			);
		}

		llvm::Function* function = current_block->getParent();

		llvm::BasicBlock& entry = function->getEntryBlock();

		llvm::IRBuilder<> entry_builder(&entry, entry.begin());

		llvm::AllocaInst* address = entry_builder.CreateAlloca(
			builder.getInt32Ty(),
			nullptr,
			"read_value"
		);

		builder.CreateCall(
			scanf_function,
			{format, address}
		);

		return builder.CreateLoad(
			builder.getInt32Ty(),
			address,
			"read_result"
		);
	}

	int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"Read (?)\", shape=box, color=violet, style=filled];\n";
        return id;
    }
};

} // namespace paracl

#endif // PARACL_OPERATOR_NODES_HPP
