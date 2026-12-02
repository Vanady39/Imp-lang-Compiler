#ifndef RUNNER_H
#define RUNNER_H

#include <string>

using namespace std;

enum class OutputKind { Bitcode, LlvmIr, Ast, Syntax, Semantics };

int runSourceFile(const string& path, const string& output, OutputKind kind);

#endif
