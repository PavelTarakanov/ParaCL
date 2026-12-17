#pragma once

#include <string>

#include "node.hpp"
#include "codegen_context.hpp"

namespace paracl{

class CodeGenerator{
public:
	CodeGenerator();

	void generate(const Node& root);

	void save_ir(const std::string& filename) const;

private:

	CodegenContext context;

	void create_main_function();

	void finish_main_function();
};

}
