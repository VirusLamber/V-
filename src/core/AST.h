#ifndef VPLUS_AST_H
#define VPLUS_AST_H

#include <memory>
#include <vector>
#include <string>
#include "TokenType.h"

namespace vplus {

// Forward declarations
class ASTVisitor;

// Base AST Node
class ASTNode {
public:
    virtual ~ASTNode() = default;
    virtual void accept(ASTVisitor& visitor) = 0;
};

// Literals
class NumberNode : public ASTNode {
public:
    double value;
    NumberNode(double v) : value(v) {}
    void accept(ASTVisitor& visitor) override;
};

class StringNode : public ASTNode {
public:
    std::string value;
    StringNode(const std::string& v) : value(v) {}
    void accept(ASTVisitor& visitor) override;
};

class BoolNode : public ASTNode {
public:
    bool value;
    BoolNode(bool v) : value(v) {}
    void accept(ASTVisitor& visitor) override;
};

class NullNode : public ASTNode {
public:
    NullNode() {}
    void accept(ASTVisitor& visitor) override;
};

class IdentifierNode : public ASTNode {
public:
    std::string name;
    IdentifierNode(const std::string& n) : name(n) {}
    void accept(ASTVisitor& visitor) override;
};

// Binary Operation
class BinaryOpNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> left;
    TokenType op;
    std::unique_ptr<ASTNode> right;
    
    BinaryOpNode(std::unique_ptr<ASTNode> l, TokenType o, std::unique_ptr<ASTNode> r)
        : left(std::move(l)), op(o), right(std::move(r)) {}
    void accept(ASTVisitor& visitor) override;
};

// Unary Operation
class UnaryOpNode : public ASTNode {
public:
    TokenType op;
    std::unique_ptr<ASTNode> operand;
    
    UnaryOpNode(TokenType o, std::unique_ptr<ASTNode> operand)
        : op(o), operand(std::move(operand)) {}
    void accept(ASTVisitor& visitor) override;
};

// Variable Declaration
class VarDeclNode : public ASTNode {
public:
    std::string varType;
    std::string name;
    std::unique_ptr<ASTNode> value;
    bool isConst;
    
    VarDeclNode(const std::string& type, const std::string& n, 
                std::unique_ptr<ASTNode> v = nullptr, bool c = false)
        : varType(type), name(n), value(std::move(v)), isConst(c) {}
    void accept(ASTVisitor& visitor) override;
};

// Assignment
class AssignNode : public ASTNode {
public:
    std::string name;
    std::unique_ptr<ASTNode> value;
    
    AssignNode(const std::string& n, std::unique_ptr<ASTNode> v)
        : name(n), value(std::move(v)) {}
    void accept(ASTVisitor& visitor) override;
};

// Block (list of statements)
class BlockNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;
    
    BlockNode() {}
    void addStatement(std::unique_ptr<ASTNode> stmt) {
        statements.push_back(std::move(stmt));
    }
    void accept(ASTVisitor& visitor) override;
};

// If Statement
class IfNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<BlockNode> thenBlock;
    std::unique_ptr<BlockNode> elseBlock;
    
    IfNode(std::unique_ptr<ASTNode> cond, std::unique_ptr<BlockNode> then,
           std::unique_ptr<BlockNode> els = nullptr)
        : condition(std::move(cond)), thenBlock(std::move(then)), 
          elseBlock(std::move(els)) {}
    void accept(ASTVisitor& visitor) override;
};

// While Loop
class WhileNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<BlockNode> body;
    
    WhileNode(std::unique_ptr<ASTNode> cond, std::unique_ptr<BlockNode> b)
        : condition(std::move(cond)), body(std::move(b)) {}
    void accept(ASTVisitor& visitor) override;
};

// For Loop
class ForNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> init;
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<ASTNode> increment;
    std::unique_ptr<BlockNode> body;
    
    ForNode(std::unique_ptr<ASTNode> i, std::unique_ptr<ASTNode> c,
            std::unique_ptr<ASTNode> inc, std::unique_ptr<BlockNode> b)
        : init(std::move(i)), condition(std::move(c)), 
          increment(std::move(inc)), body(std::move(b)) {}
    void accept(ASTVisitor& visitor) override;
};

