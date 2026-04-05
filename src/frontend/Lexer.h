#ifndef VPLUS_LEXER_H
#define VPLUS_LEXER_H

#include "../core/TokenType.h"
#include <vector>
#include <string>
#include <cctype>
#include <stdexcept>

namespace vplus {

class Lexer {
private:
    std::string code;
    std::string filename;
    size_t pos;
    int line;
    int column;
    std::vector<Token> tokens;
    
    char currentChar() const {
        if (pos >= code.length()) return '\0';
        return code[pos];
    }
    
    char peekChar(int offset = 1) const {
        if (pos + offset >= code.length()) return '\0';
        return code[pos + offset];
    }
    
    void advance() {
        if (pos < code.length()) {
            if (code[pos] == '\n') {
                line++;
                column = 1;
            } else {
                column++;
            }
            pos++;
        }
    }
    
    void skipWhitespace() {
        while (currentChar() != '\0' && std::isspace(currentChar())) {
            advance();
        }
    }
    
    void skipComment() {
        if (currentChar() == '/' && peekChar() == '/') {
            while (currentChar() != '\0' && currentChar() != '\n') {
                advance();
            }
        }
        else if (currentChar() == '/' && peekChar() == '*') {
            advance(); // /
            advance(); // *
            while (currentChar() != '\0') {
                if (currentChar() == '*' && peekChar() == '/') {
                    advance(); // *
                    advance(); // /
                    break;
                }
                advance();
            }
        }
    }
    
    Token readNumber() {
        int startLine = line;
        int startCol = column;
        std::string num;
        bool hasDecimal = false;
        
        while (currentChar() != '\0' && (std::isdigit(currentChar()) || currentChar() == '.')) {
            if (currentChar() == '.') {
                if (hasDecimal) break;
                hasDecimal = true;
            }
            num += currentChar();
            advance();
        }
        
        return Token(TokenType::NUMBER, num, startLine, startCol);
    }
    
    Token readString() {
        int startLine = line;
        int startCol = column;
        char quote = currentChar();
        advance(); // Skip opening quote
        
        std::string str;
        while (currentChar() != '\0' && currentChar() != quote) {
            if (currentChar() == '\\') {
                advance();
                switch (currentChar()) {
                    case 'n': str += '\n'; break;
                    case 't': str += '\t'; break;
                    case 'r': str += '\r'; break;
                    case '\\': str += '\\'; break;
                    case '"': str += '"'; break;
                    case '\'': str += '\''; break;
                    default: str += currentChar();
                }
            } else {
                str += currentChar();
            }
            advance();
        }
        
        if (currentChar() == quote) {
            advance(); // Skip closing quote
        }
        
        return Token(TokenType::STRING, str, startLine, startCol);
    }
    
    Token readIdentifier() {
        int startLine = line;
        int startCol = column;
        std::string ident;
        
        while (currentChar() != '\0' && (std::isalnum(currentChar()) || currentChar() == '_')) {
            ident += currentChar();
            advance();
        }
        
        // Check if it's a keyword
        const auto& keywords = getKeywords();
        auto it = keywords.find(ident);
        if (it != keywords.end()) {
            return Token(it->second, ident, startLine, startCol);
        }
        
        return Token(TokenType::IDENTIFIER, ident, startLine, startCol);
    }

public:
    Lexer(const std::string& code, const std::string& filename = "<stdin>")
        : code(code), filename(filename), pos(0), line(1), column(1) {}
    
