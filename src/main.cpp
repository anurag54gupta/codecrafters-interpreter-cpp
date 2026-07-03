#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include <chrono>

using namespace std;

std::string read_file_contents(const std::string& filename);

enum TokenType {
    // Single-character tokens.
    LEFT_PAREN, RIGHT_PAREN, LEFT_BRACE, RIGHT_BRACE,
    COMMA, DOT, MINUS, PLUS, SEMICOLON, SLASH, STAR,

    // One or two character tokens.
    BANG, BANG_EQUAL, EQUAL, EQUAL_EQUAL,
    GREATER, GREATER_EQUAL, LESS, LESS_EQUAL,

    // Literals.
    IDENTIFIER, STRING, NUMBER,

    // Keywords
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

    void print() const {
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
    
    unordered_map<string, TokenType> keywords;

    bool isAtEnd() { return current >= (int)source.length(); }
    char advance() { return source[current++]; }
    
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
        if (current + 1 >= (int)source.length()) return '\0';
        return source[current + 1];
    }

    void addToken(TokenType type, string literal = "null") {
        string text = source.substr(start, current - start);
        tokens.push_back(Token(type, text, literal, line));
    }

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
        advance(); 
        string value = source.substr(start + 1, current - start - 2);
        addToken(STRING, value);
    }

    void numberLiteral() {
        while (isdigit(peek())) advance();
        if (peek() == '.' && isdigit(peekNext())) {
            advance(); 
            while (isdigit(peek())) advance();
        }
        string value = source.substr(start, current - start);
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
        while (isalnum(peek()) || peek() == '_') advance();
        string text = source.substr(start, current - start);
        TokenType type = IDENTIFIER;
        if (keywords.find(text) != keywords.end()) {
            type = keywords[text];
        }
        addToken(type);
    }

public:
    Scanner(string source_code) {
        source = source_code;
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
                    while (peek() != '\n' && !isAtEnd()) advance();
                } else {
                    addToken(SLASH);
                }
                break;
            case ' ': case '\r': case '\t': break; 
            case '\n': line++; break;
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

    void printTokens() const {
        for (const Token& token : tokens) token.print();
    }

    bool hasError() const { return had_error; }
    const vector<Token>& getTokens() const { return tokens; }
};

class RuntimeError : public std::runtime_error {
public:
    Token token;
    RuntimeError(const Token& token, const std::string& message)
        : std::runtime_error(message), token(token) {}
};

// ==========================================
// CORE INTERPRETER TYPES
// ==========================================

class Environment;
class LoxCallable;
class LoxInstance; 
class LoxClass;
class LoxFunction;

class LoxValue {
public:
    enum type { NIL, BOOL, NUMBER, STRING, CALLABLE, INSTANCE } type;
    bool boolean_value = false;
    double number_value = 0.0;
    string string_value = "";
    shared_ptr<LoxCallable> callable = nullptr;
    shared_ptr<LoxInstance> instance = nullptr;

    LoxValue() : type(NIL) {}
    LoxValue(bool b) : type(BOOL), boolean_value(b) {}
    LoxValue(double n) : type(NUMBER), number_value(n) {}
    LoxValue(string s) : type(STRING), string_value(s) {}
    LoxValue(shared_ptr<LoxCallable> c) : type(CALLABLE), callable(c) {}
    LoxValue(shared_ptr<LoxInstance> i) : type(INSTANCE), instance(i) {}

    bool isTruthy() const {
        if (type == NIL) return false;
        if (type == BOOL) return boolean_value;
        return true;
    }

    string toString() const;

    bool isEqual(const LoxValue& other) const {
        if (type != other.type) return false;
        switch (type) {
            case NIL:      return true;
            case BOOL:     return boolean_value == other.boolean_value;
            case NUMBER:   return number_value == other.number_value;
            case STRING:   return string_value == other.string_value;
            case CALLABLE: return callable == other.callable;
            case INSTANCE: return instance == other.instance;
            default:       return false;
        }
    }
};

class ReturnException : public std::exception {
public:
    LoxValue value;
    ReturnException(LoxValue value) : value(value) {}
};

class LoxCallable {
public:
    virtual ~LoxCallable() = default;
    virtual int arity() const = 0;
    virtual LoxValue call(shared_ptr<Environment> env, const vector<LoxValue>& arguments) = 0;
    virtual string toString() const = 0;
};

class Environment : public enable_shared_from_this<Environment> {
    unordered_map<string, LoxValue> values;
public:
    shared_ptr<Environment> enclosing;

    Environment() : enclosing(nullptr) {}
    Environment(shared_ptr<Environment> enclosing) : enclosing(enclosing) {}

    shared_ptr<Environment> ancestor(int distance) {
        shared_ptr<Environment> environment = shared_from_this();
        for (int i = 0; i < distance; i++) {
            environment = environment->enclosing;
        }
        return environment;
    }

    LoxValue getAt(int distance, const string& name) {
        return ancestor(distance)->values[name];
    }

    void assignAt(int distance, const Token& name, LoxValue value) {
        ancestor(distance)->values[name.lexeme] = value;
    }

    void define(const string& name, LoxValue value) {
        values[name] = value;
    }

    void assign(const Token& name, LoxValue value) {
        if (values.find(name.lexeme) != values.end()) {
            values[name.lexeme] = value;
            return;
        }
        if (enclosing != nullptr) {
            enclosing->assign(name, value);
            return;
        }
        throw RuntimeError(name, "Undefined variable '" + name.lexeme + "'.");
    }

    LoxValue get(const Token& name) {
        if (values.find(name.lexeme) != values.end()) {
            return values[name.lexeme];
        }
        if (enclosing != nullptr) {
            return enclosing->get(name);
        }
        throw RuntimeError(name, "Undefined variable '" + name.lexeme + "'.");
    }
};

// ==========================================
// AST (Abstract Syntax Tree) NODES
// ==========================================

class Expr {
public:
    virtual ~Expr() = default;
    virtual string print() const = 0; 
    virtual LoxValue evaluate(shared_ptr<Environment> env) const = 0; 
};

class Stmt {
public:
    virtual ~Stmt() = default;
    virtual void execute(shared_ptr<Environment> env) const = 0; 
};