// Function Parameter
struct Parameter {
    std::string type;
    std::string name;
    std::unique_ptr<ASTNode> defaultValue;
    
    Parameter(const std::string& t, const std::string& n, 
              std::unique_ptr<ASTNode> def = nullptr)
        : type(t), name(n), defaultValue(std::move(def)) {}
    
    // Move constructor
    Parameter(Parameter&& other) noexcept
        : type(std::move(other.type)), name(std::move(other.name)), 
          defaultValue(std::move(other.defaultValue)) {}
    
    // Move assignment
    Parameter& operator=(Parameter&& other) noexcept {
        type = std::move(other.type);
        name = std::move(other.name);
        defaultValue = std::move(other.defaultValue);
        return *this;
    }
    
    // Delete copy constructor and assignment
    Parameter(const Parameter&) = delete;
    Parameter& operator=(const Parameter&) = delete;
};

// Function Definition
class FunctionDefNode : public ASTNode {
public:
    std::string returnType;
    std::string name;
    std::vector<Parameter> params;
    std::unique_ptr<BlockNode> body;
    
    FunctionDefNode(const std::string& ret, const std::string& n,
                    std::vector<Parameter> p, std::unique_ptr<BlockNode> b)
        : returnType(ret), name(n), params(std::move(p)), body(std::move(b)) {}
    void accept(ASTVisitor& visitor) override;
};

// Function Call
class FunctionCallNode : public ASTNode {
public:
    std::string name;
    std::vector<std::unique_ptr<ASTNode>> args;
    
    FunctionCallNode(const std::string& n) : name(n) {}
    void addArg(std::unique_ptr<ASTNode> arg) {
        args.push_back(std::move(arg));
    }
    void accept(ASTVisitor& visitor) override;
};

// Return Statement
class ReturnNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> value;
    
    ReturnNode(std::unique_ptr<ASTNode> v = nullptr) : value(std::move(v)) {}
    void accept(ASTVisitor& visitor) override;
};

// Print Statement (built-in)
class PrintNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> args;
    
    PrintNode() {}
    void addArg(std::unique_ptr<ASTNode> arg) {
        args.push_back(std::move(arg));
    }
    void accept(ASTVisitor& visitor) override;
};

// Array Literal
class ArrayNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> elements;
    
    ArrayNode() {}
    void addElement(std::unique_ptr<ASTNode> elem) {
        elements.push_back(std::move(elem));
    }
    void accept(ASTVisitor& visitor) override;
};

// Member Access (obj.member)
class MemberAccessNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::string member;
    
    MemberAccessNode(std::unique_ptr<ASTNode> obj, const std::string& mem)
        : object(std::move(obj)), member(mem) {}
    void accept(ASTVisitor& visitor) override;
};

// Array Index Access (arr[index])
class ArrayIndexNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> array;
    std::unique_ptr<ASTNode> index;
    
    ArrayIndexNode(std::unique_ptr<ASTNode> arr, std::unique_ptr<ASTNode> idx)
        : array(std::move(arr)), index(std::move(idx)) {}
    void accept(ASTVisitor& visitor) override;
};

// Array Index Assignment (arr[index] = value)
class ArrayIndexAssignNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> array;
    std::unique_ptr<ASTNode> index;
    std::unique_ptr<ASTNode> value;
    
    ArrayIndexAssignNode(std::unique_ptr<ASTNode> arr, std::unique_ptr<ASTNode> idx, std::unique_ptr<ASTNode> val)
        : array(std::move(arr)), index(std::move(idx)), value(std::move(val)) {}
    void accept(ASTVisitor& visitor) override;
};

// Break Statement
class BreakNode : public ASTNode {
public:
    BreakNode() {}
    void accept(ASTVisitor& visitor) override;
};

// Continue Statement
class ContinueNode : public ASTNode {
public:
    ContinueNode() {}
    void accept(ASTVisitor& visitor) override;
};

// Compound Assignment (+=, -=, etc.)
class CompoundAssignNode : public ASTNode {
public:
    std::string name;
    TokenType op;  // PLUS_ASSIGN, MINUS_ASSIGN, etc.
    std::unique_ptr<ASTNode> value;
    