    std::vector<Token> tokenize() {
        tokens.clear();
        
        while (currentChar() != '\0') {
            skipWhitespace();
            if (currentChar() == '\0') break;
            
            skipComment();
            if (currentChar() == '\0') break;
            
            char ch = currentChar();
            
            // Numbers
            if (std::isdigit(ch)) {
                tokens.push_back(readNumber());
            }
            // Strings
            else if (ch == '"' || ch == '\'') {
                tokens.push_back(readString());
            }
            // Identifiers and keywords
            else if (std::isalpha(ch) || ch == '_') {
                tokens.push_back(readIdentifier());
            }
            // Operators
            else if (ch == '+') {
                if (peekChar() == '+') {
                    tokens.push_back(Token(TokenType::INCREMENT, "++", line, column));
                    advance(); advance();
                } else if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::PLUS_ASSIGN, "+=", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::PLUS, "+", line, column));
                    advance();
                }
            }
            else if (ch == '-') {
                if (peekChar() == '-') {
                    tokens.push_back(Token(TokenType::DECREMENT, "--", line, column));
                    advance(); advance();
                } else if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::MINUS_ASSIGN, "-=", line, column));
                    advance(); advance();
                } else if (peekChar() == '>') {
                    tokens.push_back(Token(TokenType::ARROW, "->", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::MINUS, "-", line, column));
                    advance();
                }
            }
            else if (ch == '*') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::MULTIPLY_ASSIGN, "*=", line, column));
                    advance(); advance();
                } else if (peekChar() == '*') {
                    tokens.push_back(Token(TokenType::POWER, "**", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::MULTIPLY, "*", line, column));
                    advance();
                }
            }
            else if (ch == '/') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::DIVIDE_ASSIGN, "/=", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::DIVIDE, "/", line, column));
                    advance();
                }
            }
            else if (ch == '%') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::MODULO_ASSIGN, "%=", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::MODULO, "%", line, column));
                    advance();
                }
            }
            else if (ch == '=') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::EQUAL, "==", line, column));
                    advance(); advance();
                } else if (peekChar() == '>') {
                    tokens.push_back(Token(TokenType::ARROW, "=>", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::ASSIGN, "=", line, column));
                    advance();
                }
            }
            else if (ch == '!') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::NOT_EQUAL, "!=", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::NOT, "!", line, column));
                    advance();
                }
            }
            else if (ch == '<') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::LESS_EQUAL, "<=", line, column));
                    advance(); advance();
                } else if (peekChar() == '<') {
                    tokens.push_back(Token(TokenType::LEFT_SHIFT, "<<", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::LESS, "<", line, column));
                    advance();
                }
            }
            else if (ch == '>') {
                if (peekChar() == '=') {
                    tokens.push_back(Token(TokenType::GREATER_EQUAL, ">=", line, column));
                    advance(); advance();
                } else if (peekChar() == '>') {
                    tokens.push_back(Token(TokenType::RIGHT_SHIFT, ">>", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::GREATER, ">", line, column));
                    advance();
                }
            }
            else if (ch == '&') {
                if (peekChar() == '&') {
                    tokens.push_back(Token(TokenType::AND, "&&", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::BIT_AND, "&", line, column));
                    advance();
                }
            }
            else if (ch == '|') {
                if (peekChar() == '|') {
                    tokens.push_back(Token(TokenType::OR, "||", line, column));
                    advance(); advance();
                } else {
                    tokens.push_back(Token(TokenType::BIT_OR, "|", line, column));
                    advance();
                }
            }
            else if (ch == '^') {
                tokens.push_back(Token(TokenType::BIT_XOR, "^", line, column));
                advance();
            }
            else if (ch == '~') {
                tokens.push_back(Token(TokenType::BIT_NOT, "~", line, column));
                advance();
            }
            else if (ch == '(') {
                tokens.push_back(Token(TokenType::LPAREN, "(", line, column));
                advance();
            }
            else if (ch == ')') {
                tokens.push_back(Token(TokenType::RPAREN, ")", line, column));
                advance();
            }
            else if (ch == '{') {
                tokens.push_back(Token(TokenType::LBRACE, "{", line, column));
                advance();
            }
            else if (ch == '}') {
                tokens.push_back(Token(TokenType::RBRACE, "}", line, column));
                advance();
            }
            else if (ch == '[') {
                tokens.push_back(Token(TokenType::LBRACKET, "[", line, column));
                advance();
            }
            else if (ch == ']') {
                tokens.push_back(Token(TokenType::RBRACKET, "]", line, column));
                advance();
            }
            else if (ch == ';') {
                tokens.push_back(Token(TokenType::SEMICOLON, ";", line, column));
                advance();
            }
            else if (ch == ',') {
                tokens.push_back(Token(TokenType::COMMA, ",", line, column));
                advance();
            }
            else if (ch == '.') {
                tokens.push_back(Token(TokenType::DOT, ".", line, column));
                advance();
            }
            else if (ch == ':') {
                tokens.push_back(Token(TokenType::COLON, ":", line, column));
                advance();
            }
            else if (ch == '?') {
                tokens.push_back(Token(TokenType::QUESTION, "?", line, column));
                advance();
            }
            else {
                advance(); // Skip unknown character
            }
        }
        
        tokens.push_back(Token(TokenType::EOF_TOKEN, "", line, column));
        return tokens;
    }
};

} // namespace vplus

#endif // VPLUS_LEXER_H
