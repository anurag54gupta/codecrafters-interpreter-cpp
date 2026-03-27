#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
using namespace std;
std::string read_file_contents(const std::string& filename);

enum TokenType {
    // Single-character tokens.
    LEFT_PAREN, RIGHT_PAREN, LEFT_BRACE, RIGHT_BRACE,
    COMMA, DOT, MINUS, PLUS, SEMICOLON, SLASH, STAR,

    // One or two character tokens.
    BANG, BANG_EQUAL,
    EQUAL, EQUAL_EQUAL,
    GREATER, GREATER_EQUAL,
    LESS, LESS_EQUAL,

    // Literals.
    IDENTIFIER, STRING, NUMBER,

    // Keywords (You can add more here as you build out the language)
    AND, CLASS, ELSE, FALSE, FUN, FOR, IF, NIL, OR,
    PRINT, RETURN, SUPER, THIS, TRUE, VAR, WHILE,

    END_OF_FILE
};
string tokenTypeToString(TokenType type) {
    switch (type) {
        case LEFT_PAREN: return "LEFT_PAREN"; case RIGHT_PAREN: return "RIGHT_PAREN";
        case LEFT_BRACE: return "LEFT_BRACE"; case RIGHT_BRACE: return "RIGHT_BRACE";
        case COMMA: return "COMMA"; case DOT: return "DOT";
        case MINUS: return "MINUS"; case PLUS: return "PLUS";
        case SEMICOLON: return "SEMICOLON"; case SLASH: return "SLASH";
        case STAR: return "STAR"; case BANG: return "BANG";
        case BANG_EQUAL: return "BANG_EQUAL"; case EQUAL: return "EQUAL";
        case EQUAL_EQUAL: return "EQUAL_EQUAL"; case GREATER: return "GREATER";
        case GREATER_EQUAL: return "GREATER_EQUAL"; case LESS: return "LESS";
        case LESS_EQUAL: return "LESS_EQUAL"; case IDENTIFIER: return "IDENTIFIER";
        case STRING: return "STRING"; case NUMBER: return "NUMBER";
        case AND: return "AND"; case CLASS: return "CLASS";
        case ELSE: return "ELSE"; case FALSE: return "FALSE";
        case FUN: return "FUN"; case FOR: return "FOR";
        case IF: return "IF"; case NIL: return "NIL";
        case OR: return "OR"; case PRINT: return "PRINT";
        case RETURN: return "RETURN"; case SUPER: return "SUPER";
        case THIS: return "THIS"; case TRUE: return "TRUE";
        case VAR: return "VAR"; case WHILE: return "WHILE";
        case END_OF_FILE: return "EOF";
        default: return "UNKNOWN";
    }
}

class Token {
public:
    TokenType type;
    string lexeme;
    string literal;
    int line;

    Token(TokenType type, string lexeme, string literal, int line) {
        this->type = type;
        this->lexeme = lexeme;
        this->literal = literal;
        this->line = line;
    }

    void print() {
        cout << tokenTypeToString(type) << " " << lexeme << " " << literal << endl;
    }
};

class Scanner {
private:
    string source;
    vector<Token> tokens;
    int start = 0;
    int current = 0;
    int line = 1;
    bool had_error = false;
    
    // O(1) Lookup table for reserved keywords
    unordered_map<string, TokenType> keywords;

    bool isAtEnd() {
        return current >= source.length();
    }

    char advance() {
        return source[current++];
    }

    bool match(char expected) {
        if (isAtEnd() || source[current] != expected) return false;
        current++;
        return true;
    }

    char peek() {
        if (isAtEnd()) return '\0';
        return source[current];
    }

    char peekNext() {
        if (current + 1 >= source.length()) return '\0';
        return source[current + 1];
    }

    void addToken(TokenType type, string literal = "null") {
        string text = source.substr(start, current - start);
        tokens.push_back(Token(type, text, literal, line));
    }

    // Handlers for specific multi-character types
    void stringLiteral() {
        while (peek() != '"' && !isAtEnd()) {
            if (peek() == '\n') line++;
            advance();
        }

        if (isAtEnd()) {
            cerr << "[line " << line << "] Error: Unterminated string." << endl;
            had_error = true;
            return;
        }

        advance(); // The closing ".
        string value = source.substr(start + 1, current - start - 2);
        addToken(STRING, value);
    }

