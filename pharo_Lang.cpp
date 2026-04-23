#include <iostream>
#include <string>
#include <map>
#include <cctype>
#include <stack>
#include <vector>

using namespace std;

// =========================
// TOKEN
// =========================
enum TokenType {
    KEYWORD, IDENTIFIER, NUMBER, STRING_LITERAL,
    OPERATOR, SEPARATOR, SYMBOL, END_OF_FILE
};

struct Token {
    TokenType type;
    string value;
    int line;
};

// =========================
// KEYWORDS
// =========================
map<string, string> keywords = {
    {"throne","main"},
    {"scribe","print"},
    {"decree","if"},
    {"ritual","while"},
    {"procession","for"},
    {"offer","return"},
    {"stone","int"},
    {"papyrus","string"}
};

// =========================
// LEXER
// =========================
class Lexer {
    string code;
    int pos=0;

public:
    Lexer(string src):code(src){}

    char peek(){ return pos>=code.size()?'\0':code[pos]; }

    char get(){ return code[pos++]; }

    void skip(){ while(isspace(peek())) get(); }

    Token nextToken(){
        skip();
        char c=peek();

        if(c=='\0') return {END_OF_FILE,"$",0};

        if(isalpha(c)){
            string v;
            while(isalnum(peek())) v+=get();
            if(keywords.count(v)) return {KEYWORD,v,0};
            return {IDENTIFIER,v,0};
        }

        if(isdigit(c)){
            string v;
            while(isdigit(peek())) v+=get();
            return {NUMBER,v,0};
        }

        if(c=='"'){
            string v; get();
            while(peek()!='"') v+=get();
            get();
            return {STRING_LITERAL,v,0};
        }

        if(string("+-*/=<>(){};").find(c)!=string::npos)
            return {OPERATOR,string(1,get()),0};

        get();
        return nextToken();
    }
};

// =========================
// TOKEN MAPPING
// =========================
string mapToken(Token t){
    if(t.type==KEYWORD) return t.value;
    if(t.type==IDENTIFIER) return "id";
    if(t.type==NUMBER) return "number";
    if(t.type==STRING_LITERAL) return "string";
    if(t.type==OPERATOR) return t.value;
    if(t.type==SYMBOL) return t.value;
    if(t.type==SEPARATOR) return t.value;
    if(t.type==END_OF_FILE) return "$";
    return "";
}

// =========================
// SYMBOL TABLE (HASH)
// =========================
map<string,string> symTable;

void declare(string name,string type){
    if(symTable.count(name)){
        cout<<"Semantic Error: "<<name<<" already declared\n";
        exit(1);
    }
    symTable[name]=type;
}

string lookup(string name){
    if(!symTable.count(name)){
        cout<<"Semantic Error: "<<name<<" undeclared\n";
        exit(1);
    }
    return symTable[name];
}

// =========================
// NON-TERMINALS
// =========================
bool isNonTerminal(string s){
    return s=="Program"||s=="Block"||s=="StmtList"||
           s=="Stmt"||s=="ElsePart"||
           s=="Expr"||s=="ExprTail";
}

// =========================
// PARSING TABLE
// =========================
vector<string> getProduction(string nt,string la){

    if(nt=="Program" && la=="throne")
        return {"throne","(",")","Block"};

    if(nt=="Block" && la=="{")
        return {"{","StmtList","}"};

    if(nt=="StmtList" &&
       (la=="stone"||la=="papyrus"||la=="scribe"||la=="offer"||la=="id"))
        return {"Stmt","StmtList"};

    if(nt=="StmtList" && la=="}")
        return {};

    // DECLARATION
    if(nt=="Stmt" && la=="stone")
        return {"stone","id","=","Expr",";"};

    if(nt=="Stmt" && la=="papyrus")
        return {"papyrus","id","=","Expr",";"};

    // ASSIGN
    if(nt=="Stmt" && la=="id")
        return {"id","=","Expr",";"};

    // PRINT
    if(nt=="Stmt" && la=="scribe")
        return {"scribe","Expr",";"};

    if(nt=="Stmt" && la=="offer")
        return {"offer","Expr",";"};

    // EXPRESSIONS
    if(nt=="Expr" &&
       (la=="id"||la=="number"||la=="string"))
        return {la,"ExprTail"};

    if(nt=="ExprTail" &&
       (la=="+"||la=="-"||la=="*"||la=="/"))
        return {la,"Expr"};

    if(nt=="ExprTail")
        return {};

    return {"ERROR"};
}

// =========================
// PARSER + SEMANTIC
// =========================
void parseLL1(Lexer& lexer){

    vector<Token> tokens;
    Token t;

    do{
        t=lexer.nextToken();
        tokens.push_back(t);
    }while(t.type!=END_OF_FILE);

    stack<string> st;
    stack<string> typeStack;

    st.push("$");
    st.push("Program");

    int i=0;

    while(!st.empty()){
        string top=st.top();
        string cur=mapToken(tokens[i]);

        cout<<"Top: "<<top<<" | Input: "<<cur<<endl;

        // ACCEPT
        if(top=="$" && cur=="$"){
            cout<<"Accepted\n";
            return;
        }

        // MATCH TERMINAL
        else if(top==cur){

            // ===== TYPE PUSH =====
            if(cur=="number") typeStack.push("stone");
            else if(cur=="string") typeStack.push("papyrus");
            else if(cur=="id"){
                string name=tokens[i].value;
                typeStack.push(lookup(name));
            }

            st.pop();
            i++;
        }

        // NON TERMINAL
        else if(isNonTerminal(top)){
            st.pop();
            vector<string> prod=getProduction(top,cur);

            if(prod.size()==1 && prod[0]=="ERROR"){
                cout<<"Syntax Error at "<<cur<<endl;
                return;
            }

            for(int j=prod.size()-1;j>=0;j--)
                st.push(prod[j]);
        }

        // OPERATORS SEMANTIC
        else if(top=="+"||top=="-"||top=="*"||top=="/"){
            st.pop();

            string t2=typeStack.top(); typeStack.pop();
            string t1=typeStack.top(); typeStack.pop();

            if(t1!="stone"||t2!="stone"){
                cout<<"Type Error in expression\n";
                return;
            }

            typeStack.push("stone");
        }

        else{
            cout<<"Unexpected token "<<cur<<endl;
            return;
        }

        // ===== DECLARATION CHECK =====
        if(i>=4 && tokens[i-1].value==";"){
            if(tokens[i-4].value=="stone" || tokens[i-4].value=="papyrus"){
                string name=tokens[i-3].value;
                string exprType=typeStack.top(); typeStack.pop();

                string declaredType=tokens[i-4].value;

                if(exprType!=declaredType){
                    cout<<"Type Error in declaration\n";
                    return;
                }

                declare(name,declaredType);
            }
            else if(tokens[i-3].type==IDENTIFIER){
                string name=tokens[i-3].value;
                string exprType=typeStack.top(); typeStack.pop();
                string varType=lookup(name);

                if(exprType!=varType){
                    cout<<"Type Error in assignment\n";
                    return;
                }
            }
        }
    }
}

// =========================
// MAIN
// =========================
int main(){

    string code=R"(
throne() {
    stone x = 5;
    stone y = x + 3 * 2;
    scribe y;
}
)";

    Lexer lexer(code);

    cout<<"===== LL1 + SEMANTIC =====\n";
    parseLL1(lexer);

    return 0;
}