#include "frontend/Lexer.h"
#include "frontend/Parser.h"
#include "backend/Codegen.h"
#include <iostream>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <limits.h>
#include <cstdlib>
#include <cstring>
#endif

using namespace vplus;

std::string readFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void runFile(const std::string& filename, bool debug = false) {
    std::cerr << "Error: Interpreted mode is deprecated!" << std::endl;
    std::cerr << "Please compile your program first:" << std::endl;
    std::cerr << "  vplus -c " << filename << std::endl;
    std::cerr << std::endl;
    std::cerr << "Or use quick compile & run:" << std::endl;
    std::cerr << "  vplus -r " << filename << std::endl;
    std::exit(1);
}

void compileFile(const std::string& filename, const std::string& output, 
                 bool enableProfile = false, bool enableVectorize = false, 
                 bool enableParallel = false, bool enableSIMD = false,
                 bool enableGPU = false, bool enableCUDA = false, 
                 bool enableOpenCL = false, bool enableCache = false,
                 int optLevel = 3) {
    try {
        std::string code = readFile(filename);
        
        std::cout << "Compiling " << filename << " to native code..." << std::endl;
        
        // Lexer
        Lexer lexer(code, filename);
        auto tokens = lexer.tokenize();
        
        // Parser with source code for better errors
        Parser parser(tokens, code, filename);
        auto ast = parser.parse();
        
        // Code generation with optimizations
        CppCodegen codegen;
        codegen.setOptimizationLevel(optLevel);
        codegen.setEnableProfiling(enableProfile);
        codegen.setEnableVectorization(enableVectorize);
        codegen.setEnableParallel(enableParallel);
        codegen.setEnableSIMD(enableSIMD);
        codegen.setEnableGPU(enableGPU);
        codegen.setEnableCUDA(enableCUDA);
        codegen.setEnableOpenCL(enableOpenCL);
        codegen.setEnableCache(enableCache);
        
        std::string cppCode;
        try {
            cppCode = codegen.generate(*ast);
        } catch (const std::exception& e) {
            std::cerr << "\nError: " << e.what() << std::endl;
            std::exit(1);
        }
        
        // Write C++ code to temp file
        std::string tempCpp = "temp_generated.cpp";
        std::ofstream out(tempCpp);
        out << cppCode;
        out.close();
        
        std::cout << "Generated C++ code" << std::endl;
        
        // Get compiler flags from optimizer
        std::string compilerFlags = codegen.getCompilerFlags();
        std::cout << "Compiling with: " << compilerFlags << std::endl;
        
        // Add Windows libraries only if VUI is used
        std::string winLibs = "";
        if (codegen.isVUIUsed()) {
            winLibs = " -lgdi32 -luser32 -lkernel32";
            std::cout << "VUI library: ENABLED" << std::endl;
        }
        
        // Compile with g++ and redirect errors to temp file
        std::string errorFile = "temp_errors.txt";
        
#ifdef _WIN32
        // Windows: Get path to vplus.exe directory and add gcc/bin to PATH
        char exePath[MAX_PATH];
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string exeDir = exePath;
        size_t lastSlash = exeDir.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            exeDir = exeDir.substr(0, lastSlash);
        }
        
        // Add gcc/bin to PATH
        std::string gccBinPath = exeDir + "\\gcc\\bin";
        std::string currentPath = getenv("PATH") ? getenv("PATH") : "";
        std::string newPath = gccBinPath + ";" + currentPath;
        SetEnvironmentVariableA("PATH", newPath.c_str());
        
        std::string compileCmd = "g++ -std=c++17 " + compilerFlags + " -o \"" + output + "\" " + tempCpp + " -static-libgcc -static-libstdc++" + winLibs + " 2> " + errorFile;
#else
        // Linux: Use system g++
        std::string compileCmd = "g++ -std=c++17 " + compilerFlags + " -o \"" + output + "\" " + tempCpp + winLibs + " 2> " + errorFile;
#endif
        
        system(compileCmd.c_str());
        
        // Check if output file was created (more reliable than exit code)
        std::ifstream checkFile(output);
        bool compilationSuccess = checkFile.good();
        checkFile.close();
        
        if (compilationSuccess) {
            std::cout << "========================================" << std::endl;
            std::cout << "Compilation successful!" << std::endl;
            std::cout << "Output: " << output << std::endl;
            if (enableProfile) std::cout << "Profiling: ENABLED" << std::endl;
            if (enableVectorize) std::cout << "Vectorization: ENABLED" << std::endl;
            if (enableParallel) std::cout << "Parallelization (OpenMP): ENABLED" << std::endl;
            if (enableSIMD) std::cout << "SIMD (AVX2/AVX512): ENABLED" << std::endl;
            if (enableGPU) std::cout << "GPU Acceleration: ENABLED" << std::endl;
            if (enableCUDA) std::cout << "CUDA: ENABLED" << std::endl;
            if (enableOpenCL) std::cout << "OpenCL: ENABLED" << std::endl;
            if (enableCache) std::cout << "Cache Optimization: ENABLED" << std::endl;
            std::cout << "========================================" << std::endl;
            
            // Cleanup
            remove(tempCpp.c_str());
            remove(errorFile.c_str());
        } else {
            // Read C++ errors and show user-friendly message
            std::ifstream errFile(errorFile);
            std::string cppErrors;
            if (errFile.is_open()) {
                std::stringstream buffer;
                buffer << errFile.rdbuf();
                cppErrors = buffer.str();
                errFile.close();
            }
            
            std::cerr << "\n========================================" << std::endl;
            std::cerr << "Compilation failed!" << std::endl;
            std::cerr << "========================================" << std::endl;
            
            // Check for common errors and provide helpful messages
            if (cppErrors.find("error:") != std::string::npos) {
                std::cerr << "\nThere are errors in your V+ code." << std::endl;
                std::cerr << "Please check your syntax and try again." << std::endl;
                std::cerr << "\nCommon issues:" << std::endl;
                std::cerr << "  - Missing semicolons" << std::endl;
                std::cerr << "  - Undefined variables or functions" << std::endl;
                std::cerr << "  - Type mismatches" << std::endl;
                std::cerr << "  - Incorrect function calls" << std::endl;
            }
            
            // Show simplified error info (without temp file references)
            if (!cppErrors.empty()) {
                std::cerr << "\nFor debugging, check the generated C++ code in: " << tempCpp << std::endl;
            }
            
            std::cerr << "========================================" << std::endl;
            
            // Cleanup error file
            remove(errorFile.c_str());
            std::exit(1);
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        std::exit(1);
    }
}

