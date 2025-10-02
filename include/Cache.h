#ifndef CACHE_H
#define CACHE_H

#include <cstdint>
#include <vector>
#include <list>
#include <unordered_map>
#include <string>

struct CacheConfig {
    int size;               // Cache capacity (Bytes)
    int block_size;         // Block size (Bytes)
    int associativity;      // associablity
    int hit_latency;        // hit latency
    int miss_latency;       // miss latency
    std::string policy;     // replace strategy: "LRU" or "FIFO"
};

struct CacheStats {
    int64_t accesses;
    int64_t hits;
    int64_t misses;
    int64_t write_backs;
    int64_t cycles;
    
    CacheStats() : accesses(0), hits(0), misses(0), write_backs(0), cycles(0) {}
};

class Cache {
private:
    struct CacheBlock {
        bool valid;
        bool dirty;
        int tag;           // 改为int类型
        int address;       // 改为int类型
        
        CacheBlock() : valid(false), dirty(false), tag(0), address(0) {}
    };
    
    struct CacheSet {
        std::list<CacheBlock> blocks;
        std::unordered_map<int, typename std::list<CacheBlock>::iterator> tag_map; // 改为int类型
    };
    
    CacheConfig config;
    CacheStats stats;
    std::vector<CacheSet> sets;
    
    int num_sets;
    int index_bits;
    int offset_bits;
    int tag_bits;
    
    // 计算地址的各个部分
    int getTag(int address) const;
    int getIndex(int address) const;
    int getOffset(int address) const;
    
    // 替换算法
    void replaceBlock(int index, int tag, int address, bool is_write);
    
public:
    Cache(const CacheConfig& config);
    ~Cache() = default;
    
    // 访问Cache
    bool access(int address, bool is_write = false);  // 改为int类型
    
    // 获取统计信息
    CacheStats getStats() const;
    void printStats() const;
    void resetStats();
    
    // 获取配置信息
    CacheConfig getConfig() const;
};

#endif // CACHE_H