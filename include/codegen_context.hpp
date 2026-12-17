
#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>

namespace paracl {

class CodegenContext {
public:
    explicit CodegenContext(const std::string& module_name);

    llvm::LLVMContext& get_context();
    llvm::Module& get_module();
	const llvm::Module& get_module() const;
    llvm::IRBuilder<>& get_builder();

    void add_variable(std::size_t id, llvm::AllocaInst* address);
    llvm::AllocaInst* get_variable(std::size_t id) const;
	llvm::AllocaInst* get_or_create_variable(std::size_t id);

private:
    llvm::LLVMContext context_;
    llvm::Module module_;
    llvm::IRBuilder<> builder_;

    std::unordered_map<std::size_t, llvm::AllocaInst*> variables_;
};

} // namespace paracl
