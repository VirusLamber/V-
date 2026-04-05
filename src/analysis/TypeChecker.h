#ifndef VPLUS_TYPECHECKER_H
#define VPLUS_TYPECHECKER_H

#include "../core/AST.h"
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <vector>

namespace vplus {

enum class Type {
    INT,
    FLOAT,
    STRING,
    BOOL,
    VOID,
    ANY,
    CUSTOM,
    UNKNOWN
};

class TypeChecker : public ASTVisitor {
private:
    std::unordered_map<std::string, Type> variables;
    std::unordered_map<std::string, Type> functions;
    std::unordered_set<std::string> usedVariables;
    std::unordered_set<std::string> declaredVariables;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    Type currentType = Type::UNKNOWN;
    
    Type stringToType(const std::string& typeStr) {
        if (typeStr == "int") return Type::INT;
        if (typeStr == "float") return Type::FLOAT;
        if (typeStr == "str") return Type::STRING;
        if (typeStr == "bool") return Type::BOOL;
        if (typeStr == "void") return Type::VOID;
        if (typeStr == "any") return Type::ANY;
        return Type::CUSTOM;
    }
    
    std::string typeToString(Type type) {
        switch (type) {
            case Type::INT: return "int";
            case Type::FLOAT: return "float";
            case Type::STRING: return "str";
            case Type::BOOL: return "bool";
            case Type::VOID: return "void";
            case Type::ANY: return "any";
            case Type::CUSTOM: return "custom";
            default: return "unknown";
        }
    }
    
    void error(const std::string& msg) {
        errors.push_back(msg);
    }
    
    void warning(const std::string& msg) {
        warnings.push_back(msg);
    }

public:
    TypeChecker() {}
    
    void check(ProgramNode& program) {
        program.accept(*this);
        
        // Check for unused variables
        for (const auto& var : declaredVariables) {
            if (usedVariables.find(var) == usedVariables.end()) {
                warning("Variable '" + var + "' is declared but never used");
            }
        }
    }
    
    bool hasErrors() const { return !errors.empty(); }
    const std::vector<std::string>& getErrors() const { return errors; }
    const std::vector<std::string>& getWarnings() const { return warnings; }
    
    void visit(NumberNode& node) override {
        currentType = Type::INT;
    }
    
    void visit(StringNode& node) override {
        currentType = Type::STRING;
    }
    
    void visit(BoolNode& node) override {
        currentType = Type::BOOL;
    }
    
    void visit(NullNode& node) override {
        currentType = Type::ANY;
    }
    
    void visit(IdentifierNode& node) override {
        usedVariables.insert(node.name);
        if (variables.find(node.name) != variables.end()) {
            currentType = variables[node.name];
        } else {
            currentType = Type::UNKNOWN;
        }
    }
    
    void visit(BinaryOpNode& node) override {
        node.left->accept(*this);
        Type leftType = currentType;
        
        node.right->accept(*this);
        Type rightType = currentType;
        
        // Type checking for operations
        if (leftType != rightType && leftType != Type::ANY && rightType != Type::ANY) {
            warning("Type mismatch in binary operation: " + 
                   typeToString(leftType) + " and " + typeToString(rightType));
        }
        
        currentType = leftType;
    }
    
    void visit(UnaryOpNode& node) override {
        node.operand->accept(*this);
    }
    
    void visit(VarDeclNode& node) override {
        Type varType = stringToType(node.varType);
        variables[node.name] = varType;
        declaredVariables.insert(node.name);
        
        if (node.value) {
            node.value->accept(*this);
            Type valueType = currentType;
            
            if (varType != Type::ANY && valueType != Type::ANY && 
                varType != valueType && valueType != Type::UNKNOWN) {
                error("Type mismatch: cannot assign " + typeToString(valueType) + 
                     " to " + typeToString(varType));
            }
        }
    }
    