class Variable : public Expr {
public: 
    Token name;
    mutable int depth = -1;

    Variable(Token name) : name(name) {}
    string print() const override { return name.lexeme; }

    LoxValue evaluate(shared_ptr<Environment> env) const override { 
        if (depth != -1) {
            return env->getAt(depth, name.lexeme);
        }
        shared_ptr<Environment> current = env;
        while (current->enclosing != nullptr) {
            current = current->enclosing;
        }
        return current->get(name);
    }
};

class Assign : public Expr {
public:
    Token name;
    unique_ptr<Expr> value;
    mutable int depth = -1;

    Assign(Token name, unique_ptr<Expr> value) : name(name), value(move(value)) {}
    string print() const override { return "(assign " + name.lexeme + " " + value->print() + ")"; }
    
    LoxValue evaluate(shared_ptr<Environment> env) const override {
        LoxValue evaluated_val = value->evaluate(env);
        if (depth != -1) {
            env->assignAt(depth, name, evaluated_val);
        } else {
            shared_ptr<Environment> current = env;
            while (current->enclosing != nullptr) {
                current = current->enclosing;
            }
            current->assign(name, evaluated_val);
        }
        return evaluated_val;
    }
};

// NOTE: Get::evaluate and Set::evaluate are declared here but DEFINED LATER
// (after LoxInstance is a complete type). Defining them inline, in-class,
// was the original compile error: obj.instance->get(...) needs the full
// definition of LoxInstance, which at this point in the file has only been
// forward-declared.
class Get : public Expr {
public:
    unique_ptr<Expr> object;
    Token name;

    Get(unique_ptr<Expr> object, Token name) : object(move(object)), name(name) {}
    
    string print() const override { 
        return "(get " + object->print() + " " + name.lexeme + ")"; 
    }
    
    LoxValue evaluate(shared_ptr<Environment> env) const override;
};

class Set : public Expr {
public:
    unique_ptr<Expr> object;
    Token name;
    unique_ptr<Expr> value;

    Set(unique_ptr<Expr> object, Token name, unique_ptr<Expr> value) 
        : object(move(object)), name(name), value(move(value)) {}
    
    string print() const override { 
        return "(set " + object->print() + " " + name.lexeme + " " + value->print() + ")"; 
    }
    
    LoxValue evaluate(shared_ptr<Environment> env) const override;
};

// 'this' expression - e.g. `this.field`
class This : public Expr {
public:
    Token keyword;
    mutable int depth = -1;

    This(Token keyword) : keyword(keyword) {}
    string print() const override { return "this"; }

    LoxValue evaluate(shared_ptr<Environment> env) const override {
        return env->getAt(depth, "this");
    }
};

// 'super.method' expression. Defined later (out-of-line) since it needs
// the complete definitions of LoxClass and LoxFunction.
class Super : public Expr {
public:
    Token keyword;
    Token method;
    mutable int depth = -1;

    Super(Token keyword, Token method) : keyword(keyword), method(method) {}
    string print() const override { return "(super " + method.lexeme + ")"; }

    LoxValue evaluate(shared_ptr<Environment> env) const override;
};

class Literal : public Expr {
public:
    LoxValue value;
    string printStr;

    Literal(LoxValue val, string printStr) : value(val), printStr(printStr) {}
    string print() const override { return printStr; }
    LoxValue evaluate(shared_ptr<Environment> env) const override { (void)env; return value; } 
};

class Grouping : public Expr {
public:
    unique_ptr<Expr> expression;

    Grouping(unique_ptr<Expr> expr) : expression(move(expr)) {}
    string print() const override { return "(group " + expression->print() + ")"; }
    LoxValue evaluate(shared_ptr<Environment> env) const override { return expression->evaluate(env); } 
};

class Unary : public Expr {
public:
    Token op;
    unique_ptr<Expr> right;

    Unary(Token op, unique_ptr<Expr> right) : op(op), right(move(right)) {}
    string print() const override { return "(" + op.lexeme + " " + right->print() + ")"; }  
    LoxValue evaluate(shared_ptr<Environment> env) const override { 
        LoxValue right_val = right->evaluate(env);
        switch(op.type) {
            case BANG: return LoxValue(!right_val.isTruthy());
            case MINUS:
                if (right_val.type != LoxValue::NUMBER) throw RuntimeError(op, "Operand must be a number.");
                return LoxValue(-right_val.number_value);
            default: return LoxValue();
        }
     }
};

class Binary : public Expr {
public:
    unique_ptr<Expr> left;
    Token op;
    unique_ptr<Expr> right;

    void checkNumberOperands(const Token& op, const LoxValue& left, const LoxValue& right) const {
        if (left.type != LoxValue::NUMBER || right.type != LoxValue::NUMBER) {
            throw RuntimeError(op, "Operands must be numbers.");
        }
    }

    Binary(unique_ptr<Expr> left, Token op, unique_ptr<Expr> right) : left(move(left)), op(op), right(move(right)) {}
    string print() const override { return "(" + op.lexeme + " " + left->print() + " " + right->print() + ")"; }
    LoxValue evaluate(shared_ptr<Environment> env) const override { 
        LoxValue left_val = left->evaluate(env);
        LoxValue right_val = right->evaluate(env);

        switch (op.type) {
            case STAR:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value * right_val.number_value);
            case SLASH:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value / right_val.number_value);
            case MINUS:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value - right_val.number_value);
            case GREATER:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value > right_val.number_value);
            case GREATER_EQUAL:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value >= right_val.number_value);
            case LESS:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value < right_val.number_value);
            case LESS_EQUAL:
                checkNumberOperands(op, left_val, right_val);
                return LoxValue(left_val.number_value <= right_val.number_value);
            case PLUS:
                if (left_val.type == LoxValue::NUMBER && right_val.type == LoxValue::NUMBER) {
                    return LoxValue(left_val.number_value + right_val.number_value);
                }
                if (left_val.type == LoxValue::STRING && right_val.type == LoxValue::STRING) {
                    return LoxValue(left_val.string_value + right_val.string_value);
                }
                throw RuntimeError(op, "Operands must be two numbers or two strings.");
            case EQUAL_EQUAL: return LoxValue(left_val.isEqual(right_val));
            case BANG_EQUAL: return LoxValue(!left_val.isEqual(right_val));
            default: return LoxValue();
        }
    }
};

