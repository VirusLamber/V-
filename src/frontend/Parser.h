#ifndef VPLUS_PARSER_H
#define VPLUS_PARSER_H

#include "../core/AST.h"
#include "../core/TokenType.h"
#include <vector>
#include <stdexcept>
#include <sstream>
#include <iostream>

namespace vplus {

// Error reporting with context
class CompilerError {
public:
    std::string message;
    std::string filename;
    int line;
    int column;
    std::string lineContent;
    std::string errorType;
    
    CompilerError(const std::string& msg, const std::string& file, 
                  int l, int c, const std::string& content = "",
                  const std::string& type = "Error")
        : message(msg), filename(file), line(l), column(c), 
          lineContent(content), errorType(type) {}
    
    void print() const {
        // Color codes for Windows
        std::cerr << "\n";
        std::cerr << errorType << " in " << filename << ":" << line << ":" << column << "\n";
        std::cerr << "  " << message << "\n";
        
        if (!lineContent.empty()) {
            std::cerr << "\n";
            std::cerr << "  " << line << " | " << lineContent << "\n";
            std::cerr << "      ";
            for (int i = 0; i < column - 1; i++) std::cerr << " ";
            std::cerr << "^\n";
        }
        std::cerr << "\n";
    }
};

// Warning system
class CompilerWarning {
public:
    std::string message;
    std::string filename;
    int line;
    
    CompilerWarning(const std::string& msg, const std::string& file, int l)
        : message(msg), filename(file), line(l) {}
    
    void print() const {
        std::cerr << "Warning in " << filename << ":" << line << "\n";
        std::cerr << "  " << message << "\n\n";
    }
};

class Parser {
private:
    std::vector<Token> tokens;
    size_t pos;
    std::string sourceCode;
    std::string filename;
    std::vector<CompilerWarning> warnings;
    
    std::string getLineContent(int lineNum) const {
        std::istringstream stream(sourceCode);
        std::string line;
        int currentLine = 1;
        while (std::getline(stream, line)) {
            if (currentLine == lineNum) {
                return line;
            }
            currentLine++;
        }
        return "";
    }
    
    void error(const std::string& msg) {
        const Token& tok = current();
        std::string lineContent = getLineContent(tok.line);
        CompilerError err(msg, filename, tok.line, tok.column, lineContent);
        err.print();
        throw std::runtime_error(msg);
    }
    
    void warning(const std::string& msg) {
        const Token& tok = current();
        warnings.emplace_back(msg, filename, tok.line);
    }
    
    const Token& current() const {
        if (pos >= tokens.size()) return tokens.back();
        return tokens[pos];
    }
    
    const Token& peek(int offset = 1) const {
        if (pos + offset >= tokens.size()) return tokens.back();
        return tokens[pos + offset];
    }
    
    void advance() {
        if (pos < tokens.size()) pos++;
    }
    
    bool match(TokenType type) const {
        return current().type == type;
    }
    
    void expect(TokenType type, const std::string& msg = "") {
        if (!match(type)) {
            std::string errorMsg = msg.empty() ? 
                "Expected token" : msg;
            error(errorMsg);
        }
        advance();
    }
    
    std::unique_ptr<ASTNode> parsePrimary() {
        // Number
        if (match(TokenType::NUMBER)) {
            double value = std::stod(current().value);
            advance();
            return std::make_unique<NumberNode>(value);
        }
        
        // String
        if (match(TokenType::STRING)) {
            std::string value = current().value;
            advance();
            return std::make_unique<StringNode>(value);
        }
        
        // Boolean
        if (match(TokenType::TRUE)) {
            advance();
            return std::make_unique<BoolNode>(true);
        }
        if (match(TokenType::FALSE)) {
            advance();
            return std::make_unique<BoolNode>(false);
        }
        
        // Null
        if (match(TokenType::NULL_TYPE)) {
            advance();
            return std::make_unique<NullNode>();
        }
        
        // Create (new instance)
        if (match(TokenType::NEW)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected class name after 'create'");
            }
            std::string className = current().value;
            advance();
            
            expect(TokenType::LPAREN);
            auto newNode = std::make_unique<NewNode>(className);
            
            if (!match(TokenType::RPAREN)) {
                newNode->addArg(parseExpression());
                while (match(TokenType::COMMA)) {
                    advance();
                    newNode->addArg(parseExpression());
                }
            }
            expect(TokenType::RPAREN);
            return newNode;
        }
        
