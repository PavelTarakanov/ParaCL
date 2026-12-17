#include "../include/code_generator.hpp"

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Type.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>

#include <stdexcept>
#include <system_error>
#include <string>

namespace paracl {

CodeGenerator::CodeGenerator()
    : context("ParaCL") {}

void CodeGenerator::create_main_function() {
    llvm::LLVMContext& llvm_context = context.get_context();
    llvm::Module& module = context.get_module();

    llvm::FunctionType* function_type =
        llvm::FunctionType::get(
            llvm::Type::getInt32Ty(llvm_context),
            false
        );

    llvm::Function* main_function =
        llvm::Function::Create(
            function_type,
            llvm::Function::ExternalLinkage,
            "main",
            module
        );

    llvm::BasicBlock* entry =
        llvm::BasicBlock::Create(
            llvm_context,
            "entry",
            main_function
        );

    context.get_builder().SetInsertPoint(entry);
}

void CodeGenerator::finish_main_function() {
    llvm::LLVMContext& llvm_context = context.get_context();

    llvm::BasicBlock* current_block =
        context.get_builder().GetInsertBlock();

    if (current_block == nullptr) {
        throw std::runtime_error(
            "Cannot finish main function: insertion block is not set"
        );
    }

    context.get_builder().CreateRet(
        llvm::ConstantInt::get(
            llvm::Type::getInt32Ty(llvm_context),
            0
        )
    );
}

void CodeGenerator::generate(const Node& root) {
    create_main_function();

    root.generate_ir(context);

    finish_main_function();
}

void CodeGenerator::save_ir(const std::string& filename) const {
    std::error_code error;

    llvm::raw_fd_ostream output(
        filename,
        error,
        llvm::sys::fs::OF_None
    );

    if (error) {
        throw std::runtime_error(
            "Cannot open output file: " + filename +
            ". Error: " + error.message()
        );
    }

    context.get_module().print(output, nullptr);

    if (output.has_error()) {
        throw std::runtime_error(
            "Error while writing LLVM IR to file: " + filename
        );
    }
}

} // namespace paracl