class Logical : public Expr{
public:
    unique_ptr<Expr> left;
    Token op;
    unique_ptr<Expr> right;

    Logical(unique_ptr<Expr> left, Token op, unique_ptr<Expr> right) : left(move(left)), op(op), right(move(right)) {}
    string print() const override { return "(" + op.lexeme + " " + left->print() + " " + right->print() + ")"; }
    LoxValue evaluate(shared_ptr<Environment> env) const override{
        LoxValue left_val = left->evaluate(env);
        if (op.type == OR) {
            if (left_val.isTruthy()) return left_val;
        } else if (op.type == AND) {
            if (!left_val.isTruthy()) return left_val;
        }
        return right->evaluate(env);
    }
};

class Call : public Expr {
public:
    unique_ptr<Expr> callee;
    Token paren;
    vector<unique_ptr<Expr>> arguments;

    Call(unique_ptr<Expr> callee, Token paren, vector<unique_ptr<Expr>> arguments) 
        : callee(move(callee)), paren(paren), arguments(move(arguments)) {}
    
    string print() const override { return "(call " + callee->print() + ")"; }
    
    LoxValue evaluate(shared_ptr<Environment> env) const override {
        LoxValue callee_val = callee->evaluate(env);
        vector<LoxValue> args;
        for (const auto& arg : arguments) {
            args.push_back(arg->evaluate(env));
        }
        
        // BUGFIX: the original code also let LoxValue::INSTANCE through this
        // check. Instances are not callable in Lox (only functions/classes
        // are), and callee_val.callable is null for an INSTANCE value, so
        // calling function->arity() below would dereference a null pointer
        // and crash. Only CALLABLE values may be called.
        if (callee_val.type != LoxValue::CALLABLE) {
            throw RuntimeError(paren, "Can only call functions and classes.");
        }
        
        shared_ptr<LoxCallable> function = callee_val.callable;
        if (args.size() != (size_t)function->arity()) {
            throw RuntimeError(paren, "Expected " + to_string(function->arity()) + " arguments but got " + to_string(args.size()) + ".");
        }
        
        return function->call(env, args);
    }
};

class FunctionStmt : public Stmt {
public:
    Token name;
    vector<Token> params;
    vector<unique_ptr<Stmt>> body;
    
    FunctionStmt(Token name, vector<Token> params, vector<unique_ptr<Stmt>> body) 
        : name(name), params(params), body(move(body)) {}

    void execute(shared_ptr<Environment> env) const override;
};

class ClassStmt : public Stmt {
public:
    Token name;
    unique_ptr<Variable> superclass; // nullptr if no "< Superclass" clause
    vector<unique_ptr<FunctionStmt>> methods;
    
    ClassStmt(Token name, unique_ptr<Variable> superclass, vector<unique_ptr<FunctionStmt>> methods) 
        : name(name), superclass(move(superclass)), methods(move(methods)) {}

    void execute(shared_ptr<Environment> env) const override;
};

// ==========================================
// FUNCTION, CLASS AND NATIVE IMPLEMENTATIONS
// ==========================================

class ClockCallable : public LoxCallable {
public:
    int arity() const override { return 0; }
    LoxValue call(shared_ptr<Environment> env, const vector<LoxValue>& arguments) override {
        (void)env; (void)arguments;
        auto now = chrono::system_clock::now().time_since_epoch();
        return LoxValue((double)chrono::duration_cast<chrono::seconds>(now).count());
    }
    string toString() const override { return "<native fn>"; }
};

class LoxFunction : public LoxCallable {
    const FunctionStmt* declaration;
    shared_ptr<Environment> closure;
    bool isInitializer;
public:
    LoxFunction(const FunctionStmt* declaration, shared_ptr<Environment> closure, bool isInitializer = false)
        : declaration(declaration), closure(closure), isInitializer(isInitializer) {}

    int arity() const override {
        return (int)declaration->params.size();
    }

    // Returns a new LoxFunction whose closure has 'this' bound to the given
    // instance. Used when a method is looked up off an instance so that
    // `this` inside the method body refers back to that instance.
    shared_ptr<LoxFunction> bind(shared_ptr<LoxInstance> instance) {
        auto environment = make_shared<Environment>(closure);
        environment->define("this", LoxValue(instance));
        return make_shared<LoxFunction>(declaration, environment, isInitializer);
    }

    LoxValue call(shared_ptr<Environment> env, const vector<LoxValue>& arguments) override {
        (void)env;
        auto local_env = make_shared<Environment>(closure);
        for (size_t i = 0; i < declaration->params.size(); i++) {
            local_env->define(declaration->params[i].lexeme, arguments[i]);
        }
        
        try {
            for (const auto& stmt : declaration->body) {
                if (stmt) stmt->execute(local_env);
            }
        } catch (ReturnException& returnValue) {
            // An initializer ('init') always returns 'this', even if it
            // used a bare "return;" to exit early.
            if (isInitializer) return closure->getAt(0, "this");
            return returnValue.value;
        }
        // Falling off the end of an initializer also returns 'this'.
        if (isInitializer) return closure->getAt(0, "this");
        return LoxValue();
    }

    string toString() const override {
        return "<fn " + declaration->name.lexeme + ">";
    }
};

class LoxClass : public LoxCallable, public enable_shared_from_this<LoxClass> {
public:
    string name;
    shared_ptr<LoxClass> superclass;
    unordered_map<string, shared_ptr<LoxFunction>> methods;

    LoxClass(string name, shared_ptr<LoxClass> superclass, unordered_map<string, shared_ptr<LoxFunction>> methods)
        : name(name), superclass(superclass), methods(move(methods)) {}

    // Looks up a method by name on this class, walking up the superclass
    // chain if it isn't found directly (this is what makes overriding and
    // inheriting methods work: a subclass's own methods are checked first).
    shared_ptr<LoxFunction> findMethod(const string& methodName) const {
        auto it = methods.find(methodName);
        if (it != methods.end()) return it->second;
        if (superclass != nullptr) return superclass->findMethod(methodName);
        return nullptr;
    }

    int arity() const override {
        shared_ptr<LoxFunction> initializer = findMethod("init");
        if (initializer == nullptr) return 0;
        return initializer->arity();
    }

