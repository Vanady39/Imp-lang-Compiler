#include "runners/runner.h"

#include "codegen/generator.h"
#include "runners/ast_printers/ast_printer.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "semantic/checker/checker.h"
#include "semantic/optimizer/optimizer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

using namespace std;

// Печать потока токенов после лексического анализатора.
static void printTokens(const vector<Token>& tokens) {
    for (const Token& token : tokens) {
        cout << tokenName(token.code);
        if (token.code == tokenIdentifier) {
            cout << " '" << token.ID << "'";
        } else if (token.code == tokenIntegerLiteral) {
            cout << " " << token.intValue;
        } else if (token.code == tokenRealLiteral) {
            cout << " " << token.realValue;
        }
        cout << " @" << token.span.lineNum << ':' << token.span.posBegin << '\n';
    }
}

int runSourceFile(const string& path, const string& output, OutputKind kind, Stage stage) {
    ifstream input(path);
    if (!input.is_open()) {
        cout << "Cannot open file" << endl;
        return 1;
    }

    string source = "";
    string line;

    while (getline(input, line)) {
        source += line;
        source += '\n';
    }

    unique_ptr<ILexer> lexer = makeLexer(source);
    vector<Token> tokens = lexer->GetBuffer(path);

    if (stage == Stage::Lexer) {
        printTokens(tokens);
        for (const string& error : lexer->GetErrors()) {
            cout << error << endl;
        }
        return lexer->GetErrors().empty() ? 0 : 1;
    }

    unique_ptr<IParser> parser = makeParser(tokens);
    unique_ptr<Program> program = parser->parseProgram();

    const vector<string>& lexerErrors = lexer->GetErrors();
    const vector<string>& parserErrors = parser->GetErrors();

    for (size_t i = 0; i < lexerErrors.size(); i++) {
        cout << lexerErrors[i] << endl;
    }
    for (size_t i = 0; i < parserErrors.size(); i++) {
        cout << parserErrors[i] << endl;
    }

    if (lexerErrors.size() > 0 || parserErrors.size() > 0) {
        return 1;
    }

    if (stage == Stage::Parser) {
        printProgram(program.get());
        return 0;
    }

    unique_ptr<IChecker> checker = makeChecker();
    checker->check(*program);
    const vector<string>& semanticErrors = checker->get_errors();
    for (size_t i = 0; i < semanticErrors.size(); i++) {
        cout << semanticErrors[i] << endl;
    }

    if (!semanticErrors.empty()) {
        return 1;
    }

    unique_ptr<IOptimizer> optimizer = makeOptimizer();
    optimizer->optimize(*program);

    if (stage == Stage::Semantic) {
        printProgram(program.get());
        return 0;
    }

    if (kind == OutputKind::Ast) {
        printProgram(program.get());
        return 0;
    }

    try {
        error_code filesystemError;
        if (filesystem::equivalent(path, output, filesystemError)) {
            cerr << "Output path would overwrite the source file\n";
            return 1;
        }
        const auto ir = generateLlvmIr(*program);
        const auto bitcode = makeLlvmBitcode(ir);
        string_view contents = bitcode;
        const char* format = "LLVM bitcode";
        if (kind == OutputKind::LlvmIr) {
            contents = ir;
            format = "LLVM IR";
        }
        ofstream target(output, ios::binary);
        target.write(contents.data(), static_cast<streamsize>(contents.size()));
        target.close();
        if (!target) {
            cerr << "Cannot write output file: " << output << '\n';
            return 1;
        }
        cout << "Wrote " << format << " to " << output << '\n';
        return 0;
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
