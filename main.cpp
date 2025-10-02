#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <cstdint>
#include "Cache.h"

class TraceGenerator {
private:
    std::mt19937 rng;
    
public:
    TraceGenerator(int seed = 1234) : rng(seed) {}
    
    // 生成随机访问序列
    std::vector<std::pair<int, bool>> generateRandomTrace(
        int num_accesses, 
        int max_address = 0x100000, // 1MB地址空间
        double write_ratio = 0.3) {
        
        std::vector<std::pair<int, bool>> trace;
        std::uniform_int_distribution<int> addr_dist(0, max_address - 1);
        std::uniform_real_distribution<double> write_dist(0.0, 1.0);
        
        for (int i = 0; i < num_accesses; ++i) {
            int address = addr_dist(rng);
            // 对齐到4字节边界
            address = address & ~0x3;
            bool is_write = (write_dist(rng) < write_ratio);
            trace.emplace_back(address, is_write);
        }
        
        return trace;
    }
    
    // 生成具有局部性的访问序列
    std::vector<std::pair<int, bool>> generateLocalizedTrace(
        int num_accesses,
        int working_set_size = 4096, // 4KB工作集
        double write_ratio = 0.3) {
        
        std::vector<std::pair<int, bool>> trace;
        std::uniform_int_distribution<int> base_dist(0, 0x100000 - working_set_size);
        std::uniform_int_distribution<int> offset_dist(0, working_set_size - 4);
        std::uniform_real_distribution<double> write_dist(0.0, 1.0);
        
        int base_addr = base_dist(rng);
        
        for (int i = 0; i < num_accesses; ++i) {
            int offset = offset_dist(rng);
            int address = base_addr + offset;
            // 对齐到4字节边界
            address = address & ~0x3;
            bool is_write = (write_dist(rng) < write_ratio);
            trace.emplace_back(address, is_write);
        }
        
        return trace;
    }
    
    // 生成步长访问模式
    std::vector<std::pair<int, bool>> generateStridedTrace(
        int num_accesses,
        int start_addr = 0,
        int stride = 64,
        double write_ratio = 0.3) {
        
        std::vector<std::pair<int, bool>> trace;
        std::uniform_real_distribution<double> write_dist(0.0, 1.0);
        
        for (int i = 0; i < num_accesses; ++i) {
            int address = start_addr + i * stride;
            // 检查是否溢出
            if (address < 0) {
                address = 0;  // 防止负地址
            }
            bool is_write = (write_dist(rng) < write_ratio);
            trace.emplace_back(address, is_write);
        }
        
        return trace;
    }
    
    // 保存trace到文件
    void saveTraceToFile(const std::vector<std::pair<int, bool>>& trace, 
                        const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open file " << filename << std::endl;
            return;
        }
        
        for (const auto& access : trace) {
            file << (access.second ? "W " : "R ") 
                 << std::hex << "0x" << access.first << std::dec << std::endl;
        }
        
        file.close();
        std::cout << "Trace saved to " << filename << std::endl;
    }
};

void runCacheTest(Cache& cache, const std::vector<std::pair<int, bool>>& trace) {
    std::cout << "Running cache simulation..." << std::endl;
    
    for (const auto& access : trace) {
        try {
            cache.access(access.first, access.second);
        } catch (const std::exception& e) {
            std::cerr << "Error during cache access: " << e.what() << std::endl;
            break;
        }
    }
    
    cache.printStats();
}

int main() {
    try {
        // 初始化Trace生成器
        TraceGenerator trace_gen;
        
        // 生成不同的trace模式
        auto random_trace = trace_gen.generateRandomTrace(10000, 0x100000, 0.2);
        auto localized_trace = trace_gen.generateLocalizedTrace(10000, 8192, 0.2);
        auto strided_trace = trace_gen.generateStridedTrace(10000, 0x1000, 128, 0.2);
        
        // 保存trace到文件
        trace_gen.saveTraceToFile(random_trace, "random_trace.txt");
        trace_gen.saveTraceToFile(localized_trace, "localized_trace.txt");
        trace_gen.saveTraceToFile(strided_trace, "strided_trace.txt");
        
        // 配置Cache
        CacheConfig config;
        config.size = 16384;        // 16KB Cache
        config.block_size = 64;     // 64字节块
        config.associativity = 4;   // 4路组相联
        config.hit_latency = 1;     // 1周期命中延迟
        config.miss_latency = 10;   // 10周期缺失延迟
        config.policy = "LRU";      // LRU替换策略
        
        // 测试不同的Cache配置
        std::cout << "\n=== Testing Random Access Pattern ===" << std::endl;
        Cache cache1(config);
        runCacheTest(cache1, random_trace);
        
        std::cout << "\n=== Testing Localized Access Pattern ===" << std::endl;
        Cache cache2(config);
        runCacheTest(cache2, localized_trace);
        
        std::cout << "\n=== Testing Strided Access Pattern ===" << std::endl;
        Cache cache3(config);
        runCacheTest(cache3, strided_trace);
        
        // 测试不同的关联度
        std::cout << "\n=== Testing Different Associativity ===" << std::endl;
        for (int assoc : {1, 2, 4, 8}) {
            config.associativity = assoc;
            std::cout << "Associativity: " << assoc << std::endl;
            Cache cache_assoc(config);
            runCacheTest(cache_assoc, random_trace);
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Program error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}