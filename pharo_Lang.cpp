#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <cctype>

using namespace std;

// =========================
// TOKEN
// =========================
enum TokenType {
    KEYWORD,
    IDENTIFIER,
    NUMBER,
    STRING_LITERAL,
    OPERATOR,
    SEPARATOR,
    SYMBOL,
    COMMENT,
    END_OF_FILE
};

struct Token {
    TokenType type;
    string value;
    string meaning;
    int line;
};

// =========================
// KEYWORDS
// =========================
map<string, string> keywords = {
    {"throne", "main function"},
    {"scribe", "output (cout)"},
    {"oracle", "input (cin)"},
    {"decree", "if condition"},
    {"edict", "else condition"},
    {"ritual", "while loop"},
    {"procession", "for loop"},
    {"offer", "return statement"},
    {"stone", "integer type"},
    {"papyrus", "string type"},
    {"cartouche", "char type"},
    {"ankh", "boolean type"},
    {"and", "logical AND"},
    {"or", "logical OR"},
    {"negate", "logical NOT"}
};

// =========================
// HELPERS
// =========================
bool isSymbol(char c) {
    return string("(){}[]").find(c) != string::npos;
}

bool isSeparator(char c) {
    return string(",;").find(c) != string::npos;
}

bool isOperator(char c) {
    return string("+-*/=%<>!").find(c) != string::npos;
}

// =========================
// LEXER
// =========================
class Lexer {
private:
    string code;
    int pos;
    int line;

public:
    Lexer(string source) : code(source), pos(0), line(1) {}

    char peek() {
        if (pos >= (int)code.length()) return '\0';
        return code[pos];
    }

    char get() {
        char c = peek();
        pos++;
        if (c == '\n') line++;
        return c;
    }

    void skipWhitespace() {
        while (isspace(peek())) get();
    }

    Token readIdentifier() {
        string value;
        while (isalnum(peek()) || peek() == '_')
            value += get();

        if (keywords.count(value))
            return { KEYWORD, value, keywords[value], line };

        return { IDENTIFIER, value, "identifier", line };
    }

    Token readNumber() {
        string value;
        while (isdigit(peek()))
            value += get();

        return { NUMBER, value, "number", line };
    }

    Token readString() {
        string value;
        get();
        while (peek() != '"' && peek() != '\0')
            value += get();
        get();
        return { STRING_LITERAL, value, "string literal", line };
    }

    Token readOperator() {
        string op;
        op += get();

        if ((op == "=" && peek() == '=') ||
            (op == "!" && peek() == '=') ||
            (op == ">" && peek() == '=') ||
            (op == "<" && peek() == '=')) {
            op += get();
        }

        return { OPERATOR, op, "operator", line };
    }

    Token nextToken() {
        skipWhitespace();

        char c = peek();

        if (c == '\0')
            return { END_OF_FILE, "EOF", "end", line };

        if (isalpha(c) || c == '_')
            return readIdentifier();

        if (isdigit(c))
            return readNumber();

        if (c == '"')
            return readString();

        if (isOperator(c))
            return readOperator();

        if (isSymbol(c))
            return { SYMBOL, string(1, get()), "symbol", line };

        if (isSeparator(c))
            return { SEPARATOR, string(1, get()), "separator", line };

        get();
        return nextToken();
    }
};

// =========================
// SYMBOL TABLE (Linked List of Scopes - BONUS)
// =========================
struct Symbol {
    string name;
    string type;
    string kind;//var or func
    int declared_line;
};

// كل Node = scope واحد، عنده pointer لـ parent
struct ScopeNode {
    map<string, Symbol> entries;
    ScopeNode* parent;

    ScopeNode(ScopeNode* p = nullptr) : parent(p) {}//constructor(no parent)
};

class SymbolTable {
private:
    ScopeNode* current;

public:
    SymbolTable() {
        current = new ScopeNode(nullptr); // Global scope
    }

    ~SymbolTable() {//destructor
        // تنظيف الميموري
        while (current != nullptr) {
            ScopeNode* old = current;
            current = current->parent;
            delete old;
        }
    }