void compileAndRun(const std::string& filename, bool enableProfile = false, 
                   bool enableVectorize = false, bool enableParallel = false, 
                   bool enableSIMD = false, bool enableGPU = false, 
                   bool enableCUDA = false, bool enableOpenCL = false,
                   bool enableCache = false, int optLevel = 3) {
    // Generate temp exe name
#ifdef _WIN32
    std::string tempExe = "temp_run_" + std::to_string(GetTickCount()) + ".exe";
#else
    std::string tempExe = "temp_run_" + std::to_string(time(nullptr));
#endif
    
    // Compile
    compileFile(filename, tempExe, enableProfile, enableVectorize, enableParallel, 
                enableSIMD, enableGPU, enableCUDA, enableOpenCL, enableCache, optLevel);
    
    std::cout << "\nRunning..." << std::endl;
    std::cout << "========================================" << std::endl;
    
    // Run
#ifdef _WIN32
    int result = system(tempExe.c_str());
#else
    std::string runCmd = "./" + tempExe;
    int result = system(runCmd.c_str());
#endif
    
    // Cleanup
    remove(tempExe.c_str());
    
    std::exit(result);
}

void repl() {
    std::cout << "V+ REPL is not available in compiled mode." << std::endl;
    std::cout << "V+ is a compiled language for maximum performance!" << std::endl;
    std::cout << std::endl;
    std::cout << "Use: vplus -r <file.vp> for quick compile & run" << std::endl;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Set console to UTF-8 on Windows
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    
    bool debug = false;
    bool compile = false;
    bool compileRun = false;
    bool enableProfile = false;
    bool enableVectorize = false;
    bool enableParallel = false;
    bool enableSIMD = false;
    bool enableGPU = false;
    bool enableCUDA = false;
    bool enableOpenCL = false;
    bool enableCache = false;
    int optLevel = 3;
    std::string filename;
    std::string output;
    
    // Parse arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-i" || arg == "--interactive") {
            std::cout << "V+ REPL v2.0" << std::endl;
            std::cout << "Type 'exit' to quit" << std::endl;
            std::cout << std::endl;
            repl();
            return 0;
        } else if (arg == "-d" || arg == "--debug") {
            debug = true;
        } else if (arg == "-c" || arg == "--compile") {
            compile = true;
        } else if (arg == "-r" || arg == "--run") {
            compileRun = true;
        } else if (arg == "--profile") {
            enableProfile = true;
        } else if (arg == "--vectorize") {
            enableVectorize = true;
        } else if (arg == "--parallel") {
            enableParallel = true;
        } else if (arg == "--simd") {
            enableSIMD = true;
        } else if (arg == "--gpu") {
            enableGPU = true;
        } else if (arg == "--cuda") {
            enableCUDA = true;
            enableGPU = true;
        } else if (arg == "--opencl") {
            enableOpenCL = true;
            enableGPU = true;
        } else if (arg == "--cache") {
            enableCache = true;
        } else if (arg == "--optimize") {
            if (i + 1 < argc) {
                std::string level = argv[++i];
                if (level == "max") {
                    optLevel = 3;
                    enableVectorize = true;
                    enableSIMD = true;
                    enableCache = true;
                } else if (level == "ultra") {
                    optLevel = 3;
                    enableVectorize = true;
                    enableSIMD = true;
                    enableParallel = true;
                    enableCache = true;
                } else if (level == "extreme") {
                    optLevel = 3;
                    enableVectorize = true;
                    enableSIMD = true;
                    enableParallel = true;
                    enableCache = true;
                    enableGPU = true;
                } else {
                    optLevel = std::stoi(level);
                }
            }
        } else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                output = argv[++i];
            }
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "V+ Programming Language - Native Compiler" << std::endl;
            std::cout << std::endl;
            std::cout << "Usage:" << std::endl;
            std::cout << "  vplus -c <file.vp>               Compile to native executable" << std::endl;
            std::cout << "  vplus -c <file.vp> -o <out.exe>  Compile with custom output" << std::endl;
            std::cout << "  vplus -r <file.vp>               Compile and run immediately" << std::endl;
            std::cout << "  vplus -h, --help                 Show this help" << std::endl;
            std::cout << std::endl;
            std::cout << "Optimization Flags:" << std::endl;
            std::cout << "  --profile                        Enable profiling" << std::endl;
            std::cout << "  --vectorize                      Enable loop vectorization" << std::endl;
            std::cout << "  --parallel                       Enable multi-threading (OpenMP)" << std::endl;
            std::cout << "  --simd                           Enable SIMD instructions (AVX2/AVX512)" << std::endl;
            std::cout << "  --gpu                            Enable GPU acceleration" << std::endl;
            std::cout << "  --cuda                           Enable CUDA (NVIDIA GPU)" << std::endl;
            std::cout << "  --opencl                         Enable OpenCL (Universal GPU)" << std::endl;
            std::cout << "  --cache                          Enable cache optimization" << std::endl;
            std::cout << "  --optimize <level>               Set optimization (0-3, max, ultra, extreme)" << std::endl;
            std::cout << std::endl;
            std::cout << "Examples:" << std::endl;
            std::cout << "  vplus -c program.vp              # Basic compilation" << std::endl;
            std::cout << "  vplus -r program.vp              # Compile & run" << std::endl;
            std::cout << "  vplus -c program.vp --profile    # With profiling" << std::endl;
            std::cout << "  vplus -c program.vp --simd       # With SIMD" << std::endl;
            std::cout << "  vplus -c program.vp --parallel   # Multi-threading" << std::endl;
            std::cout << "  vplus -c program.vp --cuda       # GPU acceleration (CUDA)" << std::endl;
            std::cout << "  vplus -c program.vp --cache      # Cache optimization" << std::endl;
            std::cout << "  vplus -c program.vp --optimize max      # Maximum optimization" << std::endl;
            std::cout << "  vplus -c program.vp --optimize ultra    # All CPU optimizations" << std::endl;
            std::cout << "  vplus -c program.vp --optimize extreme  # CPU + GPU" << std::endl;
            std::cout << std::endl;
            std::cout << "V+ is a compiled language for maximum performance!" << std::endl;
            std::cout << "Native executables run as fast as C++." << std::endl;
            std::cout << std::endl;
            return 0;
        } else {
            filename = arg;
        }
    }
    
    if (filename.empty()) {
        std::cout << "V+ Native Compiler" << std::endl;
        std::cout << "Type 'vplus --help' for usage" << std::endl;
        std::cout << std::endl;
        return 1;
    } else if (compileRun) {
        // Compile and run mode
        compileAndRun(filename);
    } else if (compile) {
        // Compile mode
        if (output.empty()) {
            // Generate output name from input
            size_t lastDot = filename.find_last_of('.');
            if (lastDot != std::string::npos) {
                output = filename.substr(0, lastDot) + ".exe";
            } else {
                output = filename + ".exe";
            }
        }
        compileFile(filename, output, enableProfile, enableVectorize, enableParallel, 
                    enableSIMD, enableGPU, enableCUDA, enableOpenCL, enableCache, optLevel);
    } else {
        // Default: show error
        runFile(filename, debug);
    }
    
    return 0;
}
