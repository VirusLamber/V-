#ifndef VPLUS_OPTIMIZER_H
#define VPLUS_OPTIMIZER_H

#include <string>
#include <sstream>
#include <vector>

namespace vplus {

// Optimization flags
struct OptimizationFlags {
    bool enableSIMD = false;
    bool enableParallel = false;
    bool enableProfiling = false;
    bool enableVectorization = false;
    bool aggressiveInline = false;
    bool enableGPU = false;
    bool enableCUDA = false;
    bool enableOpenCL = false;
    bool enableCacheOptimization = false;
    bool enablePrefetch = false;
    bool enableLoopFusion = false;
    bool enableAutoParallel = false;
    int optimizationLevel = 3; // -O3 by default
    int cacheLineSize = 64; // Default cache line size
};

class Optimizer {
private:
    OptimizationFlags flags;
    std::stringstream pragmas;
    std::stringstream includes;
    
public:
    Optimizer() {
        // Default optimizations
        flags.optimizationLevel = 3;
    }
    
    void enableSIMD() {
        flags.enableSIMD = true;
        includes << "#include <immintrin.h>\n"; // AVX/SSE
    }
    
    void enableParallel() {
        flags.enableParallel = true;
        flags.enableAutoParallel = true;
        includes << "#include <omp.h>\n"; // OpenMP
    }
    
    void enableGPU() {
        flags.enableGPU = true;
    }
    
    void enableCUDA() {
        flags.enableCUDA = true;
        flags.enableGPU = true;
        includes << "#ifdef __CUDACC__\n";
        includes << "#include <cuda_runtime.h>\n";
        includes << "#include <device_launch_parameters.h>\n";
        includes << "#endif\n";
    }
    
    void enableOpenCL() {
        flags.enableOpenCL = true;
        flags.enableGPU = true;
        includes << "#ifdef USE_OPENCL\n";
        includes << "#include <CL/cl.h>\n";
        includes << "#endif\n";
    }
    
    void enableCacheOptimization() {
        flags.enableCacheOptimization = true;
        flags.enablePrefetch = true;
        includes << "#include <xmmintrin.h>\n"; // For _mm_prefetch
    }
    
    void enableLoopFusion() {
        flags.enableLoopFusion = true;
    }
    
    void enableProfiling() {
        flags.enableProfiling = true;
        includes << "#include <chrono>\n";
        includes << "#include <iostream>\n";
    }
    
    void enableVectorization() {
        flags.enableVectorization = true;
        pragmas << "#pragma GCC optimize(\"tree-vectorize\")\n";
        pragmas << "#pragma GCC optimize(\"unroll-loops\")\n";
    }
    
    void setOptimizationLevel(int level) {
        flags.optimizationLevel = level;
    }
    
    std::string getCompilerFlags() {
        std::stringstream flags_str;
        flags_str << "-O" << flags.optimizationLevel;
        
        if (flags.enableSIMD) {
            flags_str << " -mavx2 -mfma -mavx512f";
        }
        
        if (flags.enableParallel || flags.enableAutoParallel) {
            flags_str << " -fopenmp";
        }
        
        if (flags.enableVectorization) {
            flags_str << " -ftree-vectorize -funroll-loops -floop-parallelize-all";
        }
        
        if (flags.aggressiveInline) {
            flags_str << " -finline-functions -finline-limit=1000";
        }
        
        if (flags.enableCacheOptimization) {
            flags_str << " -fprefetch-loop-arrays -foptimize-sibling-calls";
        }
        
        if (flags.enableLoopFusion) {
            flags_str << " -floop-nest-optimize -ftree-loop-distribution";
        }
        
        // Advanced optimizations
        flags_str << " -march=native -mtune=native"; // Use all CPU features
        flags_str << " -ffast-math"; // Aggressive math optimizations
        // flags_str << " -flto"; // Link-time optimization (disabled - causes issues with some MinGW versions)
        
        return flags_str.str();
    }
    
    std::string getIncludes() {
        return includes.str();
    }
    
    std::string getPragmas() {
        return pragmas.str();
    }
    
    // Generate profiling code
    std::string generateProfilingStart(const std::string& functionName) {
        if (!flags.enableProfiling) return "";
        
        std::stringstream code;
        code << "    auto __prof_start_" << functionName << " = std::chrono::high_resolution_clock::now();\n";
        return code.str();
    }
    
