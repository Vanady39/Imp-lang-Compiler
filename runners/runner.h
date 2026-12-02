#ifndef RUNNER_H
#define RUNNER_H

#include <string>

using namespace std;

enum class OutputKind { Bitcode, LlvmIr, Ast, Syntax, Semantics };

// Стадия конвейера, на которой нужно остановиться и напечатать результат.
enum class Stage { Lexer, Parser, Semantic, Codegen };

int runSourceFile(const string& path, const string& output, OutputKind kind, Stage stage);

#endif