    LoxValue call(shared_ptr<Environment> env, const vector<LoxValue>& arguments) override;
    string toString() const override { return name; }
};

class LoxInstance : public enable_shared_from_this<LoxInstance> {
private:
    shared_ptr<LoxClass> klass;
    unordered_map<string, LoxValue> fields;
public:
    LoxInstance(shared_ptr<LoxClass> klass) : klass(klass) {}

    LoxValue get(const Token& name) {
        // Fields shadow methods, and are checked first.
        if (fields.find(name.lexeme) != fields.end()) {
            return fields[name.lexeme];
        }
        shared_ptr<LoxFunction> method = klass->findMethod(name.lexeme);
        if (method != nullptr) {
            return LoxValue(method->bind(shared_from_this()));
        }
        throw RuntimeError(name, "Undefined property '" + name.lexeme + "'.");
    }
    void set(const Token& name, LoxValue value) {
        fields[name.lexeme] = value;
    }
    string toString() const {
        return klass->name + " instance";
    }
};

LoxValue LoxClass::call(shared_ptr<Environment> env, const vector<LoxValue>& arguments) {
    auto instance = make_shared<LoxInstance>(shared_from_this());
    // If the class (or one of its superclasses) defines an "init" method,
    // it's the constructor: call it, bound to the freshly-created instance,
    // with the arguments the class itself was called with.
    shared_ptr<LoxFunction> initializer = findMethod("init");
    if (initializer != nullptr) {
        initializer->bind(instance)->call(env, arguments);
    }
    return LoxValue(instance);
}

// Now that LoxInstance is a complete type, we can define Get/Set/Super's
// evaluate() methods (this is the fix for the original compile error).
LoxValue Get::evaluate(shared_ptr<Environment> env) const {
    LoxValue obj = object->evaluate(env);
    if (obj.type == LoxValue::INSTANCE) {
        return obj.instance->get(name);
    }
    throw RuntimeError(name, "Only instances have properties.");
}

LoxValue Set::evaluate(shared_ptr<Environment> env) const {
    LoxValue obj = object->evaluate(env);
    if (obj.type != LoxValue::INSTANCE) {
        throw RuntimeError(name, "Only instances have fields.");
    }
    LoxValue val = value->evaluate(env);
    obj.instance->set(name, val);
    return val;
}

LoxValue Super::evaluate(shared_ptr<Environment> env) const {
    LoxValue superVal = env->getAt(depth, "super");
    shared_ptr<LoxClass> superclass = static_pointer_cast<LoxClass>(superVal.callable);
    // 'this' always lives exactly one scope closer than 'super' (see how
    // the resolver nests the "super" scope around the "this" scope).
    LoxValue objVal = env->getAt(depth - 1, "this");
    shared_ptr<LoxFunction> methodFn = superclass->findMethod(method.lexeme);
    if (methodFn == nullptr) {
        throw RuntimeError(method, "Undefined property '" + method.lexeme + "'.");
    }
    return LoxValue(methodFn->bind(objVal.instance));
}

string LoxValue::toString() const {
    if (type == NIL) return "nil";
    if (type == BOOL) return boolean_value ? "true" : "false";
    if (type == STRING) return string_value;
    if (type == NUMBER) {
        string str = to_string(number_value);
        str.erase(str.find_last_not_of('0') + 1, std::string::npos);
        if (str.back() == '.') str.pop_back();
        return str;
    }
    if (type == CALLABLE) return callable->toString();
    if (type == INSTANCE) return instance->toString();
    return "unknown";
}

void FunctionStmt::execute(shared_ptr<Environment> env) const {
    shared_ptr<LoxFunction> function = make_shared<LoxFunction>(this, env);
    env->define(name.lexeme, LoxValue(function));
}

void ClassStmt::execute(shared_ptr<Environment> env) const {
    shared_ptr<LoxClass> superclassPtr = nullptr;
    if (superclass != nullptr) {
        LoxValue superclassValue = superclass->evaluate(env);
        if (superclassValue.type == LoxValue::CALLABLE) {
            superclassPtr = dynamic_pointer_cast<LoxClass>(superclassValue.callable);
        }
        if (superclassPtr == nullptr) {
            throw RuntimeError(superclass->name, "Superclass must be a class.");
        }
    }

    // If there's a superclass, methods close over a wrapper environment
    // that defines "super" -> the superclass, so `super.method()` can find
    // it at runtime. Classes with no superclass just close over 'env'.
    shared_ptr<Environment> methodEnv = env;
    if (superclassPtr != nullptr) {
        methodEnv = make_shared<Environment>(env);
        methodEnv->define("super", LoxValue(static_pointer_cast<LoxCallable>(superclassPtr)));
    }

    unordered_map<string, shared_ptr<LoxFunction>> classMethods;
    for (const auto& method : methods) {
        bool isInit = (method->name.lexeme == "init");
        classMethods[method->name.lexeme] = make_shared<LoxFunction>(method.get(), methodEnv, isInit);
    }

    auto klass = make_shared<LoxClass>(name.lexeme, superclassPtr, move(classMethods));
    env->define(name.lexeme, LoxValue(static_pointer_cast<LoxCallable>(klass)));
}

// ==========================================
// OTHER STATEMENTS
// ==========================================

class ReturnStmt : public Stmt {
public:
    Token keyword;
    unique_ptr<Expr> value;

    ReturnStmt(Token keyword, unique_ptr<Expr> value) : keyword(keyword), value(move(value)) {}
    void execute(shared_ptr<Environment> env) const override {
        LoxValue eval_val;
        if (value != nullptr) eval_val = value->evaluate(env);
        throw ReturnException(eval_val);
    }
};

class IfStmt : public Stmt{
public:
    unique_ptr<Expr> condition;
    unique_ptr<Stmt> thenBranch;
    unique_ptr<Stmt> elseBranch;

    IfStmt(unique_ptr<Expr>condition,unique_ptr<Stmt> thenBranch, unique_ptr<Stmt> elseBranch)
    :condition(move(condition)), thenBranch(move(thenBranch)), elseBranch(move(elseBranch)) {}