        // Identifier or function call
        if (match(TokenType::IDENTIFIER)) {
            std::string name = current().value;
            advance();
            
            // Function call
            if (match(TokenType::LPAREN)) {
                advance();
                auto call = std::make_unique<FunctionCallNode>(name);
                
                if (!match(TokenType::RPAREN)) {
                    call->addArg(parseExpression());
                    while (match(TokenType::COMMA)) {
                        advance();
                        call->addArg(parseExpression());
                    }
                }
                expect(TokenType::RPAREN);
                return call;
            }
            
            return std::make_unique<IdentifierNode>(name);
        }
        
        // Await expression
        if (match(TokenType::AWAIT)) {
            advance();
            auto expr = parseExpression();
            return std::make_unique<AwaitNode>(std::move(expr));
        }
        
        // Parenthesized expression
        if (match(TokenType::LPAREN)) {
            advance();
            auto expr = parseExpression();
            expect(TokenType::RPAREN);
            return expr;
        }
        
        // Array literal
        if (match(TokenType::LBRACKET)) {
            advance();
            auto arr = std::make_unique<ArrayNode>();
            
            if (!match(TokenType::RBRACKET)) {
                arr->addElement(parseExpression());
                while (match(TokenType::COMMA)) {
                    advance();
                    arr->addElement(parseExpression());
                }
            }
            expect(TokenType::RBRACKET);
            return arr;
        }
        
        // Address-of operator (&)
        if (match(TokenType::BIT_AND)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected identifier after &");
            }
            std::string name = current().value;
            advance();
            return std::make_unique<PointerNode>(name, false);
        }
        
        // Dereference operator (*)
        if (match(TokenType::MULTIPLY)) {
            advance();
            auto expr = parsePrimary();
            return std::make_unique<DereferenceNode>(std::move(expr));
        }
        