    CompoundAssignNode(const std::string& n, TokenType o, std::unique_ptr<ASTNode> v)
        : name(n), op(o), value(std::move(v)) {}
    void accept(ASTVisitor& visitor) override;
};

// Ternary Operator (condition ? true_val : false_val)
class TernaryNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<ASTNode> trueValue;
    std::unique_ptr<ASTNode> falseValue;
    
    TernaryNode(std::unique_ptr<ASTNode> cond, std::unique_ptr<ASTNode> tVal, std::unique_ptr<ASTNode> fVal)
        : condition(std::move(cond)), trueValue(std::move(tVal)), falseValue(std::move(fVal)) {}
    void accept(ASTVisitor& visitor) override;
};

// Increment/Decrement (++/--)
class IncrementNode : public ASTNode {
public:
    std::string name;
    bool isPrefix;
    bool isIncrement;
    
    IncrementNode(const std::string& n, bool prefix, bool inc)
        : name(n), isPrefix(prefix), isIncrement(inc) {}
    void accept(ASTVisitor& visitor) override;
};

// Switch/Match Statement
class SwitchCaseNode {
public:
    std::unique_ptr<ASTNode> value;
    std::unique_ptr<BlockNode> body;
    
    SwitchCaseNode(std::unique_ptr<ASTNode> v, std::unique_ptr<BlockNode> b)
        : value(std::move(v)), body(std::move(b)) {}
};

class SwitchNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> condition;
    std::vector<SwitchCaseNode> cases;
    std::unique_ptr<BlockNode> defaultCase;
    
    SwitchNode(std::unique_ptr<ASTNode> cond)
        : condition(std::move(cond)), defaultCase(nullptr) {}
    
    void addCase(std::unique_ptr<ASTNode> value, std::unique_ptr<BlockNode> body) {
        cases.emplace_back(std::move(value), std::move(body));
    }
    
    void setDefault(std::unique_ptr<BlockNode> body) {
        defaultCase = std::move(body);
    }
    
    void accept(ASTVisitor& visitor) override;
};

// Do-While Loop
class DoWhileNode : public ASTNode {
public:
    std::unique_ptr<BlockNode> body;
    std::unique_ptr<ASTNode> condition;
    
    DoWhileNode(std::unique_ptr<BlockNode> b, std::unique_ptr<ASTNode> cond)
        : body(std::move(b)), condition(std::move(cond)) {}
    void accept(ASTVisitor& visitor) override;
};

// Enum Declaration
class EnumNode : public ASTNode {
public:
    std::string name;
    std::vector<std::string> values;
    
    EnumNode(const std::string& n) : name(n) {}
    void addValue(const std::string& val) {
        values.push_back(val);
    }
    void accept(ASTVisitor& visitor) override;
};

// Struct/Record Declaration
struct StructField {
    std::string type;
    std::string name;
    
    StructField(const std::string& t, const std::string& n)
        : type(t), name(n) {}
};

class StructNode : public ASTNode {
public:
    std::string name;
    std::vector<StructField> fields;
    
    StructNode(const std::string& n) : name(n) {}
    void addField(const std::string& type, const std::string& name) {
        fields.emplace_back(type, name);
    }
    void accept(ASTVisitor& visitor) override;
};

// Class Declaration
class ClassNode : public ASTNode {
public:
    std::string name;
    std::vector<StructField> fields;
    std::vector<std::unique_ptr<FunctionDefNode>> methods;
    
    ClassNode(const std::string& n) : name(n) {}
    void addField(const std::string& type, const std::string& name) {
        fields.emplace_back(type, name);
    }
    void addMethod(std::unique_ptr<FunctionDefNode> method) {
        methods.push_back(std::move(method));
    }
    void accept(ASTVisitor& visitor) override;
};

// New Instance (create)
class NewNode : public ASTNode {
public:
    std::string className;
    std::vector<std::unique_ptr<ASTNode>> args;
    
    NewNode(const std::string& name) : className(name) {}
    void addArg(std::unique_ptr<ASTNode> arg) {
        args.push_back(std::move(arg));
    }
    void accept(ASTVisitor& visitor) override;
};