    void execute(shared_ptr<Environment> env) const override{
        if(condition->evaluate(env).isTruthy()){
            thenBranch->execute(env);
        } else if (elseBranch != nullptr) {
            elseBranch->execute(env);
        }
    }
};

class WhileStmt : public Stmt {
public:
    unique_ptr<Expr> condition;
    unique_ptr<Stmt> body;

    WhileStmt(unique_ptr<Expr> condition, unique_ptr<Stmt> body) : condition(move(condition)), body(move(body)) {}
    void execute(shared_ptr<Environment> env) const override {
        while (condition->evaluate(env).isTruthy()) {
            body->execute(env);
        }
    }
};

class Block : public Stmt {
public:
    vector<unique_ptr<Stmt>> statements;

    Block(vector<unique_ptr<Stmt>> statements) : statements(move(statements)) {}
    void execute(shared_ptr<Environment> env) const override {
        auto local_env = make_shared<Environment>(env); 
        for (const auto& stmt : statements) {
            if (stmt) stmt->execute(local_env);
        }
    } 
};

class VarStmt : public Stmt {
public:
    Token name;
    unique_ptr<Expr> initializer;

    VarStmt(Token name, unique_ptr<Expr> initializer) : name(name), initializer(move(initializer)) {}
    void execute(shared_ptr<Environment> env) const override {
        LoxValue value; 
        if (initializer != nullptr) value = initializer->evaluate(env);
        env->define(name.lexeme, value);
    }
};

class PrintStmt : public Stmt {
public:
    unique_ptr<Expr> expression;

    PrintStmt(unique_ptr<Expr> expr) : expression(move(expr)) {}
    void execute(shared_ptr<Environment> env) const override { 
        LoxValue value = expression->evaluate(env);
        cout << value.toString() << endl;
    }
};

class ExpressionStmt : public Stmt {
public:
    unique_ptr<Expr> expression;

    ExpressionStmt(unique_ptr<Expr> expr) : expression(move(expr)) {}
    void execute(shared_ptr<Environment> env) const override { 
        expression->evaluate(env); 
    }
};

// ==========================================
// PARSER
// ==========================================

class ParseError : public std::runtime_error {
public:
    ParseError() : std::runtime_error("Parse error") {}
};

class Parser {
private:
    vector<Token> tokens;
    int current = 0;
    bool has_error = false;

    Token peek() { return tokens[current]; }
    bool isAtEnd() { return peek().type == END_OF_FILE; }
    Token previous() { return tokens[current - 1]; }
    
    Token advance() {
        if (!isAtEnd()) current++;
        return tokens[current - 1];
    }

    bool check(TokenType type) {
        if (isAtEnd()) return false;
        return peek().type == type;
    }

    bool match(TokenType type) {
        if (check(type)) {
            advance();
            return true;
        }
        return false;
    }

    ParseError error(Token token, string message) {
        has_error = true;
        if (token.type == END_OF_FILE) {
            std::cerr << "[line " << token.line << "] Error at end: " << message << std::endl;
        } else {
            std::cerr << "[line " << token.line << "] Error at '" << token.lexeme << "': " << message << std::endl;
        }
        return ParseError();
    }

    Token consume(TokenType type, string message) {
        if (check(type)) return advance();
        throw error(peek(), message); 
    }

    void synchronize() {
        advance();
        while (!isAtEnd()) {
            if (previous().type == SEMICOLON) return;
            switch (peek().type) {
                case CLASS: case FUN: case VAR: case FOR: case IF:
                case WHILE: case PRINT: case RETURN: return;
                default: break; 
            }
            advance();
        }
    }

    unique_ptr<Stmt> statement() {
        if (match(FOR)) return forStatement();
        if (match(IF)) return ifStatement();
        if (match(PRINT)) return printStatement();
        if (match(RETURN)) return returnStatement();
        if (match(WHILE)) return whileStatement();
        if (match(LEFT_BRACE)) return make_unique<Block>(block());
        return expressionStatement();
    }

    unique_ptr<Stmt> returnStatement() {
        Token keyword = previous();
        unique_ptr<Expr> value = nullptr;
        if (!check(SEMICOLON)) {
            value = expression();
        }
        consume(SEMICOLON, "Expect ';' after return value.");
        return make_unique<ReturnStmt>(keyword, move(value));
    }

    unique_ptr<Stmt> ifStatement() {
        consume(LEFT_PAREN, "Expect '(' after 'if'.");
        unique_ptr<Expr> condition = expression();
        consume(RIGHT_PAREN, "Expect ')' after if condition.");

        unique_ptr<Stmt> thenBranch = statement();
        unique_ptr<Stmt> elseBranch = nullptr;
        if (match(ELSE)) {
            elseBranch = statement();
        }
        return make_unique<IfStmt>(move(condition), move(thenBranch), move(elseBranch));
    }

    unique_ptr<Stmt> forStatement() {
        consume(LEFT_PAREN, "Expect '(' after 'for'.");
        unique_ptr<Stmt> initializer;
        if (match(SEMICOLON)) {
            initializer = nullptr;
        } else if (match(VAR)) {
            initializer = varDeclaration();
        } else {
            initializer = expressionStatement();
        }

        unique_ptr<Expr> condition = nullptr;
        if (!check(SEMICOLON)) condition = expression();
        consume(SEMICOLON, "Expect ';' after loop condition.");

        unique_ptr<Expr> increment = nullptr;
        if (!check(RIGHT_PAREN)) increment = expression();
        consume(RIGHT_PAREN, "Expect ')' after for clauses.");

        unique_ptr<Stmt> body = statement();
        if (increment != nullptr) {
            vector<unique_ptr<Stmt>> stmts;
            stmts.push_back(move(body));
            stmts.push_back(make_unique<ExpressionStmt>(move(increment)));
            body = make_unique<Block>(move(stmts));
        }

        if (condition == nullptr) condition = make_unique<Literal>(LoxValue(true), "true");
        body = make_unique<WhileStmt>(move(condition), move(body));
        
        if (initializer != nullptr) {
            vector<unique_ptr<Stmt>> stmts;
            stmts.push_back(move(initializer));
            stmts.push_back(move(body));
            body = make_unique<Block>(move(stmts));
        }
        return body; 
    }