    void numberLiteral() {
        while (isdigit(peek())) advance();

        // Look for a fractional part.
        if (peek() == '.' && isdigit(peekNext())) {
            advance(); // Consume the "."
            while (isdigit(peek())) advance();
        }

        string value = source.substr(start, current - start);
        
        // Format the C++ float standard to match your previous logic requirements
        string literal = value;
        bool isdecimal = (literal.find('.') != string::npos);
        if(!isdecimal) {
            literal += ".0";
        } else {
            while (literal.back() == '0') literal.pop_back();
            if (literal.back() == '.') literal.push_back('0');
        }
        
        addToken(NUMBER, literal);
    }

    void identifierLiteral() {
        // Fix: Use isalpha/isdigit to grab the full identifier, not just wait for a space
        while (isalnum(peek()) || peek() == '_') advance();

        string text = source.substr(start, current - start);
        TokenType type = IDENTIFIER;
        
        // O(1) Lookup: Check if the identifier is a reserved keyword
        if (keywords.find(text) != keywords.end()) {
            type = keywords[text];
        }
        
        addToken(type);
    }

public:
    Scanner(string source_code) {
        source = source_code;
        
        // Initialize Keywords Map
        keywords["and"] = AND;       keywords["class"] = CLASS;
        keywords["else"] = ELSE;     keywords["false"] = FALSE;
        keywords["for"] = FOR;       keywords["fun"] = FUN;
        keywords["if"] = IF;         keywords["nil"] = NIL;
        keywords["or"] = OR;         keywords["print"] = PRINT;
        keywords["return"] = RETURN; keywords["super"] = SUPER;
        keywords["this"] = THIS;     keywords["true"] = TRUE;
        keywords["var"] = VAR;       keywords["while"] = WHILE;
    }

    void scanTokens() {
        while (!isAtEnd()) {
            start = current;
            scanToken();
        }
        tokens.push_back(Token(END_OF_FILE, "", "null", line));
    }

    void scanToken() {
        char c = advance();
        switch (c) {
            case '(': addToken(LEFT_PAREN); break;
            case ')': addToken(RIGHT_PAREN); break;
            case '{': addToken(LEFT_BRACE); break;
            case '}': addToken(RIGHT_BRACE); break;
            case ',': addToken(COMMA); break;
            case '.': addToken(DOT); break;
            case '-': addToken(MINUS); break;
            case '+': addToken(PLUS); break;
            case ';': addToken(SEMICOLON); break;
            case '*': addToken(STAR); break; 
            case '!': addToken(match('=') ? BANG_EQUAL : BANG); break;
            case '=': addToken(match('=') ? EQUAL_EQUAL : EQUAL); break;
            case '<': addToken(match('=') ? LESS_EQUAL : LESS); break;
            case '>': addToken(match('=') ? GREATER_EQUAL : GREATER); break;
            case '/':
                if (match('/')) {
                    // A comment goes until the end of the line.
                    while (peek() != '\n' && !isAtEnd()) advance();
                } else {
                    addToken(SLASH);
                }
                break;
            case ' ':
            case '\r':
            case '\t':
                break; // Ignore whitespace.
            case '\n':
                line++;
                break;
            case '"': stringLiteral(); break;
            default:
                if (isdigit(c)) {
                    numberLiteral();
                } else if (isalpha(c) || c == '_') {
                    identifierLiteral();
                } else {
                    cerr << "[line " << line << "] Error: Unexpected character: " << c << endl;
                    had_error = true;
                }
                break;
        }
    }

    void printTokens() {
        for (Token& token : tokens) {
            token.print();
        }
    }

    bool hasError() {
        return had_error;
    }
};
// bool isalpha(char c){
//     if((c>='a'  && c<='z')||(c>='A' && c<='Z')|| (c=='_')){
//         return true;
//     }
//     return false;
// }
int main(int argc, char *argv[]) {
    // Disable output buffering
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // You can use print statements as follows for debugging, they'll be visible when running tests.
    std::cerr << "Logs from your program will appear here!" << std::endl;

    if (argc < 3) {
        std::cerr << "Usage: ./your_program tokenize <filename>" << std::endl;
        return 1;
    }

    const std::string command = argv[1];

    if (command == "tokenize") {
        std::string file_contents = read_file_contents(argv[2]);
        
        // Use the new Scanner class!
        Scanner scanner(file_contents);
        scanner.scanTokens();
        scanner.printTokens();

        if (scanner.hasError()) {
            return 65;
        }
    } 
    else {
        std::cerr << "Unknown command: " << command << std::endl;
        return 1;
    }

    return 0;
}

std::string read_file_contents(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error reading file: " << filename << std::endl;
        std::exit(1);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    return buffer.str();
}
