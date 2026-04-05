#ifndef VPLUS_CODEGEN_H
#define VPLUS_CODEGEN_H

#include "../core/AST.h"
#include "Optimizer.h"
#include <sstream>
#include <string>
#include <unordered_set>

namespace vplus {

class CppCodegen : public ASTVisitor {
private:
    std::stringstream code;
    std::stringstream headers;
    std::stringstream functions;
    std::stringstream mainBody;
    int indentLevel = 0;
    bool inFunction = false;
    std::unordered_set<std::string> usedHeaders;
    std::unordered_set<std::string> importedModules;  // Track imported modules
    Optimizer optimizer;  // Optimization manager
    std::string currentFunction;
    bool enableProfiling = false;
    bool enableVectorization = false;
    bool enableParallel = false;
    
    void indent() {
        for (int i = 0; i < indentLevel; i++) {
            code << "    ";
        }
    }
    
    void addHeader(const std::string& header) {
        usedHeaders.insert(header);
    }
    
    std::string typeToCpp(const std::string& vplusType) {
        if (vplusType == "int") return "int";
        if (vplusType == "float") return "double";
        if (vplusType == "str") return "std::string";
        if (vplusType == "bool") return "bool";
        if (vplusType == "void") return "void";
        if (vplusType == "any") return "auto";
        // Custom types (Point, Person, etc.) - return as is
        return vplusType;
    }

public:
    CppCodegen() {
        addHeader("iostream");
        addHeader("string");
        addHeader("cmath");
        addHeader("vector");
    }
    
    void visit(NumberNode& node) override {
        code << node.value;
    }
    
    void visit(StringNode& node) override {
        code << "\"" << node.value << "\"";
    }
    
    void visit(BoolNode& node) override {
        code << (node.value ? "true" : "false");
    }
    
    void visit(NullNode& node) override {
        code << "nullptr";
    }
    
    void visit(IdentifierNode& node) override {
        code << node.name;
    }
    
    void visit(BinaryOpNode& node) override {
        code << "(";
        node.left->accept(*this);
        
        switch (node.op) {
            case TokenType::PLUS: code << " + "; break;
            case TokenType::MINUS: code << " - "; break;
            case TokenType::MULTIPLY: code << " * "; break;
            case TokenType::DIVIDE: code << " / "; break;
            case TokenType::MODULO: code << " % "; break;
            case TokenType::POWER: 
                code << ", ";
                node.right->accept(*this);
                code << ")";
                return;
            case TokenType::LESS: code << " < "; break;
            case TokenType::GREATER: code << " > "; break;
            case TokenType::LESS_EQUAL: code << " <= "; break;
            case TokenType::GREATER_EQUAL: code << " >= "; break;
            case TokenType::EQUAL: code << " == "; break;
            case TokenType::NOT_EQUAL: code << " != "; break;
            case TokenType::AND: code << " && "; break;
            case TokenType::OR: code << " || "; break;
            case TokenType::BIT_AND: code << " & "; break;
            case TokenType::BIT_OR: code << " | "; break;
            case TokenType::BIT_XOR: code << " ^ "; break;
            case TokenType::LEFT_SHIFT: code << " << "; break;
            case TokenType::RIGHT_SHIFT: code << " >> "; break;
            default: code << " ??? ";
        }
        
        node.right->accept(*this);
        code << ")";
    }
    
    void visit(UnaryOpNode& node) override {
        if (node.op == TokenType::MINUS) {
            code << "(-";
        } else if (node.op == TokenType::NOT) {
            code << "(!";
        } else if (node.op == TokenType::BIT_NOT) {
            code << "(~";
        }
        node.operand->accept(*this);
        code << ")";
    }
    
    void visit(VarDeclNode& node) override {
        indent();
        
        // Check if it's an array declaration with size: int arr[100];
        if (node.varType.find("[]") != std::string::npos && node.value) {
            // Extract base type (remove [])
            std::string baseType = node.varType.substr(0, node.varType.find("[]"));
            code << typeToCpp(baseType) << " " << node.name << "[";
            node.value->accept(*this);
            code << "];\n";
        } else {
            code << typeToCpp(node.varType) << " " << node.name;
            if (node.value) {
                code << " = ";
                node.value->accept(*this);
            }
            code << ";\n";
        }
    }
    