    unique_ptr<Stmt> whileStatement() {
        consume(LEFT_PAREN, "Expect '(' after 'while'.");
        unique_ptr<Expr> condition = expression();
        consume(RIGHT_PAREN, "Expect ')' after condition.");
        unique_ptr<Stmt> body = statement();
        return make_unique<WhileStmt>(move(condition), move(body));
    }

    vector<unique_ptr<Stmt>> block() {
        vector<unique_ptr<Stmt>> statements;
        while (!check(RIGHT_BRACE) && !isAtEnd()) {
            statements.push_back(declaration());
        }
        consume(RIGHT_BRACE, "Expect '}' after block.");
        return statements;
    }

    unique_ptr<Stmt> printStatement() {
        unique_ptr<Expr> value = expression();
        consume(SEMICOLON, "Expect ';' after value.");
        return make_unique<PrintStmt>(move(value));
    }

    unique_ptr<Stmt> expressionStatement() {
        unique_ptr<Expr> expr = expression();
        consume(SEMICOLON, "Expect ';' after expression.");
        return make_unique<ExpressionStmt>(move(expr));
    }

    unique_ptr<Expr> expression() { return assignment(); }

    unique_ptr<Expr> assignment() {
        unique_ptr<Expr> expr = or_expr();
        if (match(EQUAL)) {
            Token equals = previous();
            unique_ptr<Expr> value = assignment(); 
            
            if (auto varExpr = dynamic_cast<Variable*>(expr.get())) {
                Token name = varExpr->name;
                return make_unique<Assign>(name, move(value));
            } else if (auto getExpr = dynamic_cast<Get*>(expr.get())) { // Handle property setting
                // We extract the 'object' out of the parsed Get node
                unique_ptr<Expr> object = std::move(getExpr->object);
                Token name = getExpr->name;
                return make_unique<Set>(move(object), name, move(value));
            }
            
            has_error = true;
            std::cerr << "[line " << equals.line << "] Error at '=': Invalid assignment target." << std::endl;
        }
        return expr;
    }

