#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_set>
#include <cstdlib>
#include <cstring>

// Unix headers (CodeCrafters runs on Linux)
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

const std::unordered_set<std::string> shell_builtin = {"echo", "exit", "type"};

// Function declarations
std::pair<std::string, std::vector<std::string>> parseInput(const std::string& input);
void echo(const std::vector<std::string>& args);
void exit_shell(const std::vector<std::string>& args);
void type(const std::string& command_to_check);
void execute(const std::string& command, const std::vector<std::string>& args);
bool isExecutable(const std::string& path);
std::string findExecutablePath(const std::string& command);

int main() {
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    while (true) {
        std::cout << "$ ";
        
        std::string input;
        if (!std::getline(std::cin, input)) break;
        if (input.empty()) continue;
        
        auto parsed = parseInput(input);
        execute(parsed.first, parsed.second);
    }
    
    return 0;
}

// Check if file is executable (Unix only)
bool isExecutable(const std::string& path) {
    return (access(path.c_str(), X_OK) == 0);
}

// Find executable in PATH
std::string findExecutablePath(const std::string& command) {
    const char* path_env = std::getenv("PATH");
    if (!path_env) return "";
    
    std::string path_str = path_env;
    size_t start = 0, end = 0;
    
    while ((end = path_str.find(':', start)) != std::string::npos) {
        std::string dir = path_str.substr(start, end - start);
        if (!dir.empty()) {
            std::string full_path = dir + "/" + command;
            if (isExecutable(full_path)) {
                return full_path;
            }
        }
        start = end + 1;
    }
    
    // Check last directory
    std::string last_dir = path_str.substr(start);
    if (!last_dir.empty()) {
        std::string full_path = last_dir + "/" + command;
        if (isExecutable(full_path)) {
            return full_path;
        }
    }
    
    return "";
}

// Parse input
std::pair<std::string, std::vector<std::string>> parseInput(const std::string& input) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream iss(input);
    
    while (iss >> token) tokens.push_back(token);
    
    if (tokens.empty()) return {"", {}};
    
    std::string command = tokens[0];
    std::vector<std::string> args(tokens.begin() + 1, tokens.end());
    
    return {command, args};
}

// Execute command
void execute(const std::string& command, const std::vector<std::string>& args) {
    if (command == "echo") {
        echo(args);
    } else if (command == "exit") {
        exit_shell(args);
    } else if (command == "type") {
        std::string cmd_to_check = args.empty() ? "" : args[0];
        type(cmd_to_check);
    } else {
        // Try to execute as external program
        std::string full_path = findExecutablePath(command);
        
        if (full_path.empty()) {
            std::cout << command << ": command not found" << std::endl;
            return;
        }
        
        // Create child process
        pid_t pid = fork();
        
        if (pid == 0) {
            // Child process
            
            // Prepare arguments for execvp
            std::vector<char*> exec_args;
            exec_args.push_back(const_cast<char*>(command.c_str()));  // program name
            
            for (const auto& arg : args) {
                exec_args.push_back(const_cast<char*>(arg.c_str()));
            }
            
            exec_args.push_back(nullptr);  // NULL terminator
            
            // Execute the program
            execvp(full_path.c_str(), exec_args.data());
            
            // If execvp returns, it failed
            std::cerr << "Failed to execute: " << command << std::endl;
            std::exit(1);
            
        } else if (pid > 0) {
            // Parent process - wait for child to finish
            int status;
            waitpid(pid, &status, 0);
        } else {
            // Fork failed
            std::cerr << "Failed to create process" << std::endl;
        }
    }
}

// Command implementations
void echo(const std::vector<std::string>& args) {
    for (size_t i = 0; i < args.size(); i++) {
        std::cout << args[i];
        if (i != args.size() - 1) std::cout << " ";
    }
    std::cout << std::endl;
}

void exit_shell(const std::vector<std::string>& args) {
    int code = 0;
    if (!args.empty()) {
        try {
            code = std::stoi(args[0]);
        } catch (...) {
            code = 0;
        }
    }
    std::exit(code);
}

void type(const std::string& command_to_check) {
    if (command_to_check.empty()) {
        std::cout << "type: missing argument" << std::endl;
        return;
    }
    
    if (shell_builtin.find(command_to_check) != shell_builtin.end()) {
        std::cout << command_to_check << " is a shell builtin" << std::endl;
        return;
    }
    
    std::string full_path = findExecutablePath(command_to_check);
    if (!full_path.empty()) {
        std::cout << command_to_check << " is " << full_path << std::endl;
    } else {
        std::cout << command_to_check << ": not found" << std::endl;
    }
}