    void visit(AssignNode& node) override {
        if (variables.find(node.name) == variables.end()) {
            error("Variable '" + node.name + "' not declared");
        }
        usedVariables.insert(node.name);
        node.value->accept(*this);
    }
    
    void visit(BlockNode& node) override {
        for (auto& stmt : node.statements) {
            stmt->accept(*this);
        }
    }
    
    void visit(IfNode& node) override {
        node.condition->accept(*this);
        node.thenBlock->accept(*this);
        if (node.elseBlock) {
            node.elseBlock->accept(*this);
        }
    }
    
    void visit(WhileNode& node) override {
        node.condition->accept(*this);
        node.body->accept(*this);
    }
    
    void visit(ForNode& node) override {
        if (node.init) node.init->accept(*this);
        if (node.condition) node.condition->accept(*this);
        if (node.increment) node.increment->accept(*this);
        node.body->accept(*this);
    }
    
    void visit(FunctionDefNode& node) override {
        Type returnType = stringToType(node.returnType);
        functions[node.name] = returnType;
        
        // Save current scope
        auto oldVars = variables;
        
        // Add parameters
        for (const auto& param : node.params) {
            variables[param.name] = stringToType(param.type);
        }
        
        node.body->accept(*this);
        
        // Restore scope
        variables = oldVars;
    }
    
    void visit(FunctionCallNode& node) override {
        if (functions.find(node.name) != functions.end()) {
            currentType = functions[node.name];
        }
        
        for (auto& arg : node.args) {
            arg->accept(*this);
        }
    }
    
    void visit(ReturnNode& node) override {
        if (node.value) {
            node.value->accept(*this);
        }
    }
    
    void visit(PrintNode& node) override {
        for (auto& arg : node.args) {
            arg->accept(*this);
        }
    }
    
    void visit(ArrayNode& node) override {
        for (auto& elem : node.elements) {
            elem->accept(*this);
        }
    }
    
    void visit(MemberAccessNode& node) override {
        node.object->accept(*this);
    }
    
    void visit(ArrayIndexNode& node) override {
        node.array->accept(*this);
        node.index->accept(*this);
    }
    
    void visit(ArrayIndexAssignNode& node) override {
        node.array->accept(*this);
        node.index->accept(*this);
        node.value->accept(*this);
    }
    
    void visit(BreakNode& node) override {}
    void visit(ContinueNode& node) override {}
    
    void visit(CompoundAssignNode& node) override {
        usedVariables.insert(node.name);
        node.value->accept(*this);
    }
    
    void visit(TernaryNode& node) override {
        node.condition->accept(*this);
        node.trueValue->accept(*this);
        node.falseValue->accept(*this);
    }
    
    void visit(IncrementNode& node) override {
        usedVariables.insert(node.name);
    }
    
    void visit(SwitchNode& node) override {
        node.condition->accept(*this);
        for (auto& caseNode : node.cases) {
            caseNode.value->accept(*this);
            caseNode.body->accept(*this);
        }
        if (node.defaultCase) {
            node.defaultCase->accept(*this);
        }
    }
    
    void visit(DoWhileNode& node) override {
        node.body->accept(*this);
        node.condition->accept(*this);
    }
    
    void visit(EnumNode& node) override {}
    void visit(StructNode& node) override {}
    void visit(ClassNode& node) override {}
    void visit(NewNode& node) override {}
    void visit(MemberAssignNode& node) override {}
    void visit(PointerNode& node) override {}
    void visit(DereferenceNode& node) override {}
    void visit(StringConcatNode& node) override {}
    void visit(ImportNode& node) override {}
    void visit(ExportNode& node) override {}
    void visit(InterfaceNode& node) override {}
    void visit(AwaitNode& node) override {}
    void visit(TryCatchNode& node) override {}
    void visit(PragmaNode& node) override {}
    
    void visit(ProgramNode& node) override {
        for (auto& stmt : node.statements) {
            stmt->accept(*this);
        }
    }
};

} // namespace vplus

#endif // VPLUS_TYPECHECKER_H
