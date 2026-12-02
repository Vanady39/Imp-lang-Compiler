#include "runners/runner.h"

#include <filesystem>
#include <iostream>
#include <string_view>

using namespace std;

int main(int argc, char** argv) {
    string source;
    string output;
    OutputKind kind = OutputKind::Bitcode;
    Stage stage = Stage::Codegen;
    const auto usage = [] {
        cerr << "Usage: compiler <source-file> [-o <output>] [--lexer | --parser | --semantic | --codegen]\n";
        cerr << "       compiler <source-file> [-o <output>] [--emit-llvm | --dump-ast | --dump-syntax | --check-semantics]\n";
        cerr << "Default mode is codegen.\n";
        return 1;
    };
    bool stageSet = false;
    for (int i = 1; i < argc; ++i) {
        const string_view arg = argv[i];
        Stage parsedStage = stage;
        bool isStage = false;
        if (arg == "--lexer") {
            parsedStage = Stage::Lexer;
            isStage = true;
        } else if (arg == "--parser") {
            parsedStage = Stage::Parser;
            isStage = true;
        } else if (arg == "--semantic") {
            parsedStage = Stage::Semantic;
            isStage = true;
        } else if (arg == "--codegen") {
            parsedStage = Stage::Codegen;
            isStage = true;
        }
        if (isStage) {
            if (stageSet) return usage();
            stage = parsedStage;
            stageSet = true;
            continue;
        }
        if (arg == "-o" && output.empty() && i + 1 < argc) {
            output = argv[++i];
        } else if (arg == "--emit-llvm" && kind == OutputKind::Bitcode) {
            kind = OutputKind::LlvmIr;
        } else if (arg == "--dump-ast" && kind == OutputKind::Bitcode) {
            kind = OutputKind::Ast;
        } else if (arg == "--dump-syntax" && kind == OutputKind::Bitcode) {
            kind = OutputKind::Syntax;
        } else if (arg == "--check-semantics" && kind == OutputKind::Bitcode) {
            kind = OutputKind::Semantics;
        } else if (!arg.starts_with('-') && source.empty()) {
            source = arg;
        } else {
            return usage();
        }
    }
    const bool writesFile = kind == OutputKind::Bitcode || kind == OutputKind::LlvmIr;
    if (source.empty() || (!writesFile && !output.empty())) return usage();
    if (stage == Stage::Lexer) {
        return runSourceFile(source, output, OutputKind::Bitcode, stage);
    }
    if (stage == Stage::Parser || stage == Stage::Semantic) {
        return runSourceFile(source, output, OutputKind::Ast, stage);
    }
    if (output.empty() && writesFile) {
        auto path = filesystem::path(source);
        const char* extension = ".bc";
        if (kind == OutputKind::LlvmIr) {
            extension = ".ll";
        }
        output = path.replace_extension(extension).string();
    }
    return runSourceFile(source, output, kind, stage);
}
