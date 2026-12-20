#include <cstring>
#include <fstream>
#include <iostream>

#include "global.hh"
#include "modules/obj.hh"
#include "parser.tab.hh"

twlm::ccpl::modules::ASTBuilder ast_builder;

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " [-o] <input_file> [output_file]" << std::endl;
        std::cerr << "  -o: Enable TAC optimization" << std::endl;
        return 1;
    }

    bool enable_tac_optimization = false;
    int input_index = 1;

    // Check for -o flag
    if (argc > 1 && strcmp(argv[1], "-o") == 0)
    {
        enable_tac_optimization = true;
        input_index = 2;
    }

    if (input_index >= argc)
    {
        std::cerr << "Error: No input file specified" << std::endl;
        std::cerr << "Usage: " << argv[0] << " [-o] <input_file> [output_file]" << std::endl;
        return 1;
    }

    FILE* input_file = fopen(argv[input_index], "r");
    if (!input_file)
    {
        std::cerr << "Error: Cannot open file " << argv[input_index] << std::endl;
        return 1;
    }

    extern FILE* yyin;
    yyin = input_file;

    ast_builder.init();

    try
    {
        yy::parser parser;
        int parse_result = parser.parse();
        fclose(input_file);

        if (parse_result != 0)
        {
            std::cerr << "Parsing failed" << std::endl;
            return parse_result;
        }

        auto program_node = ast_builder.get_program();

        std::clog << "=== AST ===" << std::endl;
        std::clog << program_node->to_string() << std::endl;
        std::clog << std::endl;

        twlm::ccpl::modules::ASTToTACGenerator ast_to_tac_generator;
        ast_to_tac_generator.generate(program_node);

    auto& tac_gen = ast_to_tac_generator.get_tac_generator();
        tac_gen.print_symbol_table();

        std::clog << "=== Original TAC ===" << std::endl;
        tac_gen.print_tac(std::clog);
        std::clog << std::endl;

        if (enable_tac_optimization)
        {
            twlm::ccpl::modules::TACOptimizer tac_optimizer(tac_gen.get_tac_first());
            tac_optimizer.optimize();
            std::clog << "=== Optimized TAC ===" << std::endl;
            tac_gen.print_tac(std::clog);
            std::clog << std::endl;
        }

        // Generate assembly code
        std::clog << "=== Assembly Code Generation ===" << std::endl;

        std::ostream* asm_output_stream;
        std::ofstream asm_ofstream;

        // Check if output file is specified (last argument)
        if (input_index + 1 < argc)
        {
            // Output to file
            asm_ofstream.open(argv[input_index + 1]);
            if (!asm_ofstream.is_open())
            {
                std::cerr << "Error: Cannot open output file " << argv[input_index + 1] << std::endl;
                return 1;
            }
            asm_output_stream = &asm_ofstream;
        }
        else
        {
            // Output to stdout
            asm_output_stream = &std::cout;
        }

        twlm::ccpl::modules::ObjGenerator obj_generator(*asm_output_stream, tac_gen);
        obj_generator.generate();

        if (asm_ofstream.is_open())
        {
            asm_ofstream.close();
            std::clog << "Assembly code written to " << argv[input_index + 1] << std::endl;
        }
        std::clog << "ccpl tasks completed successfully." << std::endl;
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        if (input_file)
            fclose(input_file);
        return 1;
    }
}