// Member Assignment (obj.field = value)
class MemberAssignNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> object;
    std::string member;
    std::unique_ptr<ASTNode> value;
    
    MemberAssignNode(std::unique_ptr<ASTNode> obj, const std::string& mem, std::unique_ptr<ASTNode> val)
        : object(std::move(obj)), member(mem), value(std::move(val)) {}
    void accept(ASTVisitor& visitor) override;
};

// Pointer/Reference operations
class PointerNode : public ASTNode {
public:
    std::string name;
    bool isReference;
    
    PointerNode(const std::string& n, bool ref = false)
        : name(n), isReference(ref) {}
    void accept(ASTVisitor& visitor) override;
};

class DereferenceNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> pointer;
    
    DereferenceNode(std::unique_ptr<ASTNode> ptr)
        : pointer(std::move(ptr)) {}
    void accept(ASTVisitor& visitor) override;
};

// String concatenation
class StringConcatNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> left;
    std::unique_ptr<ASTNode> right;
    
    StringConcatNode(std::unique_ptr<ASTNode> l, std::unique_ptr<ASTNode> r)
        : left(std::move(l)), right(std::move(r)) {}
    void accept(ASTVisitor& visitor) override;
};

// Module/Import
class ImportNode : public ASTNode {
public:
    std::string moduleName;
    std::vector<std::string> imports;
    bool importAll;
    
    ImportNode(const std::string& mod, bool all = false)
        : moduleName(mod), importAll(all) {}
    void addImport(const std::string& name) {
        imports.push_back(name);
    }
    void accept(ASTVisitor& visitor) override;
};

class ExportNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> declaration;
    
    ExportNode(std::unique_ptr<ASTNode> decl)
        : declaration(std::move(decl)) {}
    void accept(ASTVisitor& visitor) override;
};

// Generic/Template function
class GenericFunctionNode : public FunctionDefNode {
public:
    std::vector<std::string> templateParams;
    
    GenericFunctionNode(const std::string& ret, const std::string& n,
                       std::vector<Parameter> p, std::unique_ptr<BlockNode> b,
                       std::vector<std::string> tParams)
        : FunctionDefNode(ret, n, std::move(p), std::move(b)),
          templateParams(std::move(tParams)) {}
};

// Interface
class InterfaceNode : public ASTNode {
public:
    std::string name;
    std::vector<std::unique_ptr<FunctionDefNode>> methods;
    
    InterfaceNode(const std::string& n) : name(n) {}
    void addMethod(std::unique_ptr<FunctionDefNode> method) {
        methods.push_back(std::move(method));
    }
    void accept(ASTVisitor& visitor) override;
};

// Async function
class AsyncFunctionDefNode : public FunctionDefNode {
public:
    AsyncFunctionDefNode(const std::string& ret, const std::string& n,
                     std::vector<Parameter> p, std::unique_ptr<BlockNode> b)
        : FunctionDefNode(ret, n, std::move(p), std::move(b)) {}
};

// Await expression
class AwaitNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> expression;
    
    AwaitNode(std::unique_ptr<ASTNode> expr)
        : expression(std::move(expr)) {}
    void accept(ASTVisitor& visitor) override;
};

// Try-Catch
class TryCatchNode : public ASTNode {
public:
    std::unique_ptr<BlockNode> tryBlock;
    std::string exceptionVar;
    std::unique_ptr<BlockNode> catchBlock;
    std::unique_ptr<BlockNode> finallyBlock;
    
    TryCatchNode(std::unique_ptr<BlockNode> tryB, const std::string& var,
                 std::unique_ptr<BlockNode> catchB,
                 std::unique_ptr<BlockNode> finallyB = nullptr)
        : tryBlock(std::move(tryB)), exceptionVar(var),
          catchBlock(std::move(catchB)), finallyBlock(std::move(finallyB)) {}
    void accept(ASTVisitor& visitor) override;
};

// Pragma Directive (optimization hints)
class PragmaNode : public ASTNode {
public:
    std::string pragmaType;  // "optimize", "vectorize", "parallel", etc.
    std::vector<std::string> args;
    
    PragmaNode(const std::string& type) : pragmaType(type) {}
    void addArg(const std::string& arg) {
        args.push_back(arg);
    }
    void accept(ASTVisitor& visitor) override;
};

