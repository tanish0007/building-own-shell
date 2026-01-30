#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_set>
#include <cstdlib>  // For getenv()
#include <cstring>  // For strtok()

// Platform-specific headers
#ifdef _WIN32
    #include <windows.h>
    #include <direct.h>
    #define PATH_SEPARATOR ';'
    #define PATH_MAX_LEN _MAX_PATH
#else
    #include <unistd.h>
    #include <sys/stat.h>
    #define PATH_SEPARATOR ':'
    #define PATH_MAX_LEN 4096
#endif

// ====================
// 1. GLOBAL CONSTANTS
// ====================

// All built-in shell commands
const std::unordered_set<std::string> shell_builtin = {
    "echo", "exit", "type"
};

// ====================
// 2. FUNCTION DECLARATIONS
// ====================

// Input parsing
std::pair<std::string, std::vector<std::string>> parseInput(const std::string& input);

// Command handlers
void echo(const std::vector<std::string>& args);        // Echo command handler
void exit_shell(const std::vector<std::string>& args);  // Exit command handler (renamed)
void type(const std::string& command_to_check);         // Type command handler

// Command executor
void execute(const std::string& command, const std::vector<std::string>& args);

// Helper functions for type command
bool isExecutable(const std::string& path);                       // Check if file is executable
std::vector<std::string> splitPath(const std::string& path_str);  // Split PATH string

// ====================
// 3. MAIN FUNCTION
// ====================

int main() {
    // Enable immediate flushing for prompt visibility
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // Main shell loop
    while (true) {
        std::cout << "$ ";
        
        std::string input;
        if (!std::getline(std::cin, input)) {
            break;  // Handle EOF (Ctrl+D/Ctrl+Z)
        }
        
        // Skip empty input
        if (input.empty()) continue;
        
        // Parse input into command and arguments
        std::pair<std::string, std::vector<std::string>> parsed = parseInput(input);
        std::string command = parsed.first;
        std::vector<std::string> args = parsed.second;
        
        // Execute the command
        execute(command, args);
    }
    
    return 0;
}

// ====================
// 4. HELPER FUNCTIONS
// ====================

/**
 * Parse user input into command and arguments
 * Splits by whitespace, similar to shell tokenization
 */
std::pair<std::string, std::vector<std::string>> parseInput(const std::string& input) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream iss(input);
    
    // Split by whitespace
    while (iss >> token) {
        tokens.push_back(token);
    }
    
    // Return empty pair if no tokens
    if (tokens.empty()) {
        return std::make_pair("", std::vector<std::string>());
    }
    
    // First token is command, rest are arguments
    std::string command = tokens[0];
    std::vector<std::string> args(tokens.begin() + 1, tokens.end());
    
    return std::make_pair(command, args);
}

/**
 * Split PATH environment variable into directories
 * Handles both Windows (;) and Unix (:)
 */
std::vector<std::string> splitPath(const std::string& path_str) {
    std::vector<std::string> directories;
    std::string current_dir;
    
    for (char c : path_str) {
        if (c == PATH_SEPARATOR) {
            if (!current_dir.empty()) {
                directories.push_back(current_dir);
                current_dir.clear();
            }
        } else {
            current_dir += c;
        }
    }
    
    // Add the last directory if exists
    if (!current_dir.empty()) {
        directories.push_back(current_dir);
    }
    
    return directories;
}

/**
 * Check if a file exists and is executable (cross-platform)
 */
bool isExecutable(const std::string& path) {
    if (path.empty()) return false;
    
#ifdef _WIN32
    // Windows implementation
    DWORD attrs = GetFileAttributesA(path.c_str());
    
    // File doesn't exist or is a directory
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
    }
    
    // Check for common executable extensions
    size_t dot_pos = path.find_last_of(".");
    if (dot_pos != std::string::npos) {
        std::string ext = path.substr(dot_pos + 1);
        
        // Convert to lowercase for comparison
        for (char& ch : ext) ch = std::tolower(ch);
        
        // Check against Windows executable extensions
        return (ext == "exe" || ext == "bat" || ext == "cmd" || ext == "com");
    }
    
    return false;  // No extension, not executable on Windows
    
#else
    // Unix/Linux implementation - check execute permission
    return (access(path.c_str(), X_OK) == 0);
#endif
}

// ====================
// 5. COMMAND HANDLERS
// ====================

/**
 * Execute appropriate command based on input
 */
void execute(const std::string& command, const std::vector<std::string>& args) {
    if (command == "echo") {
        echo(args);
    } else if (command == "exit") {
        exit_shell(args);
    } else if (command == "type") {
        std::string command_to_check = args.empty() ? "" : args[0];
        type(command_to_check);
    } else {
        std::cout << command << ": command not found" << std::endl;
    }
}

/**
 * Echo command implementation
 * Prints all arguments separated by spaces
 */
void echo(const std::vector<std::string>& args) {
    for (size_t i = 0; i < args.size(); i++) {
        std::cout << args[i];
        if (i != args.size() - 1) {
            std::cout << " ";
        }
    }
    std::cout << std::endl;
}

/**
 * Exit command implementation
 * Optional exit code as first argument
 */
void exit_shell(const std::vector<std::string>& args) {
    int exit_code = 0;
    
    if (!args.empty()) {
        try {
            exit_code = std::stoi(args[0]);
        } catch (...) {
            exit_code = 0;  // Default if conversion fails
        }
    }
    
    std::exit(exit_code);
}

/**
 * Type command implementation
 * Checks if command is built-in or executable in PATH
 */
void type(const std::string& command_to_check) {
    // Check for empty argument
    if (command_to_check.empty()) {
        std::cout << "type: missing argument" << std::endl;
        return;
    }
    
    // 1. Check if it's a built-in command
    if (shell_builtin.find(command_to_check) != shell_builtin.end()) {
        std::cout << command_to_check << " is a shell builtin" << std::endl;
        return;
    }
    
    // 2. Get PATH environment variable
    const char* path_env = std::getenv("PATH");
    if (path_env == nullptr || std::strlen(path_env) == 0) {
        std::cout << command_to_check << ": not found" << std::endl;
        return;
    }
    
    // 3. Split PATH into directories
    std::vector<std::string> directories = splitPath(path_env);
    
    // 4. Search each directory for the executable
    for (const std::string& dir : directories) {
        if (dir.empty()) continue;  // Skip empty directories
        
        // Build full path: directory + separator + command
#ifdef _WIN32
        std::string full_path = dir + "\\" + command_to_check;
        // Try with .exe extension if not already present
        if (full_path.find('.') == std::string::npos) {
            if (isExecutable(full_path + ".exe")) {
                std::cout << command_to_check << " is " << full_path << ".exe" << std::endl;
                return;
            }
        }
#else
        std::string full_path = dir + "/" + command_to_check;
#endif
        
        // Check if file exists and is executable
        if (isExecutable(full_path)) {
            std::cout << command_to_check << " is " << full_path << std::endl;
            return;
        }
    }
    
    // 5. Command not found anywhere
    std::cout << command_to_check << ": not found" << std::endl;
}