    std::string generateProfilingEnd(const std::string& functionName) {
        if (!flags.enableProfiling) return "";
        
        std::stringstream code;
        code << "    auto __prof_end_" << functionName << " = std::chrono::high_resolution_clock::now();\n";
        code << "    auto __prof_duration_" << functionName << " = std::chrono::duration_cast<std::chrono::microseconds>(__prof_end_" << functionName << " - __prof_start_" << functionName << ").count();\n";
        code << "    std::cout << \"[PROFILE] " << functionName << ": \" << __prof_duration_" << functionName << " << \" μs\" << std::endl;\n";
        return code.str();
    }
    
    // Generate parallel for loop with OpenMP
    std::string generateParallelFor(const std::string& loopVar = "i", bool reduction = false, const std::string& reductionVar = "") {
        if (!flags.enableParallel && !flags.enableAutoParallel) return "";
        
        std::stringstream code;
        code << "#pragma omp parallel for";
        
        if (reduction && !reductionVar.empty()) {
            code << " reduction(+:" << reductionVar << ")";
        }
        
        code << " schedule(dynamic)\n";
        return code.str();
    }
    
    // Generate SIMD hints
    std::string generateSIMDHints() {
        if (!flags.enableSIMD) return "";
        std::stringstream code;
        code << "#pragma GCC ivdep\n"; // Ignore vector dependencies
        code << "#pragma GCC optimize(\"unroll-loops\")\n";
        return code.str();
    }
    
    // Generate cache prefetch
    std::string generatePrefetch(const std::string& arrayName, const std::string& index, int ahead = 8) {
        if (!flags.enableCacheOptimization) return "";
        
        std::stringstream code;
        code << "    _mm_prefetch((const char*)&" << arrayName << "[" << index << " + " << ahead << "], _MM_HINT_T0);\n";
        return code.str();
    }
    
    // Generate cache-aligned allocation
    std::string generateAlignedAlloc(const std::string& type, const std::string& name, const std::string& size) {
        if (!flags.enableCacheOptimization) {
            return "    " + type + "* " + name + " = new " + type + "[" + size + "];\n";
        }
        
        std::stringstream code;
        code << "    alignas(" << flags.cacheLineSize << ") " << type << "* " << name;
        code << " = static_cast<" << type << "*>(aligned_alloc(" << flags.cacheLineSize << ", " << size << " * sizeof(" << type << ")));\n";
        return code.str();
    }
    
    // Generate GPU kernel launch (CUDA)
    std::string generateCUDAKernel(const std::string& kernelName, const std::string& params) {
        if (!flags.enableCUDA) return "";
        
        std::stringstream code;
        code << "#ifdef __CUDACC__\n";
        code << "__global__ void " << kernelName << "_kernel(" << params << ") {\n";
        code << "    int idx = blockIdx.x * blockDim.x + threadIdx.x;\n";
        code << "    // GPU computation here\n";
        code << "}\n";
        code << "#endif\n";
        return code.str();
    }
    
    // Generate OpenCL kernel
    std::string generateOpenCLKernel(const std::string& kernelName) {
        if (!flags.enableOpenCL) return "";
        
        std::stringstream code;
        code << "#ifdef USE_OPENCL\n";
        code << "const char* " << kernelName << "_kernel_source = R\"(\n";
        code << "__kernel void " << kernelName << "(__global int* data) {\n";
        code << "    int gid = get_global_id(0);\n";
        code << "    // OpenCL computation here\n";
        code << "}\n";
        code << ")\";\n";
        code << "#endif\n";
        return code.str();
    }
    
    // Generate loop unrolling pragma
    std::string generateLoopUnroll(int factor = 4) {
        std::stringstream code;
        code << "#pragma GCC unroll " << factor << "\n";
        return code.str();
    }
    
    // Generate memory alignment directive
    std::string generateAlignment() {
        if (!flags.enableCacheOptimization) return "";
        return "__attribute__((aligned(" + std::to_string(flags.cacheLineSize) + "))) ";
    }
};

} // namespace vplus

#endif // VPLUS_OPTIMIZER_H