    void visit(AssignNode& node) override {
        indent();
        code << node.name << " = ";
        node.value->accept(*this);
        code << ";\n";
    }
    
    void visit(BlockNode& node) override {
        for (auto& stmt : node.statements) {
            if (dynamic_cast<FunctionCallNode*>(stmt.get())) {
                stmt->accept(*this);
                code << ";\n";
            } else if (dynamic_cast<IncrementNode*>(stmt.get())) {
                stmt->accept(*this);
            } else {
                stmt->accept(*this);
            }
        }
    }
    
    void visit(IfNode& node) override {
        indent();
        code << "if (";
        node.condition->accept(*this);
        code << ") {\n";
        
        indentLevel++;
        node.thenBlock->accept(*this);
        indentLevel--;
        
        if (node.elseBlock) {
            indent();
            code << "} else {\n";
            indentLevel++;
            node.elseBlock->accept(*this);
            indentLevel--;
        }
        
        indent();
        code << "}\n";
    }
    
    void visit(WhileNode& node) override {
        indent();
        code << "while (";
        node.condition->accept(*this);
        code << ") {\n";
        
        indentLevel++;
        node.body->accept(*this);
        indentLevel--;
        
        indent();
        code << "}\n";
    }
    
    void visit(ForNode& node) override {
        indent();
        code << "for (";
        
        if (node.init) {
            // Generate init without indent/newline/semicolon
            std::stringstream temp;
            std::swap(code, temp);
            int savedIndent = indentLevel;
            indentLevel = 0;
            node.init->accept(*this);
            indentLevel = savedIndent;
            std::string initCode = code.str();
            std::swap(code, temp);
            
            // Remove leading/trailing whitespace and semicolon
            size_t start = initCode.find_first_not_of(" \t\n\r");
            size_t end = initCode.find_last_not_of(" \t\n\r;");
            if (start != std::string::npos && end != std::string::npos) {
                initCode = initCode.substr(start, end - start + 1);
            }
            code << initCode;
        }
        code << "; ";
        
        if (node.condition) {
            node.condition->accept(*this);
        }
        code << "; ";
        
        if (node.increment) {
            // Generate increment without semicolon
            std::stringstream temp;
            std::swap(code, temp);
            node.increment->accept(*this);
            std::string incCode = code.str();
            std::swap(code, temp);
            
            // Remove leading/trailing whitespace and semicolon
            size_t start = incCode.find_first_not_of(" \t\n\r");
            size_t end = incCode.find_last_not_of(" \t\n\r;");
            if (start != std::string::npos && end != std::string::npos) {
                incCode = incCode.substr(start, end - start + 1);
            }
            code << incCode;
        }
        
        code << ") {\n";
        
        indentLevel++;
        node.body->accept(*this);
        indentLevel--;
        
        indent();
        code << "}\n";
    }
    
    void visit(FunctionDefNode& node) override {
        currentFunction = node.name;
        
        // Check if it's async function
        auto* asyncFunc = dynamic_cast<AsyncFunctionDefNode*>(&node);
        bool isAsync = (asyncFunc != nullptr);
        
        // Check if it's generic function
        auto* genericFunc = dynamic_cast<GenericFunctionNode*>(&node);
        bool isGeneric = (genericFunc != nullptr);
        
        // Check if it's optimized function
        auto* optFunc = dynamic_cast<OptimizedFunctionDefNode*>(&node);
        bool funcProfile = enableProfiling || (optFunc && optFunc->enableProfile);
        bool funcInline = optFunc && optFunc->enableInline;
        bool funcVectorize = enableVectorization || (optFunc && optFunc->enableVectorize);
        bool funcParallel = enableParallel || (optFunc && optFunc->enableParallel);
        
        // Add template parameters for generic functions
        if (isGeneric) {
            functions << "template<";
            for (size_t i = 0; i < genericFunc->templateParams.size(); i++) {
                if (i > 0) functions << ", ";
                functions << "typename " << genericFunc->templateParams[i];
            }
            functions << ">\n";
        }
        
        // Add async marker (for future std::async support)
        if (isAsync) {
            functions << "/* async */ ";
        }
        
        // Add inline attribute
        if (funcInline) {
            functions << "inline ";
        }
        
        // Generate function
        functions << typeToCpp(node.returnType) << " " << node.name << "(";
        
        for (size_t i = 0; i < node.params.size(); i++) {
            if (i > 0) functions << ", ";
            functions << typeToCpp(node.params[i].type) << " " << node.params[i].name;
        }
        
        functions << ") {\n";
        
        // Add profiling start
        if (funcProfile) {
            functions << optimizer.generateProfilingStart(node.name);
        }
        
        // Save current code stream
        std::stringstream temp;
        std::swap(code, temp);
        
        indentLevel = 1;
        node.body->accept(*this);
        indentLevel = 0;
        
        functions << code.str();
        
        // Add profiling end before return
        if (funcProfile) {
            functions << optimizer.generateProfilingEnd(node.name);
        }
        
        functions << "}\n\n";
        
        // Restore code stream
        std::swap(code, temp);
    }
    