    unique_ptr<Expr> or_expr() {
        unique_ptr<Expr> expr = and_expr();
        while (match(OR)) {
            Token op = previous();
            unique_ptr<Expr> right = and_expr();
            expr = make_unique<Logical>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> and_expr() {
        unique_ptr<Expr> expr = equality();
        while (match(AND)) { 
            Token op = previous();
            unique_ptr<Expr> right = equality(); 
            expr = make_unique<Logical>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> equality() {
        unique_ptr<Expr> expr = comparison();
        while (match(BANG_EQUAL) || match(EQUAL_EQUAL)) {
            Token op = previous();
            unique_ptr<Expr> right = comparison();
            expr = make_unique<Binary>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> comparison() {
        unique_ptr<Expr> expr = term();
        while (match(LESS) || match(LESS_EQUAL) || match(GREATER) || match(GREATER_EQUAL)) {
            Token op = previous();
            unique_ptr<Expr> right = term();
            expr = make_unique<Binary>(move(expr), op, move(right));
        }
        return expr;
    }

    unique_ptr<Expr> term() {
        unique_ptr<Expr> expr = factor();
        while (match(MINUS) || match(PLUS)) {
            Token op = previous();
            unique_ptr<Expr> right = factor();
            expr = make_unique<Binary>(move(expr), op, move(right));
        } 
        return expr;
    }

    unique_ptr<Expr> factor() {
        unique_ptr<Expr> expr = unary();
        while (match(SLASH) || match(STAR)) {
            Token op = previous();
            unique_ptr<Expr> right = unary();
            expr = make_unique<Binary>(std::move(expr), op, std::move(right));
        }
        return expr;
    }

    unique_ptr<Expr> unary() {
        if (match(BANG) || match(MINUS)) {
            Token op = previous();
            unique_ptr<Expr> right = unary();
            return make_unique<Unary>(op, move(right));
        }
        return call();
    }

    unique_ptr<Expr> call() {
        unique_ptr<Expr> expr = primary();
        while (true) {
            if (match(LEFT_PAREN)) {
                expr = finishCall(move(expr));
            } 
            else if (match(DOT)){
                Token name = consume(IDENTIFIER, "Expect property name after '.'.");
                expr = make_unique<Get>(move(expr), name);
            }
            else {
                break;
            }
        }
        return expr;
    }

    unique_ptr<Expr> finishCall(unique_ptr<Expr> callee) {
        vector<unique_ptr<Expr>> arguments;
        if (!check(RIGHT_PAREN)) {
            do {
                if (arguments.size() >= 255) {
                    error(peek(), "Can't have more than 255 arguments.");
                }
                arguments.push_back(expression());
            } while (match(COMMA));
        }
        Token paren = consume(RIGHT_PAREN, "Expect ')' after arguments.");
        return make_unique<Call>(move(callee), paren, move(arguments));
    }

    unique_ptr<Expr> primary() {
        if (match(FALSE)) return make_unique<Literal>(LoxValue(false), "false");
        if (match(TRUE))  return make_unique<Literal>(LoxValue(true), "true");
        if (match(NIL))   return make_unique<Literal>(LoxValue(), "nil");
        
        if (match(NUMBER)) {
            double val = stod(previous().literal);
            return make_unique<Literal>(LoxValue(val), previous().literal); 
        }
        
        if (match(STRING)) return make_unique<Literal>(LoxValue(previous().literal), previous().literal);

        if (match(THIS)) return make_unique<This>(previous());

        if (match(SUPER)) {
            Token keyword = previous();
            consume(DOT, "Expect '.' after 'super'.");
            Token method = consume(IDENTIFIER, "Expect superclass method name.");
            return make_unique<Super>(keyword, method);
        }

        if (match(IDENTIFIER)) { 
            return make_unique<Variable>(previous());
        }

        if (match(LEFT_PAREN)) {
            unique_ptr<Expr> expr = expression();
            consume(RIGHT_PAREN, "Expect ')' after expression."); 
            return make_unique<Grouping>(std::move(expr));
        }
        
        throw error(peek(), "Expect expression.");
    }

public:
    Parser(const vector<Token>& tokens) : tokens(tokens) {}

    vector<unique_ptr<Stmt>> parseStatements() {
        vector<unique_ptr<Stmt>> statements;
        while (!isAtEnd()) {
            unique_ptr<Stmt> stmt = declaration();
            if (stmt != nullptr) {
                statements.push_back(move(stmt));
            }
        }
        return statements;
    }

    unique_ptr<Stmt> declaration() {
        try {
            if (match(CLASS)) return classDeclaration();
            if (match(FUN)) return function("function");
            if (match(VAR)) return varDeclaration();
            return statement();
        } catch (ParseError& e) {
            synchronize(); 
            return nullptr;
        }
    }

    unique_ptr<Stmt> classDeclaration() {
        Token name = consume(IDENTIFIER, "Expect class name.");

        unique_ptr<Variable> superclass = nullptr;
        if (match(LESS)) {
            consume(IDENTIFIER, "Expect superclass name.");
            superclass = make_unique<Variable>(previous());
        }

        consume(LEFT_BRACE, "Expect '{' before class body.");
        
        vector<unique_ptr<FunctionStmt>> methods;
        while (!check(RIGHT_BRACE) && !isAtEnd()) {
            methods.push_back(function("method"));
        }
        
        consume(RIGHT_BRACE, "Expect '}' after class body.");
        
        return make_unique<ClassStmt>(name, move(superclass), move(methods));
    }
    
    unique_ptr<FunctionStmt> function(string kind) {
        Token name = consume(IDENTIFIER, "Expect " + kind + " name.");
        consume(LEFT_PAREN, "Expect '(' after " + kind + " name.");
        vector<Token> parameters;
        
        if (!check(RIGHT_PAREN)) {
            do {
                if (parameters.size() >= 255) {
                    error(peek(), "Can't have more than 255 parameters.");
                }
                parameters.push_back(consume(IDENTIFIER, "Expect parameter name."));
            } while (match(COMMA));
        }
        consume(RIGHT_PAREN, "Expect ')' after parameters.");
        
        consume(LEFT_BRACE, "Expect '{' before " + kind + " body.");
        vector<unique_ptr<Stmt>> body = block();
        return make_unique<FunctionStmt>(name, parameters, move(body));
    }

    unique_ptr<Stmt> varDeclaration() {
        Token name = consume(IDENTIFIER, "Expect variable name.");
        unique_ptr<Expr> initializer = nullptr;
        if (match(EQUAL)) {
            initializer = expression();
        }
        consume(SEMICOLON, "Expect ';' after variable declaration.");
        return make_unique<VarStmt>(name, move(initializer));
    }
    
    unique_ptr<Expr> parseExpression() {
        try { return expression(); } 
        catch (ParseError& e) { return nullptr; }
    }

    bool hasError() const { return has_error; }
};

// ==========================================
// RESOLVER 
// ==========================================

class Resolver {
private:
    enum FunctionType { NONE, FUNCTION, METHOD, INITIALIZER };
    enum ClassType { CLASS_NONE, CLASS_CLASS, CLASS_SUBCLASS };

    vector<unordered_map<string, bool>> scopes;
    FunctionType currentFunction = NONE;
    ClassType currentClass = CLASS_NONE;
    bool has_error = false;
    
    void beginScope() {
        scopes.push_back(unordered_map<string, bool>());
    }
    
    void endScope() {
        scopes.pop_back();
    }
    
    void declare(const Token& name) {
        if (scopes.empty()) return;
        auto& scope = scopes.back();
        if (scope.find(name.lexeme) != scope.end()) {
            error(name, "Already a variable with this name in this scope.");
        }
        scope[name.lexeme] = false; 
    }
    
    void define(const Token& name) {
        if (scopes.empty()) return;
        scopes.back()[name.lexeme] = true; 
    }
    
    void resolveLocal(Expr* expr, const Token& name) {
        for (int i = (int)scopes.size() - 1; i >= 0; i--) {
            if (scopes[i].find(name.lexeme) != scopes[i].end()) {
                int depth = (int)scopes.size() - 1 - i;
                if (auto var = dynamic_cast<Variable*>(expr)) {
                    var->depth = depth;
                } else if (auto assign = dynamic_cast<Assign*>(expr)) {
                    assign->depth = depth;
                } else if (auto thisExpr = dynamic_cast<This*>(expr)) {
                    thisExpr->depth = depth;
                } else if (auto superExpr = dynamic_cast<Super*>(expr)) {
                    superExpr->depth = depth;
                }
                return;
            }
        }
    }
    
    void error(const Token& token, const string& message) {
        std::cerr << "[line " << token.line << "] Error at '" << token.lexeme << "': " << message << std::endl;
        has_error = true;
    }

    void resolveFunction(FunctionStmt* function, FunctionType type) {
        FunctionType enclosingFunction = currentFunction;
        currentFunction = type;
        
        beginScope();
        for (const Token& param : function->params) {
            declare(param);
            define(param);
        }
        resolve(function->body);
        endScope();
        
        currentFunction = enclosingFunction;
    }

public:
    void resolve(const vector<unique_ptr<Stmt>>& statements) {
        for (const auto& stmt : statements) {
            resolve(stmt.get());
        }
    }
    
    void resolve(Stmt* stmt) {
        if (!stmt) return;
        
        if (auto block = dynamic_cast<Block*>(stmt)) {
            beginScope();
            resolve(block->statements);
            endScope();
        } else if (auto classStmt = dynamic_cast<ClassStmt*>(stmt)) { 
            ClassType enclosingClass = currentClass;
            currentClass = CLASS_CLASS;

            declare(classStmt->name);
            define(classStmt->name);

            if (classStmt->superclass != nullptr) {
                if (classStmt->name.lexeme == classStmt->superclass->name.lexeme) {
                    error(classStmt->superclass->name, "A class can't inherit from itself.");
                }
                currentClass = CLASS_SUBCLASS;
                resolve(classStmt->superclass.get());

                beginScope();
                scopes.back()["super"] = true;
            }

            beginScope();
            scopes.back()["this"] = true;

            for (const auto& method : classStmt->methods) {
                FunctionType declType = METHOD;
                if (method->name.lexeme == "init") {
                    declType = INITIALIZER;
                }
                resolveFunction(method.get(), declType);
            }

            endScope();

            if (classStmt->superclass != nullptr) endScope();

            currentClass = enclosingClass;
        } else if (auto varStmt = dynamic_cast<VarStmt*>(stmt)) {
            declare(varStmt->name);
            if (varStmt->initializer != nullptr) {
                resolve(varStmt->initializer.get());
            }
            define(varStmt->name);
        } else if (auto funStmt = dynamic_cast<FunctionStmt*>(stmt)) {
            declare(funStmt->name);
            define(funStmt->name);
            resolveFunction(funStmt, FUNCTION);
        } else if (auto exprStmt = dynamic_cast<ExpressionStmt*>(stmt)) {
            resolve(exprStmt->expression.get());
        } else if (auto ifStmt = dynamic_cast<IfStmt*>(stmt)) {
            resolve(ifStmt->condition.get());
            resolve(ifStmt->thenBranch.get());
            if (ifStmt->elseBranch) resolve(ifStmt->elseBranch.get());
        } else if (auto printStmt = dynamic_cast<PrintStmt*>(stmt)) {
            resolve(printStmt->expression.get());
        } else if (auto returnStmt = dynamic_cast<ReturnStmt*>(stmt)) {
            if (currentFunction == NONE) {
                error(returnStmt->keyword, "Can't return from top-level code.");
            }
            if (returnStmt->value != nullptr) {
                if (currentFunction == INITIALIZER) {
                    error(returnStmt->keyword, "Can't return a value from an initializer.");
                }
                resolve(returnStmt->value.get());
            }
        } else if (auto whileStmt = dynamic_cast<WhileStmt*>(stmt)) {
            resolve(whileStmt->condition.get());
            resolve(whileStmt->body.get());
        }
    }
    
    void resolve(Expr* expr) {
        if (!expr) return;
        
        if (auto variable = dynamic_cast<Variable*>(expr)) {
            if (!scopes.empty()) {
                auto& scope = scopes.back();
                if (scope.find(variable->name.lexeme) != scope.end() && scope[variable->name.lexeme] == false) {
                    error(variable->name, "Can't read local variable in its own initializer.");
                }
            }
            resolveLocal(variable, variable->name);
        } else if (auto assign = dynamic_cast<Assign*>(expr)) {
            resolve(assign->value.get());
            resolveLocal(assign, assign->name);
        } else if (auto binary = dynamic_cast<Binary*>(expr)) {
            resolve(binary->left.get());
            resolve(binary->right.get());
        } else if (auto call = dynamic_cast<Call*>(expr)) {
            resolve(call->callee.get());
            for (const auto& arg : call->arguments) {
                resolve(arg.get());
            }
        } else if (auto get = dynamic_cast<Get*>(expr)) {
            resolve(get->object.get());
        } else if (auto set = dynamic_cast<Set*>(expr)) {
            resolve(set->value.get());
            resolve(set->object.get());
        } else if (auto thisExpr = dynamic_cast<This*>(expr)) {
            if (currentClass == CLASS_NONE) {
                error(thisExpr->keyword, "Can't use 'this' outside of a class.");
            } else {
                resolveLocal(thisExpr, thisExpr->keyword);
            }
        } else if (auto superExpr = dynamic_cast<Super*>(expr)) {
            if (currentClass == CLASS_NONE) {
                error(superExpr->keyword, "Can't use 'super' outside of a class.");
            } else if (currentClass != CLASS_SUBCLASS) {
                error(superExpr->keyword, "Can't use 'super' in a class with no superclass.");
            }
            resolveLocal(superExpr, superExpr->keyword);
        } else if (auto grouping = dynamic_cast<Grouping*>(expr)) {
            resolve(grouping->expression.get());
        } else if (auto logical = dynamic_cast<Logical*>(expr)) {
            resolve(logical->left.get());
            resolve(logical->right.get());
        } else if (auto unary = dynamic_cast<Unary*>(expr)) {
            resolve(unary->right.get());
        } else if (dynamic_cast<Literal*>(expr)) {
            // Nothing to resolve for a literal.
        }
    }
    
    bool hasError() const { return has_error; }
};

// ==========================================
// MAIN EXECUTION
// ==========================================

int main(int argc, char *argv[]) {
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    if (argc < 3) {
        std::cerr << "Usage: ./your_program <command> <filename>" << std::endl;
        return 1;
    }

    const std::string command = argv[1];
    std::string file_contents = read_file_contents(argv[2]);

    if (command == "tokenize") {
        Scanner scanner(file_contents);
        scanner.scanTokens();
        scanner.printTokens();
        if (scanner.hasError()) return 65;
    } 
    else if (command == "parse") {
        Scanner scanner(file_contents);
        scanner.scanTokens();
        if (scanner.hasError()) return 65;

        Parser parser(scanner.getTokens());
        unique_ptr<Expr> expression = parser.parseExpression();
        if (parser.hasError()) return 65;
        if (expression != nullptr) {
            std::cout << expression->print() << std::endl;
        }
    }
    else if (command == "evaluate") {
        Scanner scanner(file_contents);
        scanner.scanTokens();
        if (scanner.hasError()) return 65;

        Parser parser(scanner.getTokens());
        unique_ptr<Expr> expression = parser.parseExpression(); 
        if (parser.hasError()) return 65;

        if (expression != nullptr) {
            auto dummy_env = make_shared<Environment>();
            try {
                LoxValue result = expression->evaluate(dummy_env); 
                std::cout << result.toString() << std::endl;
            } catch (const RuntimeError& error) {
                std::cerr << error.what() << "\n[line " << error.token.line << "]" << std::endl;
                return 70; 
            }
        }
    }
    else if (command == "run") {
        Scanner scanner(file_contents);
        scanner.scanTokens();
        if (scanner.hasError()) return 65;

        Parser parser(scanner.getTokens());
        vector<unique_ptr<Stmt>> statements = parser.parseStatements(); 
        if (parser.hasError()) return 65;

        Resolver resolver;
        resolver.resolve(statements);
        if (resolver.hasError()) return 65;

        auto global_env = make_shared<Environment>();
        
        global_env->define("clock", LoxValue(make_shared<ClockCallable>()));
        
        try {
            for (const auto& stmt : statements) {
                if (stmt) stmt->execute(global_env); 
            }
        } catch (const RuntimeError& error) {
            std::cerr << error.what() << "\n[line " << error.token.line << "]" << std::endl;
            return 70;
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