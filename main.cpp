#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_set>

// A set which stores all the built-in commands
const std::unordered_set<std::string> Built_In_Commands = {
  "echo", "exit", "type"
};

// A function which split the input as a command and arguments
std::pair<std::string, std::vector<std::string>> parseInput(const std::string& input){
  std::vector<std::string> tokens;
  std::string token;
  std::istringstream iss(input);

  while(iss >> token)    tokens.push_back(token);

  if(tokens.empty()) return {"", {}};
  
  std::string command = tokens[0];
  std::vector<std::string> args(tokens.begin()+1, tokens.end());

  return std::make_pair(command, args);
}

// Functions to handle commands
void echo(const std::vector<std::string>& args);  // handles echo command
void exit(const std::vector<std::string>& args);  // handles exit command
void type(const std::string& command_to_check);   // handles type command

// execute appropriate command function
void execute(const std::string& command, const std::vector<std::string>& args);

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // TODO: Uncomment the code below to pass the first stage
  while(true){
    std::cout << "$ ";
  
    std::string input;
    std::getline(std::cin, input);

    if(input.empty()) continue;

    std::pair<std::string, std::vector<std::string>> parsed = parseInput(input);
    std::string command = parsed.first;
    std::vector<std::string> args = parsed.second;
    execute(command, args);
  }
}

// execute-command fucntion
void execute(const std::string& command, const std::vector<std::string>& args){
  if (command == "echo") echo(args);
  else if (command == "exit")  exit(args);
  else if (command == "type") {
    std::string command_to_check = args.empty() ? "" : args[0];
    type(command_to_check);
  }
  else std::cout << command << ": command not found" << std::endl;
}

// exit command
void exit(const std::vector<std::string>& args){
  int code = 0;
  if(!args.empty()){
    try{
      code = std::stoi(args[0]);  // stoi -> string to integer
    } catch(...){
      code = 0;
    }
  }
  std::exit(code);
}

// echo command
void echo(const std::vector<std::string>& args){
  for(size_t i=0; i < args.size(); i++){
    std::cout << args[i];
    if(i != args.size()-1) std::cout << " ";
  }
  std::cout << std::endl;
}

// type command
void type(const std::string& command_to_check){
  if(command_to_check.empty()){
    std::cout << "type: missing argument" << std::endl;
    return;
  }

  if(Built_In_Commands.find(command_to_check) != Built_In_Commands.end())
    std::cout << command_to_check << " is a shell builtin" << std::endl;
  else
    std::cout << command_to_check << ": not found" << std::endl;
}