        throw std::runtime_error("Unexpected token in expression");
    }
    
    std::unique_ptr<ASTNode> parsePostfix() {
        auto expr = parsePrimary();
        
        while (true) {
            // Postfix increment/decrement
            if (match(TokenType::INCREMENT) || match(TokenType::DECREMENT)) {
                bool isIncrement = match(TokenType::INCREMENT);
                advance();
                
                if (auto* ident = dynamic_cast<IdentifierNode*>(expr.get())) {
                    return std::make_unique<IncrementNode>(ident->name, false, isIncrement);
                }
                throw std::runtime_error("++ and -- can only be used with identifiers");
            }
            // Array indexing
            else if (match(TokenType::LBRACKET)) {
                advance();
                auto index = parseExpression();
                expect(TokenType::RBRACKET);
                expr = std::make_unique<ArrayIndexNode>(std::move(expr), std::move(index));
            }
            // Member access
            else if (match(TokenType::DOT)) {
                advance();
                if (!match(TokenType::IDENTIFIER)) {
                    throw std::runtime_error("Expected identifier after '.'");
                }
                std::string member = current().value;
                advance();
                
                // Check for method call
                if (match(TokenType::LPAREN)) {
                    advance();
                    auto call = std::make_unique<FunctionCallNode>(member);
                    
                    if (!match(TokenType::RPAREN)) {
                        call->addArg(parseExpression());
                        while (match(TokenType::COMMA)) {
                            advance();
                            call->addArg(parseExpression());
                        }
                    }
                    expect(TokenType::RPAREN);
                    
                    expr = std::make_unique<MemberAccessNode>(std::move(expr), member);
                } else {
                    expr = std::make_unique<MemberAccessNode>(std::move(expr), member);
                }
            }
            else {
                break;
            }
        }
        
        return expr;
    }
    
    std::unique_ptr<ASTNode> parseUnary() {
        // Prefix increment/decrement
        if (match(TokenType::INCREMENT) || match(TokenType::DECREMENT)) {
            bool isIncrement = match(TokenType::INCREMENT);
            advance();
            
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected identifier after ++/--");
            }
            std::string name = current().value;
            advance();
            
            return std::make_unique<IncrementNode>(name, true, isIncrement);
        }
        
        if (match(TokenType::MINUS) || match(TokenType::NOT) || match(TokenType::BIT_NOT)) {
            TokenType op = current().type;
            advance();
            return std::make_unique<UnaryOpNode>(op, parseUnary());
        }
        return parsePostfix();
    }
    
    std::unique_ptr<ASTNode> parseMultiplicative() {
        auto left = parseUnary();
        
        while (match(TokenType::MULTIPLY) || match(TokenType::DIVIDE) || match(TokenType::MODULO)) {
            TokenType op = current().type;
            advance();
            auto right = parseUnary();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseAdditive() {
        auto left = parseMultiplicative();
        
        while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
            TokenType op = current().type;
            advance();
            auto right = parseMultiplicative();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseBitShift() {
        auto left = parseAdditive();
        
        while (match(TokenType::LEFT_SHIFT) || match(TokenType::RIGHT_SHIFT)) {
            TokenType op = current().type;
            advance();
            auto right = parseAdditive();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseComparison() {
        auto left = parseBitShift();
        
        while (match(TokenType::LESS) || match(TokenType::GREATER) || 
               match(TokenType::LESS_EQUAL) || match(TokenType::GREATER_EQUAL)) {
            TokenType op = current().type;
            advance();
            auto right = parseBitShift();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseEquality() {
        auto left = parseComparison();
        
        while (match(TokenType::EQUAL) || match(TokenType::NOT_EQUAL)) {
            TokenType op = current().type;
            advance();
            auto right = parseComparison();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseBitAnd() {
        auto left = parseEquality();
        
        while (match(TokenType::BIT_AND)) {
            TokenType op = current().type;
            advance();
            auto right = parseEquality();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseBitXor() {
        auto left = parseBitAnd();
        
        while (match(TokenType::BIT_XOR)) {
            TokenType op = current().type;
            advance();
            auto right = parseBitAnd();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseBitOr() {
        auto left = parseBitXor();
        
        while (match(TokenType::BIT_OR)) {
            TokenType op = current().type;
            advance();
            auto right = parseBitXor();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseLogicalAnd() {
        auto left = parseBitOr();
        
        while (match(TokenType::AND)) {
            TokenType op = current().type;
            advance();
            auto right = parseBitOr();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseLogicalOr() {
        auto left = parseLogicalAnd();
        
        while (match(TokenType::OR)) {
            TokenType op = current().type;
            advance();
            auto right = parseLogicalAnd();
            left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
        }
        
        return left;
    }
    
    std::unique_ptr<ASTNode> parseExpression() {
        auto expr = parseLogicalOr();
        
        // Ternary operator (condition ? true_val : false_val)
        if (match(TokenType::QUESTION)) {
            advance();
            auto trueVal = parseExpression();
            expect(TokenType::COLON);
            auto falseVal = parseExpression();
            return std::make_unique<TernaryNode>(std::move(expr), std::move(trueVal), std::move(falseVal));
        }
        
        return expr;
    }
    
    std::unique_ptr<BlockNode> parseBlock() {
        expect(TokenType::LBRACE);
        auto block = std::make_unique<BlockNode>();
        
        while (!match(TokenType::RBRACE) && !match(TokenType::EOF_TOKEN)) {
            block->addStatement(parseStatement());
        }
        
        expect(TokenType::RBRACE);
        return block;
    }
    
    std::unique_ptr<ASTNode> parseStatement() {
        // Import statement
        if (match(TokenType::IMPORT)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected module name after 'use'");
            }
            std::string moduleName = current().value;
            advance();
            
            auto importNode = std::make_unique<ImportNode>(moduleName);
            
            if (match(TokenType::FROM)) {
                advance();
                if (!match(TokenType::IDENTIFIER)) {
                    throw std::runtime_error("Expected import name");
                }
                importNode->addImport(current().value);
                advance();
                
                while (match(TokenType::COMMA)) {
                    advance();
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected import name");
                    }
                    importNode->addImport(current().value);
                    advance();
                }
            }
            
            expect(TokenType::SEMICOLON);
            return importNode;
        }
        
        // Export statement
        if (match(TokenType::EXPORT)) {
            advance();
            auto decl = parseStatement();
            return std::make_unique<ExportNode>(std::move(decl));
        }
        
        // Interface declaration
        if (match(TokenType::INTERFACE)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected interface name");
            }
            std::string name = current().value;
            advance();
            
            expect(TokenType::LBRACE);
            auto interfaceNode = std::make_unique<InterfaceNode>(name);
            
            while (!match(TokenType::RBRACE) && !match(TokenType::EOF_TOKEN)) {
                if (match(TokenType::FUNCTION)) {
                    advance();
                    
                    std::string returnType = "void";
                    if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                        match(TokenType::STRING_TYPE) || match(TokenType::BOOL) || 
                        match(TokenType::VOID)) {
                        returnType = current().value;
                        advance();
                    }
                    
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected method name");
                    }
                    std::string methodName = current().value;
                    advance();
                    
                    expect(TokenType::LPAREN);
                    std::vector<Parameter> params;
                    
                    if (!match(TokenType::RPAREN)) {
                        do {
                            if (match(TokenType::COMMA)) advance();
                            
                            std::string paramType = "any";
                            if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                                match(TokenType::STRING_TYPE) || match(TokenType::BOOL)) {
                                paramType = current().value;
                                advance();
                            }
                            
                            if (!match(TokenType::IDENTIFIER)) {
                                throw std::runtime_error("Expected parameter name");
                            }
                            std::string paramName = current().value;
                            advance();
                            
                            params.emplace_back(paramType, paramName);
                        } while (match(TokenType::COMMA));
                    }
                    
                    expect(TokenType::RPAREN);
                    expect(TokenType::SEMICOLON);
                    
                    auto emptyBody = std::make_unique<BlockNode>();
                    interfaceNode->addMethod(std::make_unique<FunctionDefNode>(
                        returnType, methodName, std::move(params), std::move(emptyBody)));
                }
            }
            
            expect(TokenType::RBRACE);
            return interfaceNode;
        }
        
        // Try-Catch statement
        if (match(TokenType::TRY)) {
            advance();
            auto tryBlock = parseBlock();
            
            expect(TokenType::CATCH);
            expect(TokenType::LPAREN);
            
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected exception variable");
            }
            std::string exceptionVar = current().value;
            advance();
            
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected exception variable name");
            }
            std::string varName = current().value;
            advance();
            
            expect(TokenType::RPAREN);
            auto catchBlock = parseBlock();
            
            std::unique_ptr<BlockNode> finallyBlock = nullptr;
            if (match(TokenType::FINALLY)) {
                advance();
                finallyBlock = parseBlock();
            }
            
            return std::make_unique<TryCatchNode>(std::move(tryBlock), varName,
                                                  std::move(catchBlock), std::move(finallyBlock));
        }
        
        // Function definition (including async)
        if (match(TokenType::FUNCTION) || match(TokenType::ASYNC)) {
            bool isAsync = match(TokenType::ASYNC);
            advance();
            
            // Check for generic/template parameters
            std::vector<std::string> templateParams;
            if (match(TokenType::LESS)) {
                advance();
                if (!match(TokenType::IDENTIFIER)) {
                    throw std::runtime_error("Expected template parameter");
                }
                templateParams.push_back(current().value);
                advance();
                
                while (match(TokenType::COMMA)) {
                    advance();
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected template parameter");
                    }
                    templateParams.push_back(current().value);
                    advance();
                }
                
                expect(TokenType::GREATER);
            }
            
            // Return type
            std::string returnType = "void";
            if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                match(TokenType::STRING_TYPE) || match(TokenType::BOOL) || 
                match(TokenType::VOID) || match(TokenType::AUTO)) {
                returnType = current().value;
                advance();
            }
            
            // Function name
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected function name");
            }
            std::string name = current().value;
            advance();
            
            // Parameters
            expect(TokenType::LPAREN);
            std::vector<Parameter> params;
            
            if (!match(TokenType::RPAREN)) {
                do {
                    if (match(TokenType::COMMA)) advance();
                    
                    std::string paramType = "any";
                    if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                        match(TokenType::STRING_TYPE) || match(TokenType::BOOL) || match(TokenType::AUTO)) {
                        paramType = current().value;
                        advance();
                    }
                    
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected parameter name");
                    }
                    std::string paramName = current().value;
                    advance();
                    
                    params.emplace_back(paramType, paramName);
                } while (match(TokenType::COMMA));
            }
            
            expect(TokenType::RPAREN);
            auto body = parseBlock();
            
            if (!templateParams.empty()) {
                return std::make_unique<GenericFunctionNode>(
                    returnType, name, std::move(params), std::move(body), std::move(templateParams));
            } else if (isAsync) {
                return std::make_unique<AsyncFunctionDefNode>(
                    returnType, name, std::move(params), std::move(body));
            } else {
                return std::make_unique<FunctionDefNode>(returnType, name, std::move(params), std::move(body));
            }
        }
        
        // Variable declaration (including custom types)
        if (match(TokenType::INT) || match(TokenType::FLOAT) || 
            match(TokenType::STRING_TYPE) || match(TokenType::BOOL) || match(TokenType::AUTO)) {
            std::string type = current().value;
            advance();
            
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected identifier after type");
            }
            std::string name = current().value;
            advance();
            
            // Check for array declaration with size: int arr[100];
            if (match(TokenType::LBRACKET)) {
                advance();
                auto size = parseExpression();
                expect(TokenType::RBRACKET);
                expect(TokenType::SEMICOLON);
                
                // Create array initialization with size
                return std::make_unique<VarDeclNode>(type + "[]", name, std::move(size));
            }
            
            std::unique_ptr<ASTNode> value = nullptr;
            if (match(TokenType::ASSIGN)) {
                advance();
                value = parseExpression();
            }
            
            expect(TokenType::SEMICOLON);
            return std::make_unique<VarDeclNode>(type, name, std::move(value));
        }
        
        // Custom type variable declaration (Point p;)
        if (match(TokenType::IDENTIFIER) && peek().type == TokenType::IDENTIFIER) {
            std::string type = current().value;
            advance();
            std::string name = current().value;
            advance();
            
            std::unique_ptr<ASTNode> value = nullptr;
            if (match(TokenType::ASSIGN)) {
                advance();
                value = parseExpression();
            }
            
            expect(TokenType::SEMICOLON);
            return std::make_unique<VarDeclNode>(type, name, std::move(value));
        }
        
        // If statement
        if (match(TokenType::IF)) {
            advance();
            expect(TokenType::LPAREN);
            auto condition = parseExpression();
            expect(TokenType::RPAREN);
            auto thenBlock = parseBlock();
            
            std::unique_ptr<BlockNode> elseBlock = nullptr;
            if (match(TokenType::ELSE)) {
                advance();
                elseBlock = parseBlock();
            }
            
            return std::make_unique<IfNode>(std::move(condition), std::move(thenBlock), std::move(elseBlock));
        }
        
        // While loop
        if (match(TokenType::WHILE)) {
            advance();
            expect(TokenType::LPAREN);
            auto condition = parseExpression();
            expect(TokenType::RPAREN);
            auto body = parseBlock();
            
            return std::make_unique<WhileNode>(std::move(condition), std::move(body));
        }
        
        // For loop
        if (match(TokenType::FOR)) {
            advance();
            expect(TokenType::LPAREN);
            
            // Init
            std::unique_ptr<ASTNode> init = nullptr;
            if (!match(TokenType::SEMICOLON)) {
                if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                    match(TokenType::STRING_TYPE) || match(TokenType::BOOL) || match(TokenType::AUTO)) {
                    std::string type = current().value;
                    advance();
                    
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected identifier in for loop");
                    }
                    std::string name = current().value;
                    advance();
                    
                    std::unique_ptr<ASTNode> value = nullptr;
                    if (match(TokenType::ASSIGN)) {
                        advance();
                        value = parseExpression();
                    }
                    
                    init = std::make_unique<VarDeclNode>(type, name, std::move(value));
                }
            }
            expect(TokenType::SEMICOLON);
            
            // Condition
            std::unique_ptr<ASTNode> condition = nullptr;
            if (!match(TokenType::SEMICOLON)) {
                condition = parseExpression();
            }
            expect(TokenType::SEMICOLON);
            
            // Increment
            std::unique_ptr<ASTNode> increment = nullptr;
            if (!match(TokenType::RPAREN)) {
                auto expr = parseExpression();
                if (match(TokenType::ASSIGN)) {
                    if (auto* ident = dynamic_cast<IdentifierNode*>(expr.get())) {
                        std::string name = ident->name;
                        advance();
                        auto value = parseExpression();
                        increment = std::make_unique<AssignNode>(name, std::move(value));
                    }
                } else if (match(TokenType::INCREMENT)) {
                    if (auto* ident = dynamic_cast<IdentifierNode*>(expr.get())) {
                        advance();
                        // i++ -> i = i + 1
                        auto one = std::make_unique<NumberNode>(1);
                        auto identCopy = std::make_unique<IdentifierNode>(ident->name);
                        auto add = std::make_unique<BinaryOpNode>(std::move(identCopy), TokenType::PLUS, std::move(one));
                        increment = std::make_unique<AssignNode>(ident->name, std::move(add));
                    }
                } else {
                    increment = std::move(expr);
                }
            }
            
            expect(TokenType::RPAREN);
            auto body = parseBlock();
            
            return std::make_unique<ForNode>(std::move(init), std::move(condition), std::move(increment), std::move(body));
        }
        
        // Return statement
        if (match(TokenType::RETURN)) {
            advance();
            std::unique_ptr<ASTNode> value = nullptr;
            if (!match(TokenType::SEMICOLON)) {
                value = parseExpression();
            }
            expect(TokenType::SEMICOLON);
            return std::make_unique<ReturnNode>(std::move(value));
        }
        
        // Break statement
        if (match(TokenType::BREAK)) {
            advance();
            expect(TokenType::SEMICOLON);
            return std::make_unique<BreakNode>();
        }
        
        // Continue statement
        if (match(TokenType::CONTINUE)) {
            advance();
            expect(TokenType::SEMICOLON);
            return std::make_unique<ContinueNode>();
        }
        
        // Switch/Match statement
        if (match(TokenType::SWITCH)) {
            advance();
            expect(TokenType::LPAREN);
            auto condition = parseExpression();
            expect(TokenType::RPAREN);
            expect(TokenType::LBRACE);
            
            auto switchNode = std::make_unique<SwitchNode>(std::move(condition));
            
            while (!match(TokenType::RBRACE) && !match(TokenType::EOF_TOKEN)) {
                if (match(TokenType::CASE)) {
                    advance();
                    auto caseValue = parseExpression();
                    expect(TokenType::COLON);
                    
                    auto caseBody = std::make_unique<BlockNode>();
                    while (!match(TokenType::CASE) && !match(TokenType::DEFAULT) && 
                           !match(TokenType::RBRACE) && !match(TokenType::EOF_TOKEN)) {
                        caseBody->addStatement(parseStatement());
                    }
                    
                    switchNode->addCase(std::move(caseValue), std::move(caseBody));
                } else if (match(TokenType::DEFAULT)) {
                    advance();
                    expect(TokenType::COLON);
                    
                    auto defaultBody = std::make_unique<BlockNode>();
                    while (!match(TokenType::CASE) && !match(TokenType::RBRACE) && 
                           !match(TokenType::EOF_TOKEN)) {
                        defaultBody->addStatement(parseStatement());
                    }
                    
                    switchNode->setDefault(std::move(defaultBody));
                } else {
                    throw std::runtime_error("Expected 'when' or 'other' in match statement");
                }
            }
            
            expect(TokenType::RBRACE);
            return switchNode;
        }
        
        // Do-While loop
        if (match(TokenType::DO)) {
            advance();
            auto body = parseBlock();
            expect(TokenType::WHILE);
            expect(TokenType::LPAREN);
            auto condition = parseExpression();
            expect(TokenType::RPAREN);
            expect(TokenType::SEMICOLON);
            
            return std::make_unique<DoWhileNode>(std::move(body), std::move(condition));
        }
        
        // Enum declaration
        if (match(TokenType::ENUM)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected enum name");
            }
            std::string name = current().value;
            advance();
            
            expect(TokenType::LBRACE);
            auto enumNode = std::make_unique<EnumNode>(name);
            
            if (!match(TokenType::RBRACE)) {
                if (!match(TokenType::IDENTIFIER)) {
                    throw std::runtime_error("Expected enum value");
                }
                enumNode->addValue(current().value);
                advance();
                
                while (match(TokenType::COMMA)) {
                    advance();
                    if (match(TokenType::RBRACE)) break;
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected enum value");
                    }
                    enumNode->addValue(current().value);
                    advance();
                }
            }
            
            expect(TokenType::RBRACE);
            return enumNode;
        }
        
        // Struct/Record declaration
        if (match(TokenType::STRUCT)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected struct name");
            }
            std::string name = current().value;
            advance();
            
            expect(TokenType::LBRACE);
            auto structNode = std::make_unique<StructNode>(name);
            
            while (!match(TokenType::RBRACE) && !match(TokenType::EOF_TOKEN)) {
                if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                    match(TokenType::STRING_TYPE) || match(TokenType::BOOL)) {
                    std::string type = current().value;
                    advance();
                    
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected field name");
                    }
                    std::string fieldName = current().value;
                    advance();
                    
                    expect(TokenType::SEMICOLON);
                    structNode->addField(type, fieldName);
                }
            }
            
            expect(TokenType::RBRACE);
            return structNode;
        }
        
        // Class declaration
        if (match(TokenType::CLASS)) {
            advance();
            if (!match(TokenType::IDENTIFIER)) {
                throw std::runtime_error("Expected class name");
            }
            std::string name = current().value;
            advance();
            
            expect(TokenType::LBRACE);
            auto classNode = std::make_unique<ClassNode>(name);
            
            while (!match(TokenType::RBRACE) && !match(TokenType::EOF_TOKEN)) {
                // Field
                if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                    match(TokenType::STRING_TYPE) || match(TokenType::BOOL)) {
                    std::string type = current().value;
                    advance();
                    
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected field name");
                    }
                    std::string fieldName = current().value;
                    advance();
                    
                    expect(TokenType::SEMICOLON);
                    classNode->addField(type, fieldName);
                }
                // Method
                else if (match(TokenType::FUNCTION)) {
                    advance();
                    
                    std::string returnType = "void";
                    if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                        match(TokenType::STRING_TYPE) || match(TokenType::BOOL) || 
                        match(TokenType::VOID)) {
                        returnType = current().value;
                        advance();
                    }
                    
                    if (!match(TokenType::IDENTIFIER)) {
                        throw std::runtime_error("Expected method name");
                    }
                    std::string methodName = current().value;
                    advance();
                    
                    expect(TokenType::LPAREN);
                    std::vector<Parameter> params;
                    
                    if (!match(TokenType::RPAREN)) {
                        do {
                            if (match(TokenType::COMMA)) advance();
                            
                            std::string paramType = "any";
                            if (match(TokenType::INT) || match(TokenType::FLOAT) || 
                                match(TokenType::STRING_TYPE) || match(TokenType::BOOL)) {
                                paramType = current().value;
                                advance();
                            }
                            
                            if (!match(TokenType::IDENTIFIER)) {
                                throw std::runtime_error("Expected parameter name");
                            }
                            std::string paramName = current().value;
                            advance();
                            
                            params.emplace_back(paramType, paramName);
                        } while (match(TokenType::COMMA));
                    }
                    
                    expect(TokenType::RPAREN);
                    auto body = parseBlock();
                    
                    classNode->addMethod(std::make_unique<FunctionDefNode>(
                        returnType, methodName, std::move(params), std::move(body)));
                }
            }
            
            expect(TokenType::RBRACE);
            return classNode;
        }
        
        // Print statement (built-in)
        if (match(TokenType::IDENTIFIER) && current().value == "print") {
            advance();
            expect(TokenType::LPAREN);
            auto print = std::make_unique<PrintNode>();
            
            if (!match(TokenType::RPAREN)) {
                print->addArg(parseExpression());
                while (match(TokenType::COMMA)) {
                    advance();
                    print->addArg(parseExpression());
                }
            }
            
            expect(TokenType::RPAREN);
            expect(TokenType::SEMICOLON);
            return print;
        }
        
        // Assignment or expression statement
        auto expr = parseExpression();
        
        // Member assignment (obj.field = value)
        if (auto* memberAccess = dynamic_cast<MemberAccessNode*>(expr.get())) {
            if (match(TokenType::ASSIGN)) {
                advance();
                auto value = parseExpression();
                expect(TokenType::SEMICOLON);
                auto object = std::move(memberAccess->object);
                std::string member = memberAccess->member;
                return std::make_unique<MemberAssignNode>(std::move(object), member, std::move(value));
            }
        }
        
        // Array index assignment (arr[i] = value)
        if (auto* arrIdx = dynamic_cast<ArrayIndexNode*>(expr.get())) {
            if (match(TokenType::ASSIGN)) {
                advance();
                auto value = parseExpression();
                expect(TokenType::SEMICOLON);
                auto array = std::move(arrIdx->array);
                auto index = std::move(arrIdx->index);
                return std::make_unique<ArrayIndexAssignNode>(std::move(array), std::move(index), std::move(value));
            }
        }
        
        // Regular assignment or compound assignment
        if (match(TokenType::ASSIGN) || match(TokenType::PLUS_ASSIGN) || 
            match(TokenType::MINUS_ASSIGN) || match(TokenType::MULTIPLY_ASSIGN) || 
            match(TokenType::DIVIDE_ASSIGN) || match(TokenType::MODULO_ASSIGN)) {
            
            if (auto* ident = dynamic_cast<IdentifierNode*>(expr.get())) {
                std::string name = ident->name;
                TokenType op = current().type;
                advance();
                auto value = parseExpression();
                expect(TokenType::SEMICOLON);
                
                if (op == TokenType::ASSIGN) {
                    return std::make_unique<AssignNode>(name, std::move(value));
                } else {
                    return std::make_unique<CompoundAssignNode>(name, op, std::move(value));
                }
            }
        }
        
        expect(TokenType::SEMICOLON);
        return expr;
    }

public:
    Parser(const std::vector<Token>& tokens, const std::string& src = "", 
           const std::string& file = "input.vp") 
        : tokens(tokens), pos(0), sourceCode(src), filename(file) {}
    
    std::unique_ptr<ProgramNode> parse() {
        auto program = std::make_unique<ProgramNode>();
        
        try {
            while (!match(TokenType::EOF_TOKEN)) {
                program->addStatement(parseStatement());
            }
            
            // Print warnings
            for (const auto& warn : warnings) {
                warn.print();
            }
            
            if (!warnings.empty()) {
                std::cerr << "Compilation completed with " << warnings.size() 
                         << " warning(s)\n\n";
            }
            
        } catch (const std::exception& e) {
            // Error already printed by error() function
            throw;
        }
        
        return program;
    }
};

} // namespace vplus

#endif // VPLUS_PARSER_H
