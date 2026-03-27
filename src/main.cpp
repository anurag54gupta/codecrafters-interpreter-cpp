#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
std::string read_file_contents(const std::string& filename);
bool isalpha(char c){
    if((c<='a'  && c>='z')||(c>='A' && c<='Z')|| (c=='_')){
        return true;
    }
    return false;
}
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
        
        // TODO: Uncomment the code below to pass the first stage
        // 
        int line =1;
        bool had_error=false;
        int len=(int)(file_contents.size());

        for(int i=0;i<len;i++){
            char c=file_contents[i];
            if(c=='\n'){
                line++;continue;
            }
            else if(c==' '|| c=='\t'  || c=='\r'){
                continue;
            }
            else if(c=='('){
                cout<<"LEFT_PAREN ( null"<<endl;
            }
            else if(c==')'){
                cout<<"RIGHT_PAREN ) null"<<endl;
            }
            else if(c=='}'){
                cout<<"RIGHT_BRACE } null"<<endl;
            }
            else if(c=='{'){
                cout<<"LEFT_BRACE { null"<<endl;
            }
            else if(c=='*'){
                cout<<"STAR * null"<<endl;
            }
            else if(c=='.'){
                cout<<"DOT . null"<<endl;
            }
            else if(c==','){
                cout<<"COMMA , null"<<endl;
            }
            else if(c=='+'){
                cout<<"PLUS + null"<<endl;
            }
            else if(c=='/' && i+1<len  && file_contents[i+1]=='/'){
                if(i+1<len && file_contents[i+1]=='/'){
                    i+=2;
                    while(i<len && file_contents[i]!='\n'){
                        i++;
                    }
                    i--;
                }
            }
            else if(c=='/'){
                cout<<"SLASH / null"<<endl;
            }
            else if(c=='-'){
                cout<<"MINUS - null"<<endl;
            }
            else if(c==';'){
                cout<<"SEMICOLON ; null"<<endl;
            }
            else if(c=='=' && i+1<len  && file_contents[i+1]=='='){
                i++;
                cout<<"EQUAL_EQUAL == null"<<endl;
            }
            else if(c=='>' && i+1<len  && file_contents[i+1]=='='){
                i++;
                cout<<"GREATER_EQUAL >= null"<<endl;
            }
            else if(c=='<' && i+1<len  && file_contents[i+1]=='='){
                i++;
                cout<<"LESS_EQUAL <= null"<<endl;
            }
            else if(c=='!' && i+1<len  && file_contents[i+1]=='='){
                i++;
                cout<<"BANG_EQUAL != null"<<endl;
            }
            else if(c=='='){
                cout<<"EQUAL = null"<<endl;
            }
            else if(c=='<'){
                cout<<"LESS < null"<<endl;
            }
            else if(c=='>'){
                cout<<"GREATER > null"<<endl;
            }
            else if(c=='!'){
                cout<<"BANG ! null"<<endl;
            }
            else if(c=='"'){
                int start=i;
                i++;
                
                while(i<len  && file_contents[i]!='"'){
                    if(file_contents[i]=='\n')line++;
                    i++;
                }
                if(i>=len){
                    had_error=true;
                    cerr<<"[line "<<line<<"] Error: Unterminated string."<<endl;
                }
                else{
                    string lexeme=file_contents.substr(start,i-start+1);
                    string literal=file_contents.substr(start+1,i-start-1);
                    cout<<"STRING "<<lexeme<<" "<<literal<<endl;
                }
            }
            else if(isdigit(c)){
                string lexeme="";
                lexeme.push_back(c);bool isdecimal=false;
                while(i+1<len  && isdigit(file_contents[i+1])){
                    lexeme.push_back(file_contents[i+1]);
                    i++;
                }
                if(i+2<len  && file_contents[i+1]=='.' && isdigit(file_contents[i+2])){
                    lexeme.push_back(file_contents[i+1]);
                    i++;isdecimal=true;
                }
                while(i+1<len && isdigit(file_contents[i+1])){
                    lexeme.push_back(file_contents[i+1]);
                    i++;
                }
                string literal=lexeme;
                while(isdecimal  && literal.back()=='0'){
                    literal.pop_back();
                }
                if(!isdecimal || literal.back()=='.'){

                    if(literal.back()!='.') literal.push_back('.');
                    literal.push_back('0');
                }
                cout<<"NUMBER "<<lexeme<<" "<<literal<<endl;

            }
            else if(isalpha(c)){
                string lexeme="";
                vector<string>stor;
                while(1){
                    lexeme.push_back(file_contents[i]);
                    while(i+1<len && (isalpha(file_contents[i+1])||file_contents[i+1]=='\n')){
                        if(file_contents[i+1]=='\n')i++;
                        lexeme.push_back(file_contents[i+1]);
                        i++;
                    }
                    if(i+1<len && file_contents[i+1]==' '){
                        i++;
                        stor.push_back(lexeme);
                        lexeme.clear();
                    }
                    else{
                        stor.push_back(lexeme);
                        lexeme.clear();
                        break;
                    }
                }
                for(auto &s:stor){
                    cout<<"IDENTIFIER "<<s<<" null"<<endl;
                }
            }
            else {
                cerr<<"[line "<<line<<"] Error: Unexpected character: "<<c<<endl;
                had_error=true;
            }
        }
        
        
        // if (!file_contents.empty()) {
            //     std::cerr << "Scanner not implemented" << std::endl;
            //     return 1;
            // }
        std::cout << "EOF  null" << std::endl; // Placeholder, replace this line when implementing the scanner
        if(had_error){
            return 65;
        }
        
    } else {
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
