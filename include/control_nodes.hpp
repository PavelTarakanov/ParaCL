#ifndef PARACL_CONTROL_NODES_HPP
#define PARACL_CONTROL_NODES_HPP

#include "node.hpp"
#include "codegen_context.hpp"
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <vector>
#include <utility>

namespace paracl {

class BlockNode final : public Node {
private:
    std::vector<NodePtr> stmts_;

public:
    BlockNode() = default;

    void add_statement(NodePtr stmt) {
        stmts_.push_back(std::move(stmt));
    }

    int eval(ExecutionContext& ctx) const override {
        int last_res = 0;
        for (const auto& stmt : stmts_) {
            if (stmt) {
                last_res = stmt->eval(ctx);
            }
        }
        return last_res;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override{
		llvm::Value* last_result = nullptr;

		for (const auto &stmt : stmts_){
			if (stmt){
				last_result = stmt->generate_ir(ctx);
			}
		}

		return last_result;
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"Block\", shape=box, color=lightgrey, style=filled];\n";
        for (const auto& stmt : stmts_) {
            if (stmt) {
                int stmt_id = stmt->dump_dot(out, next_id);
                out << "    node" << id << " -> node" << stmt_id << ";\n";
            }
        }
        return id;
    }
};

class IfNode final : public Node {
private:
    NodePtr cond_;
    NodePtr then_branch_;
    NodePtr else_branch_;

public:
    IfNode(NodePtr cond, NodePtr then_b, NodePtr else_b = nullptr)
        : cond_(std::move(cond)),
          then_branch_(std::move(then_b)),
          else_branch_(std::move(else_b)) {}

    int eval(ExecutionContext& ctx) const override {
        if (cond_->eval(ctx) != 0) {
            return then_branch_->eval(ctx);
        } else if (else_branch_) {
            return else_branch_->eval(ctx);
        }
        return 0;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override{
		llvm::IRBuilder<>& builder = ctx.get_builder();
		llvm::Function* function = builder.GetInsertBlock()->getParent();

		llvm::Value* condition = cond_->generate_ir(ctx);

		llvm::Value* condition_bool = builder.CreateICmpNE(
			condition, llvm::ConstantInt::get(
			llvm::Type::getInt32Ty(ctx.get_context()), 0),
        	"if_cond");

		llvm::BasicBlock* then_block = llvm::BasicBlock::Create(
			ctx.get_context(), "if_then", function);

		llvm::BasicBlock* else_block = llvm::BasicBlock::Create(
			ctx.get_context(), "if_else", function);

		llvm::BasicBlock* merge_block = llvm::BasicBlock::Create(
			ctx.get_context(), "if_merge", function);

		//jmp if
		builder.CreateCondBr(condition_bool, then_block, else_block);

		//generate then branch
		builder.SetInsertPoint(then_block);
		then_branch_->generate_ir(ctx);

		if (!builder.GetInsertBlock()->getTerminator())
			builder.CreateBr(merge_block);

		//generate else branch
		builder.SetInsertPoint(else_block);

		if (else_branch_) {
			else_branch_->generate_ir(ctx);
		}

		if (!builder.GetInsertBlock()->getTerminator()) {
			builder.CreateBr(merge_block);
		}

		builder.SetInsertPoint(merge_block);

		return nullptr;
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"If\", shape=diamond, color=coral, style=filled];\n";
        int cond_id = cond_->dump_dot(out, next_id);
        int then_id = then_branch_->dump_dot(out, next_id);
        out << "    node" << id << " -> node" << cond_id << " [label=\"cond\"];\n";
        out << "    node" << id << " -> node" << then_id << " [label=\"then\"];\n";
        if (else_branch_) {
            int else_id = else_branch_->dump_dot(out, next_id);
            out << "    node" << id << " -> node" << else_id << " [label=\"else\"];\n";
        }
        return id;
    }
};

class WhileNode final : public Node {
private:
    NodePtr cond_;
    NodePtr body_;

public:
    WhileNode(NodePtr cond, NodePtr body)
        : cond_(std::move(cond)), body_(std::move(body)) {}

    int eval(ExecutionContext& ctx) const override {
        int last_res = 0;
        while (cond_->eval(ctx) != 0) {
            last_res = body_->eval(ctx);
        }
        return last_res;
    }

	llvm::Value* generate_ir(CodegenContext& ctx) const override {
		llvm::IRBuilder<>& builder = ctx.get_builder();
    	llvm::Function* function =
        	builder.GetInsertBlock()->getParent();

		llvm::BasicBlock* condition_block = llvm::BasicBlock::Create(
			ctx.get_context(), "while_cond", function);

		llvm::BasicBlock* body_block = llvm::BasicBlock::Create(
			ctx.get_context(), "while_body", function);

		llvm::BasicBlock* after_block = llvm::BasicBlock::Create(
			ctx.get_context(), "while_after", function);

		builder.CreateBr(condition_block);

		builder.SetInsertPoint(condition_block);

		llvm::Value* condition = cond_->generate_ir(ctx);

		llvm::Value* condition_bool = builder.CreateICmpNE(
			condition,
			llvm::ConstantInt::get(
				llvm::Type::getInt32Ty(ctx.get_context()), 0
			),
			"while_cond_bool"
		);

		builder.CreateCondBr(
			condition_bool, body_block, after_block
		);

		// generate cycle body
		builder.SetInsertPoint(body_block);
		body_->generate_ir(ctx);

		// return to condition
		if (!builder.GetInsertBlock()->getTerminator()) {
			builder.CreateBr(condition_block);
		}

		builder.SetInsertPoint(after_block);

		return nullptr;
	}

    int dump_dot(std::ostream& out, int& next_id) const override {
        int id = next_id++;
        out << "    node" << id << " [label=\"While\", shape=diamond, color=gold, style=filled];\n";
        int cond_id = cond_->dump_dot(out, next_id);
        int body_id = body_->dump_dot(out, next_id);
        out << "    node" << id << " -> node" << cond_id << " [label=\"cond\"];\n";
        out << "    node" << id << " -> node" << body_id << " [label=\"body\"];\n";
        return id;
    }
};

} // namespace paracl

#endif // PARACL_CONTROL_NODES_HPP
