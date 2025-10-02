#include "Cache.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

Cache::Cache(const CacheConfig& config) : config(config) {
    // validate config settings
    if (config.size <= 0 || config.block_size <= 0 || config.associativity <= 0) {
        throw std::invalid_argument("Invalid cache configuration: all parameters must be positive");
    }
    
    // calculate Cache parameters
    int total_blocks = config.size / config.block_size;
    num_sets = total_blocks / config.associativity;
    
    if (num_sets <= 0) {
        throw std::invalid_argument("Cache too small for given associativity");
    }
    
    // validate the size of block is power of 2
    if ((config.block_size & (config.block_size - 1)) != 0) {
        throw std::invalid_argument("Block size must be a power of 2");
    }
    
    // calculate bit range size
    offset_bits = static_cast<int>(log2(config.block_size));
    index_bits = static_cast<int>(log2(num_sets));
    tag_bits = 32 - index_bits - offset_bits;  // assume 32-bit address space
    
    // initialize cache set
    sets.resize(num_sets);
    
    std::cout << "Cache initialized: " << num_sets << " sets, " 
              << offset_bits << " offset bits, " << index_bits 
              << " index bits, " << tag_bits << " tag bits" << std::endl;
}

// get data segment

int Cache::getTag(int address) const {
    unsigned int u_address = static_cast<unsigned int>(address);
    return static_cast<int>(u_address >> (index_bits + offset_bits));
}

int Cache::getIndex(int address) const {
    unsigned int u_address = static_cast<unsigned int>(address);
    unsigned int index_mask = (1u << index_bits) - 1;
    return static_cast<int>((u_address >> offset_bits) & index_mask);
}

int Cache::getOffset(int address) const {
    unsigned int u_address = static_cast<unsigned int>(address);
    unsigned int offset_mask = (1u << offset_bits) - 1;
    return static_cast<int>(u_address & offset_mask);
}

bool Cache::access(int address, bool is_write) {
    if (address < 0) {
        // 可以处理负地址，或者抛出异常
        // 这里我们将其视为有效地址，使用二进制补码表示
    }
    
    stats.accesses++;
    
    int index = getIndex(address);
    int tag = getTag(address);

    if (index < 0 || index >= num_sets) {
        throw std::out_of_range("Cache index out of range");
    }
    
    auto& set = sets[index];

    auto it = set.tag_map.find(tag);
    if (it != set.tag_map.end()) {
        stats.hits++;
        stats.cycles += config.hit_latency;
        
        auto block_it = it->second;
        
        if (is_write) {
            block_it->dirty = true;
        }

        if (config.policy == "LRU") {
            set.blocks.splice(set.blocks.begin(), set.blocks, block_it);
        }
        
        return true; // hit
    } else {

        stats.misses++;
        stats.cycles += config.miss_latency;
        
        replaceBlock(index, tag, address, is_write);
        return false; // miss
    }
}

void Cache::replaceBlock(int index, int tag, int address, bool is_write) {
    auto& set = sets[index];
    
    // address granularity
    int aligned_address = address & ~((1 << offset_bits) - 1);
    
    // if cache set is not full, directly add new block
    if (static_cast<int> (set.blocks.size()) < config.associativity) {
        CacheBlock new_block;
        new_block.valid = true;
        new_block.dirty = is_write;
        new_block.tag = tag;
        new_block.address = aligned_address;
        
        set.blocks.push_front(new_block);
        set.tag_map[tag] = set.blocks.begin();
        return;
    }
    
    // block is full, init replace logic
    auto victim_it = set.blocks.end();
    victim_it--; 
    
    // check whether requires write back
    if (victim_it->valid && victim_it->dirty) {
        stats.write_backs++;
    }
    
    // erase blocks to be erased
    set.tag_map.erase(victim_it->tag);
    
    // update blocks to be replaced
    victim_it->valid = true;
    victim_it->dirty = is_write;
    victim_it->tag = tag;
    victim_it->address = aligned_address;
    
    // update mapping 
    set.tag_map[tag] = victim_it;
    
    // change block order (software simulator logic)
    if (config.policy == "LRU") {
        set.blocks.splice(set.blocks.begin(), set.blocks, victim_it);
    }
}

CacheStats Cache::getStats() const {
    return stats;
}

void Cache::printStats() const {
    double hit_rate = (stats.accesses > 0) ? 
        (static_cast<double>(stats.hits) / stats.accesses * 100.0) : 0.0;
    
    std::cout << "=== Cache Statistics ===" << std::endl;
    std::cout << "Total Accesses: " << stats.accesses << std::endl;
    std::cout << "Hits: " << stats.hits << std::endl;
    std::cout << "Misses: " << stats.misses << std::endl;
    std::cout << "Hit Rate: " << hit_rate << "%" << std::endl;
    std::cout << "Write Backs: " << stats.write_backs << std::endl;
    std::cout << "Total Cycles: " << stats.cycles << std::endl;
    std::cout << "========================" << std::endl;
}

void Cache::resetStats() {
    stats = CacheStats();
}

CacheConfig Cache::getConfig() const {
    return config;
}