    // دخلنا scope جديد — بنعمل node جديدة وبتشير للحالي كـ parent
    void pushScope() {
        current = new ScopeNode(current);
    }

    // خرجنا من scope — بنرجع للـ parent مباشرةً O(1)
    void popScope() {
        if (current->parent != nullptr) {
            ScopeNode* old = current;
            current = current->parent;
            delete old;
        }
    }

    // تعريف identifier في الـ scope الحالي
    void declare(string name, string type, string kind, int line) {
        if (current->entries.count(name)) {
            cout << "Semantic Error at line " << line
                << ": '" << name << "' already declared in this scope\n";
            exit(1);
        }
        current->entries[name] = { name, type, kind, line };
    }

    // البحث — بيتبع الـ parent pointers من الأحدث للأقدم
    Symbol lookup(string name, int line) {
        ScopeNode* scope = current;
        while (scope  != nullptr) {
            if (scope->entries.count(name))
                return scope->entries[name];
            scope = scope->parent;
        }
        cout << "Semantic Error at line " << line
            << ": '" << name << "' undeclared identifier\n";
        exit(1);
    }
};

// =========================
// CHECK TYPE
// =========================
string checkType(string type1, string type2, string op) {
    if (op == "+" || op == "-" || op == "*" || op == "/") {
        if (type1 == "stone" && type2 == "stone") return "stone";
        cout << "Semantic Error: arithmetic operator '" << op
            << "' requires stone operands, got '"
            << type1 << "' and '" << type2 << "'\n";
        exit(1);
    }
    if (op == "==" || op == "!=" || op == ">=" ||
        op == "<=" || op == ">" || op == "<") {
        if (type1 == type2) return "ankh";
        cout << "Semantic Error: cannot compare '"
            << type1 << "' with '" << type2 << "'\n";
        exit(1);
    }
    return "unknown";
}

// =========================
// PARSER + SEMANTIC
// =========================
class Parser {
private:
    Lexer& lexer;
    Token current;
    SymbolTable symTable;

public:
    Parser(Lexer& lex) : lexer(lex) {
        current = lexer.nextToken();
    }

    void advance() {
        current = lexer.nextToken();
    }

    void error(string msg) {
        cout << "Syntax Error at line " << current.line
            << " near '" << current.value << "' -> " << msg << "\n";
        exit(1);
    }

    void match(TokenType type, string value = "") {
        if (current.type == type && (value == "" || current.value == value)) {
            advance();
        }
        else {
            error("Expected '" + value + "'");
        }
    }

    // =========================
    // PROGRAM
    // =========================
    void parseProgram() {
        match(KEYWORD, "throne");
        match(SYMBOL, "(");
        match(SYMBOL, ")");
        parseBlock();
        cout << "Program Parsed & Analyzed Successfully\n";
    }

    void parseBlock() {
        match(SYMBOL, "{");
        symTable.pushScope();
        parseStmtList();
        symTable.popScope();
        match(SYMBOL, "}");
    }

    void parseStmtList() {
        while (current.value != "}" && current.type != END_OF_FILE) {
            parseStmt();
        }
    }

    // =========================
    // STATEMENTS
    // =========================
    void parseStmt() {
        if (current.value == "stone" ||
            current.value == "papyrus" ||
            current.value == "cartouche" ||
            current.value == "ankh") {
            parseDecl();
        }   
        else if (current.value == "decree") {
            parseIf();
        }
        else if (current.value == "ritual") {
            parseWhile();
        }
        else if (current.value == "procession") {
            parseFor();
        }
        else if (current.value == "scribe") {//output
            match(KEYWORD, "scribe");
            parseExpr();
            match(SEPARATOR, ";");
        }
        else if (current.type == IDENTIFIER) {
            parseAssign();
            match(SEPARATOR, ";");
        }
        else if (current.value == "offer") {
            match(KEYWORD, "offer");
            parseExpr();
            match(SEPARATOR, ";");
        }
        else {
            error("Unknown statement");
        }
    }

