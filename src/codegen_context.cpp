#include "../include/codegen_context.hpp"

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Metadata.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/BasicBlock.h>
#include <stdexcept>
#include <string>

namespace paracl{

CodegenContext::CodegenContext(const std::string& module_name)
	: context_(),
      module_(module_name, context_),
	  builder_(context_) {}

llvm::LLVMContext& CodegenContext::get_context() {
	return context_;
}

const llvm::Module& CodegenContext::get_module() const {
    return module_;
}

llvm::Module& CodegenContext::get_module(){
	return module_;
}

llvm::IRBuilder<>& CodegenContext::get_builder(){
	return builder_;
}

void CodegenContext::add_variable(
	std::size_t id,
	llvm::AllocaInst* address
) {
	if (address == nullptr)
		throw std::invalid_argument(
			"Cannot add the variable(nullptr)"
		);

	auto [it, inserted] = variables_.emplace(id, address);

	if (!inserted){
		throw std::runtime_error(
			"Variable with this ID already exists"
        );
    }
}

llvm::AllocaInst* CodegenContext::get_variable(std::size_t id) const {
	auto it = variables_.find(id);

	if (it == variables_.end()) {
		throw std::runtime_error(
			"Variable with ID " + std::to_string(id) + " not found"
		);
	}

	return it->second;
}

llvm::AllocaInst* CodegenContext::get_or_create_variable(std::size_t id){
	auto it = variables_.find(id);

	if (it == variables_.end())
		return it->second;

	llvm::BasicBlock* current_block = builder_.GetInsertBlock();

	if (current_block == nullptr){
		throw std::runtime_error(
			"Cannot create variable: insertion block is not set"
		);
	}

	llvm::Function* function = current_block->getParent();

	if (function == nullptr || function->empty()) {
        throw std::runtime_error(
            "Cannot create variable: current function is invalid"
        );
    }

    llvm::BasicBlock& entry = function->getEntryBlock();

    llvm::IRBuilder<> entry_builder(&entry, entry.begin());

    llvm::AllocaInst* address = entry_builder.CreateAlloca(
        llvm::Type::getInt32Ty(context_),
        nullptr,
        "var" + std::to_string(id)
    );

    add_variable(id, address);

    return address;
}
}