    void visit(FunctionCallNode& node) override {
        // Built-in math functions (always available)
        if (node.name == "sqrt" || node.name == "pow" || node.name == "abs") {
            code << "std::" << node.name << "(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        // IO functions (require 'use io;')
        else if (node.name == "input") {
            if (importedModules.find("io") == importedModules.end()) {
                throw std::runtime_error("input() requires 'use io;' at the top of your file");
            }
            code << "vp_input(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "readFile") {
            if (importedModules.find("io") == importedModules.end()) {
                throw std::runtime_error("readFile() requires 'use io;' at the top of your file");
            }
            code << "vp_read_file(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "writeFile") {
            if (importedModules.find("io") == importedModules.end()) {
                throw std::runtime_error("writeFile() requires 'use io;' at the top of your file");
            }
            code << "vp_write_file(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "appendFile") {
            if (importedModules.find("io") == importedModules.end()) {
                throw std::runtime_error("appendFile() requires 'use io;' at the top of your file");
            }
            code << "vp_append_file(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "fileExists") {
            if (importedModules.find("io") == importedModules.end()) {
                throw std::runtime_error("fileExists() requires 'use io;' at the top of your file");
            }
            code << "vp_file_exists(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        // Args functions (require 'use args;')
        else if (node.name == "argsCount") {
            if (importedModules.find("args") == importedModules.end()) {
                throw std::runtime_error("argsCount() requires 'use args;' at the top of your file");
            }
            code << "vp_args_count()";
        }
        else if (node.name == "argsGet") {
            if (importedModules.find("args") == importedModules.end()) {
                throw std::runtime_error("argsGet() requires 'use args;' at the top of your file");
            }
            code << "vp_args_get(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "argsHas") {
            if (importedModules.find("args") == importedModules.end()) {
                throw std::runtime_error("argsHas() requires 'use args;' at the top of your file");
            }
            code << "vp_args_has(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "argsGetValue") {
            if (importedModules.find("args") == importedModules.end()) {
                throw std::runtime_error("argsGetValue() requires 'use args;' at the top of your file");
            }
            code << "vp_args_get_value(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        // Time functions (require 'use time;')
        else if (node.name == "time") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("time() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            code << "std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count()";
        }
        else if (node.name == "timeMs") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("timeMs() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            code << "std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()";
        }
        else if (node.name == "timeUs") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("timeUs() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            code << "std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch()).count()";
        }
        else if (node.name == "sleep") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("sleep() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("thread");
            code << "std::this_thread::sleep_for(std::chrono::milliseconds(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << "))";
        }
        else if (node.name == "sleepUs") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("sleepUs() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("thread");
            code << "std::this_thread::sleep_for(std::chrono::microseconds(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << "))";
        }
        else if (node.name == "clock") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("clock() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            code << "std::chrono::high_resolution_clock::now().time_since_epoch().count()";
        }
        else if (node.name == "year") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("year() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_year + 1900; }()";
        }
        else if (node.name == "month") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("month() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_mon + 1; }()";
        }
        else if (node.name == "day") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("day() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_mday; }()";
        }
        else if (node.name == "hour") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("hour() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_hour; }()";
        }
        else if (node.name == "minute") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("minute() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_min; }()";
        }
        else if (node.name == "second") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("second() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_sec; }()";
        }
        else if (node.name == "weekday") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("weekday() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_wday; }()";
        }
        else if (node.name == "yearday") {
            if (importedModules.find("time") == importedModules.end()) {
                throw std::runtime_error("yearday() requires 'use time;' at the top of your file");
            }
            addHeader("chrono");
            addHeader("ctime");
            code << "[]() { auto t = std::time(nullptr); auto tm = *std::localtime(&t); return tm.tm_yday; }()";
        }
        // VUI (V+ User Interface) functions (require 'use vui;')
        else if (node.name == "vuiWindow") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiWindow() requires 'use vui;' at the top of your file");
            }
            code << "vui_create_window(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiButton") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiButton() requires 'use vui;' at the top of your file");
            }
            code << "vui_create_button(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiLabel") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiLabel() requires 'use vui;' at the top of your file");
            }
            code << "vui_create_label(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiInput") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiInput() requires 'use vui;' at the top of your file");
            }
            code << "vui_create_input(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiShow") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiShow() requires 'use vui;' at the top of your file");
            }
            code << "vui_show(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiRun") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiRun() requires 'use vui;' at the top of your file");
            }
            code << "vui_run()";
        }
        else if (node.name == "vuiSetText") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiSetText() requires 'use vui;' at the top of your file");
            }
            code << "vui_set_text(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiGetText") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiGetText() requires 'use vui;' at the top of your file");
            }
            code << "vui_get_text(";
            if (!node.args.empty()) {
                node.args[0]->accept(*this);
            }
            code << ")";
        }
        else if (node.name == "vuiMessageBox") {
            if (importedModules.find("vui") == importedModules.end()) {
                throw std::runtime_error("vuiMessageBox() requires 'use vui;' at the top of your file");
            }
            code << "vui_message_box(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
        else {
            code << node.name << "(";
            for (size_t i = 0; i < node.args.size(); i++) {
                if (i > 0) code << ", ";
                node.args[i]->accept(*this);
            }
            code << ")";
        }
    }
    
    void visit(ReturnNode& node) override {
        indent();
        code << "return";
        if (node.value) {
            code << " ";
            node.value->accept(*this);
        }
        code << ";\n";
    }
    
    void visit(PrintNode& node) override {
        indent();
        code << "std::cout";
        for (auto& arg : node.args) {
            code << " << ";
            arg->accept(*this);
        }
        code << " << std::endl;\n";
    }
    
    void visit(ArrayNode& node) override {
        code << "{";
        for (size_t i = 0; i < node.elements.size(); i++) {
            if (i > 0) code << ", ";
            node.elements[i]->accept(*this);
        }
        code << "}";
    }
    
    void visit(MemberAccessNode& node) override {
        node.object->accept(*this);
        code << "." << node.member;
    }
    
    void visit(ArrayIndexNode& node) override {
        node.array->accept(*this);
        code << "[";
        node.index->accept(*this);
        code << "]";
    }
    
    void visit(ArrayIndexAssignNode& node) override {
        indent();
        node.array->accept(*this);
        code << "[";
        node.index->accept(*this);
        code << "] = ";
        node.value->accept(*this);
        code << ";\n";
    }
    
    void visit(BreakNode& node) override {
        indent();
        code << "break;\n";
    }
    
    void visit(ContinueNode& node) override {
        indent();
        code << "continue;\n";
    }
    
    void visit(CompoundAssignNode& node) override {
        indent();
        code << node.name;
        
        switch (node.op) {
            case TokenType::PLUS_ASSIGN: code << " += "; break;
            case TokenType::MINUS_ASSIGN: code << " -= "; break;
            case TokenType::MULTIPLY_ASSIGN: code << " *= "; break;
            case TokenType::DIVIDE_ASSIGN: code << " /= "; break;
            case TokenType::MODULO_ASSIGN: code << " %= "; break;
            default: code << " = ";
        }
        
        node.value->accept(*this);
        code << ";\n";
    }
    
    void visit(TernaryNode& node) override {
        code << "(";
        node.condition->accept(*this);
        code << " ? ";
        node.trueValue->accept(*this);
        code << " : ";
        node.falseValue->accept(*this);
        code << ")";
    }
    
    void visit(IncrementNode& node) override {
        indent();
        if (node.isPrefix) {
            code << (node.isIncrement ? "++" : "--") << node.name;
        } else {
            code << node.name << (node.isIncrement ? "++" : "--");
        }
        code << ";\n";
    }
    
    void visit(SwitchNode& node) override {
        indent();
        code << "switch (";
        node.condition->accept(*this);
        code << ") {\n";
        
        indentLevel++;
        
        for (auto& caseNode : node.cases) {
            indent();
            code << "case ";
            caseNode.value->accept(*this);
            code << ":\n";
            
            indentLevel++;
            caseNode.body->accept(*this);
            indentLevel--;
        }
        
        if (node.defaultCase) {
            indent();
            code << "default:\n";
            indentLevel++;
            node.defaultCase->accept(*this);
            indentLevel--;
        }
        
        indentLevel--;
        indent();
        code << "}\n";
    }
    
    void visit(DoWhileNode& node) override {
        indent();
        code << "do {\n";
        
        indentLevel++;
        node.body->accept(*this);
        indentLevel--;
        
        indent();
        code << "} while (";
        node.condition->accept(*this);
        code << ");\n";
    }
    
    void visit(EnumNode& node) override {
        code << "enum " << node.name << " {\n";
        for (size_t i = 0; i < node.values.size(); i++) {
            code << "    " << node.values[i];
            if (i < node.values.size() - 1) code << ",";
            code << "\n";
        }
        code << "};\n\n";
    }
    
    void visit(StructNode& node) override {
        code << "struct " << node.name << " {\n";
        for (const auto& field : node.fields) {
            code << "    " << typeToCpp(field.type) << " " << field.name << ";\n";
        }
        code << "};\n\n";
    }
    
    void visit(ClassNode& node) override {
        code << "class " << node.name << " {\n";
        code << "public:\n";
        
        for (const auto& field : node.fields) {
            code << "    " << typeToCpp(field.type) << " " << field.name << ";\n";
        }
        
        if (!node.fields.empty() && !node.methods.empty()) {
            code << "\n";
        }
        
        for (auto& method : node.methods) {
            code << "    ";
            
            std::stringstream temp;
            std::swap(code, temp);
            
            code << typeToCpp(method->returnType) << " " << method->name << "(";
            for (size_t i = 0; i < method->params.size(); i++) {
                if (i > 0) code << ", ";
                code << typeToCpp(method->params[i].type) << " " << method->params[i].name;
            }
            code << ") {\n";
            
            indentLevel = 2;
            method->body->accept(*this);
            indentLevel = 0;
            
            code << "    }\n";
            
            std::string methodCode = code.str();
            std::swap(code, temp);
            code << methodCode;
        }
        
        code << "};\n\n";
    }
    
    void visit(NewNode& node) override {
        code << node.className << "()";
    }
    
    void visit(MemberAssignNode& node) override {
        indent();
        node.object->accept(*this);
        code << "." << node.member << " = ";
        node.value->accept(*this);
        code << ";\n";
    }
    
    void visit(PointerNode& node) override {
        code << "&" << node.name;
    }
    
    void visit(DereferenceNode& node) override {
        code << "(*";
        node.pointer->accept(*this);
        code << ")";
    }
    
    void visit(StringConcatNode& node) override {
        code << "(";
        node.left->accept(*this);
        code << " + ";
        node.right->accept(*this);
        code << ")";
    }
    
    void visit(ImportNode& node) override {
        // Track imported module
        importedModules.insert(node.moduleName);
        
        // Generate include for module (if it's a standard library)
        // Don't add headers for built-in modules (time, vui, io, args)
        if (node.moduleName != "vui" && node.moduleName != "time" && 
            node.moduleName != "io" && node.moduleName != "args") {
            addHeader(node.moduleName);
        }
    }
    
    void visit(ExportNode& node) override {
        // Just generate the declaration (exports handled by linker)
        node.declaration->accept(*this);
    }
    
    void visit(InterfaceNode& node) override {
        code << "class " << node.name << " {\n";
        code << "public:\n";
        
        for (auto& method : node.methods) {
            code << "    virtual " << typeToCpp(method->returnType) << " " << method->name << "(";
            for (size_t i = 0; i < method->params.size(); i++) {
                if (i > 0) code << ", ";
                code << typeToCpp(method->params[i].type) << " " << method->params[i].name;
            }
            code << ") = 0;\n";
        }
        
        code << "    virtual ~" << node.name << "() {}\n";
        code << "};\n\n";
    }
    
    void visit(AwaitNode& node) override {
        // For now, just generate the expression (async support needs runtime)
        code << "/* await */ ";
        node.expression->accept(*this);
    }
    
    void visit(TryCatchNode& node) override {
        indent();
        code << "try {\n";
        
        indentLevel++;
        node.tryBlock->accept(*this);
        indentLevel--;
        
        indent();
        code << "} catch (const std::exception& " << node.exceptionVar << ") {\n";
        
        indentLevel++;
        node.catchBlock->accept(*this);
        indentLevel--;
        
        if (node.finallyBlock) {
            indent();
            code << "}\n";
            indent();
            code << "{\n";
            indentLevel++;
            node.finallyBlock->accept(*this);
            indentLevel--;
        }
        
        indent();
        code << "}\n";
    }
    
    void visit(PragmaNode& node) override {
        // Handle pragma directives
        if (node.pragmaType == "optimize") {
            optimizer.setOptimizationLevel(3);
        } else if (node.pragmaType == "vectorize") {
            enableVectorization = true;
            optimizer.enableVectorization();
        } else if (node.pragmaType == "parallel") {
            enableParallel = true;
            optimizer.enableParallel();
        } else if (node.pragmaType == "profile") {
            enableProfiling = true;
            optimizer.enableProfiling();
        } else if (node.pragmaType == "simd") {
            optimizer.enableSIMD();
        }
    }
    
    void visit(ProgramNode& node) override {
        // Process all statements
        for (auto& stmt : node.statements) {
            if (dynamic_cast<FunctionDefNode*>(stmt.get())) {
                stmt->accept(*this);
            } else if (dynamic_cast<EnumNode*>(stmt.get())) {
                std::stringstream temp;
                std::swap(code, temp);
                stmt->accept(*this);
                std::string enumCode = code.str();
                std::swap(code, temp);
                headers << enumCode;
            } else if (dynamic_cast<StructNode*>(stmt.get())) {
                std::stringstream temp;
                std::swap(code, temp);
                stmt->accept(*this);
                std::string structCode = code.str();
                std::swap(code, temp);
                headers << structCode;
            } else if (dynamic_cast<ClassNode*>(stmt.get())) {
                std::stringstream temp;
                std::swap(code, temp);
                stmt->accept(*this);
                std::string classCode = code.str();
                std::swap(code, temp);
                headers << classCode;
            } else if (dynamic_cast<InterfaceNode*>(stmt.get())) {
                std::stringstream temp;
                std::swap(code, temp);
                stmt->accept(*this);
                std::string interfaceCode = code.str();
                std::swap(code, temp);
                headers << interfaceCode;
            } else if (dynamic_cast<ImportNode*>(stmt.get())) {
                stmt->accept(*this);
            } else if (dynamic_cast<ExportNode*>(stmt.get())) {
                stmt->accept(*this);
            } else {
                // Add to main body
                std::stringstream temp;
                std::swap(code, temp);
                stmt->accept(*this);
                std::string stmtCode = code.str();
                
                // If it's a function call or other expression, add semicolon
                if (dynamic_cast<FunctionCallNode*>(stmt.get())) {
                    mainBody << stmtCode << ";\n";
                } else {
                    mainBody << stmtCode;
                }
                
                std::swap(code, temp);
            }
        }
    }
    
    std::string generate(ProgramNode& program) {
        program.accept(*this);
        
        std::stringstream result;
        
        // Add optimizer includes
        result << optimizer.getIncludes();
        
        // Headers
        for (const auto& header : usedHeaders) {
            result << "#include <" << header << ">\n";
        }
        result << "\n";
        
        // Add IO library only if imported
        if (importedModules.find("io") != importedModules.end()) {
            result << R"(
// ========================================
// IO - V+ Input/Output Library
// ========================================
#include <fstream>
#include <sstream>

std::string vp_input(const std::string& prompt = "") {
    if (!prompt.empty()) {
        std::cout << prompt;
    }
    std::string line;
    std::getline(std::cin, line);
    return line;
}

std::string vp_read_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void vp_write_file(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    if (file.is_open()) {
        file << content;
        file.close();
    }
}

void vp_append_file(const std::string& filename, const std::string& content) {
    std::ofstream file(filename, std::ios::app);
    if (file.is_open()) {
        file << content;
        file.close();
    }
}

bool vp_file_exists(const std::string& filename) {
    std::ifstream file(filename);
    return file.good();
}

// ========================================
// End of IO Library
// ========================================

)";
        }
        
        // Add Args library only if imported
        if (importedModules.find("args") != importedModules.end()) {
            result << R"(
// ========================================
// Args - V+ Command-Line Arguments Library
// ========================================

int vp_argc = 0;
char** vp_argv = nullptr;

void vp_args_init(int argc, char* argv[]) {
    vp_argc = argc;
    vp_argv = argv;
}

int vp_args_count() {
    return vp_argc - 1;
}

std::string vp_args_get(int index) {
    if (index < 0 || index >= vp_argc - 1) {
        return "";
    }
    return std::string(vp_argv[index + 1]);
}

bool vp_args_has(const std::string& flag) {
    for (int i = 1; i < vp_argc; i++) {
        if (std::string(vp_argv[i]) == flag) {
            return true;
        }
    }
    return false;
}

std::string vp_args_get_value(const std::string& option) {
    for (int i = 1; i < vp_argc; i++) {
        std::string arg = vp_argv[i];
        if (arg.find(option + "=") == 0) {
            return arg.substr(option.length() + 1);
        }
        if (arg == option && i + 1 < vp_argc) {
            return vp_argv[i + 1];
        }
    }
    return "";
}

// ========================================
// End of Args Library
// ========================================

)";
        }
        
        // Add VUI library only if imported
        if (importedModules.find("vui") != importedModules.end()) {
            result << R"(
// ========================================
// VUI - V+ User Interface Library
// Native Windows API implementation
// ========================================
#include <windows.h>
#include <map>
#include <functional>

namespace VUI {
    struct Widget {
        HWND hwnd;
        std::string type;
        int id;
    };
    
    HWND mainWindow = nullptr;
    std::map<int, Widget> widgets;
    std::map<int, std::function<void()>> callbacks;
    int nextId = 1000;
    bool running = false;
    
    LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        switch (uMsg) {
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            case WM_COMMAND:
                if (HIWORD(wParam) == BN_CLICKED) {
                    int id = LOWORD(wParam);
                    if (callbacks.find(id) != callbacks.end()) {
                        callbacks[id]();
                    }
                }
                return 0;
        }
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

int vui_create_window(const std::string& title, int width, int height) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = VUI::WindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = "VUIWindowClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    
    RegisterClassA(&wc);
    
    VUI::mainWindow = CreateWindowExA(
        0, "VUIWindowClass", title.c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height,
        nullptr, nullptr, GetModuleHandle(nullptr), nullptr
    );
    
    VUI::Widget widget;
    widget.hwnd = VUI::mainWindow;
    widget.type = "window";
    widget.id = VUI::nextId;
    VUI::widgets[VUI::nextId] = widget;
    
    return VUI::nextId++;
}

int vui_create_button(int windowId, const std::string& text, int x, int y, int width, int height) {
    HWND parent = VUI::widgets[windowId].hwnd;
    int id = VUI::nextId;
    
    HWND button = CreateWindowA(
        "BUTTON", text.c_str(),
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        x, y, width, height,
        parent, (HMENU)(INT_PTR)id, GetModuleHandle(nullptr), nullptr
    );
    
    VUI::Widget widget;
    widget.hwnd = button;
    widget.type = "button";
    widget.id = id;
    VUI::widgets[id] = widget;
    
    return VUI::nextId++;
}

int vui_create_label(int windowId, const std::string& text, int x, int y, int width, int height) {
    HWND parent = VUI::widgets[windowId].hwnd;
    int id = VUI::nextId;
    
    HWND label = CreateWindowA(
        "STATIC", text.c_str(),
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        x, y, width, height,
        parent, (HMENU)(INT_PTR)id, GetModuleHandle(nullptr), nullptr
    );
    
    VUI::Widget widget;
    widget.hwnd = label;
    widget.type = "label";
    widget.id = id;
    VUI::widgets[id] = widget;
    
    return VUI::nextId++;
}

int vui_create_input(int windowId, int x, int y, int width, int height) {
    HWND parent = VUI::widgets[windowId].hwnd;
    int id = VUI::nextId;
    
    HWND input = CreateWindowA(
        "EDIT", "",
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
        x, y, width, height,
        parent, (HMENU)(INT_PTR)id, GetModuleHandle(nullptr), nullptr
    );
    
    VUI::Widget widget;
    widget.hwnd = input;
    widget.type = "input";
    widget.id = id;
    VUI::widgets[id] = widget;
    
    return VUI::nextId++;
}

void vui_show(int windowId) {
    if (VUI::widgets.find(windowId) != VUI::widgets.end()) {
        ShowWindow(VUI::widgets[windowId].hwnd, SW_SHOW);
        UpdateWindow(VUI::widgets[windowId].hwnd);
    }
}

void vui_run() {
    VUI::running = true;
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void vui_set_text(int widgetId, const std::string& text) {
    if (VUI::widgets.find(widgetId) != VUI::widgets.end()) {
        SetWindowTextA(VUI::widgets[widgetId].hwnd, text.c_str());
    }
}

std::string vui_get_text(int widgetId) {
    if (VUI::widgets.find(widgetId) != VUI::widgets.end()) {
        char buffer[1024];
        GetWindowTextA(VUI::widgets[widgetId].hwnd, buffer, sizeof(buffer));
        return std::string(buffer);
    }
    return "";
}

void vui_message_box(const std::string& title, const std::string& message) {
    MessageBoxA(nullptr, message.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
}

// ========================================
// End of VUI Library
// ========================================

)";
        }
        
        // Add optimization pragmas
        result << optimizer.getPragmas();
        
        // Add custom types (enum, struct, class) from headers stream
        result << headers.str();
        
        // Functions
        result << functions.str();
        
        // Main function
        if (importedModules.find("args") != importedModules.end()) {
            result << "int main(int argc, char* argv[]) {\n";
            result << "    vp_args_init(argc, argv);\n";
        } else {
            result << "int main() {\n";
        }
        result << mainBody.str();
        result << "    return 0;\n";
        result << "}\n";
        
        return result.str();
    }
    
    std::string getCompilerFlags() {
        return optimizer.getCompilerFlags();
    }
    
    bool isVUIUsed() const {
        return importedModules.find("vui") != importedModules.end();
    }
    
    void setEnableProfiling(bool enable) {
        enableProfiling = enable;
        if (enable) {
            optimizer.enableProfiling();
        }
    }
    
    void setEnableVectorization(bool enable) {
        enableVectorization = enable;
        if (enable) {
            optimizer.enableVectorization();
        }
    }
    
    void setEnableParallel(bool enable) {
        enableParallel = enable;
        if (enable) {
            optimizer.enableParallel();
        }
    }
    
    void setEnableSIMD(bool enable) {
        if (enable) {
            optimizer.enableSIMD();
        }
    }
    
    void setEnableGPU(bool enable) {
        if (enable) {
            optimizer.enableGPU();
        }
    }
    
    void setEnableCUDA(bool enable) {
        if (enable) {
            optimizer.enableCUDA();
        }
    }
    
    void setEnableOpenCL(bool enable) {
        if (enable) {
            optimizer.enableOpenCL();
        }
    }
    
    void setEnableCache(bool enable) {
        if (enable) {
            optimizer.enableCacheOptimization();
        }
    }
    
    void setOptimizationLevel(int level) {
        optimizer.setOptimizationLevel(level);
    }
};

} // namespace vplus

#endif // VPLUS_CODEGEN_H
