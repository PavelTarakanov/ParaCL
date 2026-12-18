
#include <gtest/gtest.h>

#include "codegen_context.hpp"
#include "control_nodes.hpp"
#include "leaf_nodes.hpp"
#include "operator_nodes.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <string>

namespace {

class LLVMBackendTest : public ::testing::Test {
protected:
    paracl::CodegenContext context{"LLVMBackendTest"};
    llvm::Function* function = nullptr;

    void SetUp() override {
        auto* function_type = llvm::FunctionType::get(
            llvm::Type::getInt32Ty(context.get_context()),
            false
        );

        function = llvm::Function::Create(
            function_type,
            llvm::Function::ExternalLinkage,
            "test_function",
            context.get_module()
        );

        auto* entry = llvm::BasicBlock::Create(
            context.get_context(),
            "entry",
            function
        );

        context.get_builder().SetInsertPoint(entry);
    }

    void FinishFunction() {
        auto* block = context.get_builder().GetInsertBlock();
        ASSERT_NE(block, nullptr);

        if (block->empty() || !block->back().isTerminator()) {
            context.get_builder().CreateRet(
                llvm::ConstantInt::get(
                    llvm::Type::getInt32Ty(context.get_context()),
                    0
                )
            );
        }
    }

    void ExpectValidModule() {
        FinishFunction();

        std::string diagnostics;
        llvm::raw_string_ostream stream(diagnostics);

        const bool invalid = llvm::verifyModule(
            context.get_module(),
            &stream
        );

        stream.flush();

        EXPECT_FALSE(invalid) << diagnostics;
    }
};

TEST_F(LLVMBackendTest, NumberNodeProducesI32Constant) {
    paracl::NumberNode number(123);

    llvm::Value* value = number.generate_ir(context);

    auto* constant = llvm::dyn_cast<llvm::ConstantInt>(value);
    ASSERT_NE(constant, nullptr);

    EXPECT_EQ(constant->getSExtValue(), 123);
    EXPECT_TRUE(constant->getType()->isIntegerTy(32));

    ExpectValidModule();
}

TEST_F(LLVMBackendTest, AssignmentAndVariableReadUseEntryAlloca) {
    paracl::AssignNode assignment(
        7,
        std::make_unique<paracl::NumberNode>(42)
    );

    assignment.generate_ir(context);

    paracl::VariableNode variable(7);
    llvm::Value* loaded = variable.generate_ir(context);

    EXPECT_TRUE(llvm::isa<llvm::LoadInst>(loaded));

    llvm::AllocaInst* address = context.get_variable(7);

    EXPECT_EQ(address->getParent(), &function->getEntryBlock());
    EXPECT_TRUE(address->getAllocatedType()->isIntegerTy(32));

    ExpectValidModule();
}

TEST_F(LLVMBackendTest, BinaryArithmeticAndComparisonsGenerateValidIR) {
    const auto make_binary = [](paracl::BinaryOpType op, int lhs, int rhs) {
        return std::make_unique<paracl::BinaryOpNode>(
            op,
            std::make_unique<paracl::NumberNode>(lhs),
            std::make_unique<paracl::NumberNode>(rhs)
        );
    };

    const paracl::BinaryOpType operations[] = {
        paracl::BinaryOpType::Add,
        paracl::BinaryOpType::Sub,
        paracl::BinaryOpType::Mul,
        paracl::BinaryOpType::Div,
        paracl::BinaryOpType::Mod,
        paracl::BinaryOpType::Equal,
        paracl::BinaryOpType::NotEqual,
        paracl::BinaryOpType::Less,
        paracl::BinaryOpType::Greater,
        paracl::BinaryOpType::LessEq,
        paracl::BinaryOpType::GreaterEq
    };

    for (const auto op : operations) {
        auto expression = make_binary(op, 17, 5);

        llvm::Value* result = expression->generate_ir(context);

        ASSERT_NE(result, nullptr);
        EXPECT_TRUE(result->getType()->isIntegerTy(32));
    }

    ExpectValidModule();
}

TEST_F(LLVMBackendTest, PrintAndReadDeclareCFunctionsAndGenerateValidIR) {
    paracl::PrintNode print(
        std::make_unique<paracl::NumberNode>(314)
    );

    print.generate_ir(context);

    paracl::ReadNode read;

    llvm::Value* read_value = read.generate_ir(context);

    ASSERT_NE(read_value, nullptr);
    EXPECT_TRUE(read_value->getType()->isIntegerTy(32));

    EXPECT_NE(context.get_module().getFunction("printf"), nullptr);
    EXPECT_NE(context.get_module().getFunction("scanf"), nullptr);

    ExpectValidModule();
}

TEST_F(LLVMBackendTest, IfElseAndWhileIncludingNestedControlFlowVerify) {
    auto condition = std::make_unique<paracl::NumberNode>(1);

    auto then_block = std::make_unique<paracl::BlockNode>();

    then_block->add_statement(
        std::make_unique<paracl::AssignNode>(
            0,
            std::make_unique<paracl::NumberNode>(10)
        )
    );

    auto else_block = std::make_unique<paracl::BlockNode>();

    else_block->add_statement(
        std::make_unique<paracl::AssignNode>(
            0,
            std::make_unique<paracl::NumberNode>(20)
        )
    );

    auto nested_if = std::make_unique<paracl::IfNode>(
        std::make_unique<paracl::NumberNode>(0),
        std::make_unique<paracl::AssignNode>(
            1,
            std::make_unique<paracl::NumberNode>(1)
        ),
        std::make_unique<paracl::AssignNode>(
            1,
            std::make_unique<paracl::NumberNode>(2)
        )
    );

    auto loop_body = std::make_unique<paracl::BlockNode>();
    loop_body->add_statement(std::move(nested_if));

    paracl::IfNode if_node(
        std::move(condition),
        std::move(then_block),
        std::move(else_block)
    );

    if_node.generate_ir(context);

    paracl::WhileNode while_node(
        std::make_unique<paracl::NumberNode>(0),
        std::move(loop_body)
    );

    while_node.generate_ir(context);

    ExpectValidModule();
}

TEST_F(LLVMBackendTest, IfWithoutElseAndLoopBodyWithNestedLoopVerify) {
    auto inner_loop = std::make_unique<paracl::WhileNode>(
        std::make_unique<paracl::NumberNode>(0),
        std::make_unique<paracl::AssignNode>(
            2,
            std::make_unique<paracl::NumberNode>(9)
        )
    );

    auto body = std::make_unique<paracl::BlockNode>();
    body->add_statement(std::move(inner_loop));

    paracl::IfNode if_node(
        std::make_unique<paracl::NumberNode>(0),
        std::make_unique<paracl::AssignNode>(
            3,
            std::make_unique<paracl::NumberNode>(4)
        )
    );

    if_node.generate_ir(context);

    paracl::WhileNode while_node(
        std::make_unique<paracl::NumberNode>(0),
        std::move(body)
    );

    while_node.generate_ir(context);

    ExpectValidModule();
}

} // namespace
