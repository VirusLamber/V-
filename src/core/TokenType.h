#ifndef VPLUS_TOKENTYPE_H
#define VPLUS_TOKENTYPE_H

#include <string>
#include <unordered_map>

namespace vplus {

enum class TokenType {
    // Типы данных
    INT, FLOAT, STRING_TYPE, BOOL, VOID, AUTO,
    
    // ООП
    CLASS, STRUCT, INTERFACE, ENUM, NEW, THIS, SUPER,
    PUBLIC, PRIVATE, PROTECTED, STATIC, VIRTUAL, OVERRIDE, ABSTRACT,
    
    // Управление потоком
    IF, ELSE, WHILE, FOR, DO, SWITCH, CASE, DEFAULT,
    BREAK, CONTINUE, RETURN,
    
    // Функции и модули
    FUNCTION, LAMBDA, IMPORT, FROM, EXPORT, NAMESPACE,
    
    // Обработка ошибок
    TRY, CATCH, FINALLY, THROW,
    
    // Асинхронность
    ASYNC, AWAIT,
    
    // Оптимизации и прагмы
    PRAGMA, OPTIMIZE, VECTORIZE, INLINE_KW, NOINLINE, PROFILE,
    SIMD, UNROLL, PARALLEL_FOR, GPU, CUDA, OPENCL, CACHE, PREFETCH,
    ALIGNED, KERNEL, SHARED_MEM, GLOBAL_MEM,
    
    // Другие ключевые слова
    CONST, LET, VAR, NULL_TYPE, TRUE, FALSE,
    TYPEOF, INSTANCEOF, IN, AS, IS,
    
    // Литералы
    NUMBER, STRING, IDENTIFIER,
    
    // Операторы арифметические
    PLUS, MINUS, MULTIPLY, DIVIDE, MODULO, POWER,
    
    // Операторы присваивания
    ASSIGN, PLUS_ASSIGN, MINUS_ASSIGN, MULTIPLY_ASSIGN,
    DIVIDE_ASSIGN, MODULO_ASSIGN,
    
    // Операторы сравнения
    EQUAL, NOT_EQUAL, LESS, GREATER, LESS_EQUAL, GREATER_EQUAL,
    
    // Логические операторы
    AND, OR, NOT,
    
    // Битовые операторы
    BIT_AND, BIT_OR, BIT_XOR, BIT_NOT, LEFT_SHIFT, RIGHT_SHIFT,
    
    // Инкремент/декремент
    INCREMENT, DECREMENT,
    
    // Разделители
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    SEMICOLON, COMMA, DOT, COLON, QUESTION, ARROW,
    
    // Специальные
    EOF_TOKEN, NEWLINE, COMMENT
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
    
    Token(TokenType t, const std::string& v, int l, int c)
        : type(t), value(v), line(l), column(c) {}
};

// Карта ключевых слов
inline const std::unordered_map<std::string, TokenType>& getKeywords() {
    static std::unordered_map<std::string, TokenType> keywords = {
        // Типы данных
        {"int", TokenType::INT},
        {"float", TokenType::FLOAT},
        {"str", TokenType::STRING_TYPE},
        {"bool", TokenType::BOOL},
        {"void", TokenType::VOID},
        {"any", TokenType::AUTO},
        
        // ООП
        {"blueprint", TokenType::CLASS},
        {"record", TokenType::STRUCT},
        {"contract", TokenType::INTERFACE},
        {"choice", TokenType::ENUM},
        {"create", TokenType::NEW},
        {"self", TokenType::THIS},
        {"parent", TokenType::SUPER},
        
        // Модификаторы доступа (римские цифры)
        {"I", TokenType::PUBLIC},
        {"II", TokenType::PRIVATE},
        {"III", TokenType::PROTECTED},
        
        // Другие ООП
        {"shared", TokenType::STATIC},
        {"dynamic", TokenType::VIRTUAL},
        {"replace", TokenType::OVERRIDE},
        {"idea", TokenType::ABSTRACT},
        
        // Управление потоком
        {"if", TokenType::IF},
        {"else", TokenType::ELSE},
        {"while", TokenType::WHILE},
        {"for", TokenType::FOR},
        {"do", TokenType::DO},
        {"match", TokenType::SWITCH},
        {"when", TokenType::CASE},
        {"other", TokenType::DEFAULT},
        {"stop", TokenType::BREAK},
        {"next", TokenType::CONTINUE},
        {"give", TokenType::RETURN},
        
        // Функции и модули
        {"func", TokenType::FUNCTION},
        {"use", TokenType::IMPORT},
        {"part", TokenType::FROM},
        {"share", TokenType::EXPORT},
        {"space", TokenType::NAMESPACE},
        
        // Обработка ошибок
        {"try", TokenType::TRY},
        {"capture", TokenType::CATCH},
        {"always", TokenType::FINALLY},
        {"error", TokenType::THROW},
        
        // Асинхронность
        {"parallel", TokenType::ASYNC},
        {"wait", TokenType::AWAIT},
        
        // Оптимизации
        {"pragma", TokenType::PRAGMA},
        {"optimize", TokenType::OPTIMIZE},
        {"vectorize", TokenType::VECTORIZE},
        {"inline", TokenType::INLINE_KW},
        {"noinline", TokenType::NOINLINE},
        {"profile", TokenType::PROFILE},
        {"simd", TokenType::SIMD},
        {"unroll", TokenType::UNROLL},
        {"gpu", TokenType::GPU},
        {"cuda", TokenType::CUDA},
        {"opencl", TokenType::OPENCL},
        {"cache", TokenType::CACHE},
        {"prefetch", TokenType::PREFETCH},
        {"aligned", TokenType::ALIGNED},
        {"kernel", TokenType::KERNEL},
        {"shared", TokenType::SHARED_MEM},
        {"global", TokenType::GLOBAL_MEM},
        
        // Другие
        {"fixed", TokenType::CONST},
        {"mutable", TokenType::LET},
        {"var", TokenType::VAR},
        {"nothing", TokenType::NULL_TYPE},
        {"yes", TokenType::TRUE},
        {"no", TokenType::FALSE},
        {"type", TokenType::TYPEOF},
        {"instanceof", TokenType::INSTANCEOF},
        {"in", TokenType::IN},
        {"as", TokenType::AS},
        {"is", TokenType::IS}
    };
    return keywords;
}

inline std::string tokenTypeToString(TokenType type) {
    switch(type) {
        case TokenType::INT: return "INT";
        case TokenType::FLOAT: return "FLOAT";
        case TokenType::STRING_TYPE: return "STRING_TYPE";
        case TokenType::IDENTIFIER: return "IDENTIFIER";
        case TokenType::NUMBER: return "NUMBER";
        case TokenType::STRING: return "STRING";
        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::EOF_TOKEN: return "EOF";
        default: return "UNKNOWN";
    }
}

} // namespace vplus

#endif // VPLUS_TOKENTYPE_H