    // =========================
    // DECLARATION
    // =========================
    void parseDecl() {
        string type = current.value;
        match(KEYWORD);

        string name = current.value;
        int line = current.line;
        match(IDENTIFIER);

        string exprType = type; // default لو مفيش assignment

        if (current.value == "=") {
            match(OPERATOR, "=");
            exprType = parseExpr();
        }

        match(SEPARATOR, ";");

        // لو فيه initialization نعمل type check
        if (exprType != type && exprType != "unknown") {
            cout << "Type Error at line " << line
                << ": cannot assign " << exprType
                << " to " << type << endl;
            exit(1);
        }

        symTable.declare(name, type, "variable", line);
    }

    // =========================
    // ASSIGNMENT
    // =========================
    void parseAssign() {
        string name = current.value;
        int line = current.line;
        match(IDENTIFIER);

        Symbol sym = symTable.lookup(name, line);

        match(OPERATOR, "=");
        string exprType = parseExpr();

        if (sym.type != exprType) {
            cout << "Semantic Error at line " << line
                << ": cannot assign '" << exprType
                << "' to '" << sym.type << "' variable '" << name << "'\n";
            exit(1);
        }
    }

    // =========================
    // IF
    // =========================
    void parseIf() {
        match(KEYWORD, "decree");
        match(SYMBOL, "(");
        string t1 = parseExpr();
        string op = current.value;
        match(OPERATOR);
        string t2 = parseExpr();
        checkType(t1, t2, op);
        match(SYMBOL, ")");
        parseBlock();

        if (current.value == "edict") {
            match(KEYWORD, "edict");
            parseBlock();
        }
    }

    // =========================
    // WHILE
    // =========================
    void parseWhile() {
        match(KEYWORD, "ritual");
        match(SYMBOL, "(");
        string t1 = parseExpr();
        string op = current.value;
        match(OPERATOR);
        string t2 = parseExpr();
        checkType(t1, t2, op);
        match(SYMBOL, ")");
        parseBlock();
    }

    // =========================
    // FOR
    // =========================
    void parseFor() {
        match(KEYWORD, "procession");
        match(SYMBOL, "(");
        parseAssign();
        match(SEPARATOR, ";");
        string t1 = parseExpr();
        string op = current.value;
        match(OPERATOR);
        string t2 = parseExpr();
        checkType(t1, t2, op);
        match(SEPARATOR, ";");
        parseAssign();
        match(SYMBOL, ")");
        parseBlock();
    }

    // =========================
    // EXPRESSION — بترجع النوع
    // =========================
    string parseExpr() {
        string left = parseTerm();

        while (current.value == "+" || current.value == "-") {
            string op = current.value;
            match(OPERATOR);

            string right = parseTerm();

            left = checkType(left, right, op); // type checking
        }

        return left;
    }
    string parseTerm() {
        string left = parseFactor();

        while (current.value == "*" || current.value == "/") {
            string op = current.value;
            match(OPERATOR);

            string right = parseFactor();

            left = checkType(left, right, op);
        }

        return left;
    }
    string parseFactor() {
        if (current.type == NUMBER) {
            advance();
            return "stone";
        }

        if (current.type == STRING_LITERAL) {
            advance();
            return "papyrus";
        }

        if (current.type == IDENTIFIER) {
            string name = current.value;
            int line = current.line;
            advance();

            Symbol sym = symTable.lookup(name, line);
            return sym.type;
        }

        if (current.value == "(") {
            match(SYMBOL, "(");
            string type = parseExpr();
            match(SYMBOL, ")");
            return type;
        }

        error("Invalid factor");
        return "unknown";
    }
};

// =========================
// MAIN
// =========================
int main() {
    string code = R"(
throne() {
    stone score = 102;
 
    decree (score >= 100) {
        scribe "Victory!";
    }
 
    ritual (score < 200) {
        score = 150;
    }
 
    procession (score = 0; score < 10; score = 5) {
        scribe "loop";
    }
    stone x="hello";
 
    offer 0;
}
)";

    Lexer lexer(code);
    Parser parser(lexer);
    parser.parseProgram();

    return 0;
}