// Function with optimization attributes
class OptimizedFunctionDefNode : public FunctionDefNode {
public:
    bool enableInline = false;
    bool enableVectorize = false;
    bool enableProfile = false;
    bool enableParallel = false;
    bool enableSIMD = false;
    
    OptimizedFunctionDefNode(const std::string& ret, const std::string& n,
                             std::vector<Parameter> p, std::unique_ptr<BlockNode> b)
        : FunctionDefNode(ret, n, std::move(p), std::move(b)) {}
};

// Program (root node)
class ProgramNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;
    
    ProgramNode() {}
    void addStatement(std::unique_ptr<ASTNode> stmt) {
        statements.push_back(std::move(stmt));
    }
    void accept(ASTVisitor& visitor) override;
};

// Visitor Pattern
class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;
    virtual void visit(NumberNode& node) = 0;
    virtual void visit(StringNode& node) = 0;
    virtual void visit(BoolNode& node) = 0;
    virtual void visit(NullNode& node) = 0;
    virtual void visit(IdentifierNode& node) = 0;
    virtual void visit(BinaryOpNode& node) = 0;
    virtual void visit(UnaryOpNode& node) = 0;
    virtual void visit(VarDeclNode& node) = 0;
    virtual void visit(AssignNode& node) = 0;
    virtual void visit(BlockNode& node) = 0;
    virtual void visit(IfNode& node) = 0;
    virtual void visit(WhileNode& node) = 0;
    virtual void visit(ForNode& node) = 0;
    virtual void visit(FunctionDefNode& node) = 0;
    virtual void visit(FunctionCallNode& node) = 0;
    virtual void visit(ReturnNode& node) = 0;
    virtual void visit(PrintNode& node) = 0;
    virtual void visit(ArrayNode& node) = 0;
    virtual void visit(MemberAccessNode& node) = 0;
    virtual void visit(ArrayIndexNode& node) = 0;
    virtual void visit(ArrayIndexAssignNode& node) = 0;
    virtual void visit(BreakNode& node) = 0;
    virtual void visit(ContinueNode& node) = 0;
    virtual void visit(CompoundAssignNode& node) = 0;
    virtual void visit(TernaryNode& node) = 0;
    virtual void visit(IncrementNode& node) = 0;
    virtual void visit(SwitchNode& node) = 0;
    virtual void visit(DoWhileNode& node) = 0;
    virtual void visit(EnumNode& node) = 0;
    virtual void visit(StructNode& node) = 0;
    virtual void visit(ClassNode& node) = 0;
    virtual void visit(NewNode& node) = 0;
    virtual void visit(MemberAssignNode& node) = 0;
    virtual void visit(PointerNode& node) = 0;
    virtual void visit(DereferenceNode& node) = 0;
    virtual void visit(StringConcatNode& node) = 0;
    virtual void visit(ImportNode& node) = 0;
    virtual void visit(ExportNode& node) = 0;
    virtual void visit(InterfaceNode& node) = 0;
    virtual void visit(AwaitNode& node) = 0;
    virtual void visit(TryCatchNode& node) = 0;
    virtual void visit(PragmaNode& node) = 0;
    virtual void visit(ProgramNode& node) = 0;
};

// Implement accept methods
inline void NumberNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void StringNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void BoolNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void NullNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void IdentifierNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void BinaryOpNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void UnaryOpNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void VarDeclNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void AssignNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void BlockNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void IfNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void WhileNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ForNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void FunctionDefNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void FunctionCallNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ReturnNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void PrintNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ArrayNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void MemberAccessNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ArrayIndexNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ArrayIndexAssignNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void BreakNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ContinueNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void CompoundAssignNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void TernaryNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void IncrementNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void SwitchNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void DoWhileNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void EnumNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void StructNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ClassNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void NewNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void MemberAssignNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void PointerNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void DereferenceNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void StringConcatNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ImportNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ExportNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void InterfaceNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void AwaitNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void TryCatchNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void PragmaNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }
inline void ProgramNode::accept(ASTVisitor& visitor) { visitor.visit(*this); }

} // namespace vplus

#endif // VPLUS_AST_H
