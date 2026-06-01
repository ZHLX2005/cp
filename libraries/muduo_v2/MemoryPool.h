#pragma once

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>
#include <algorithm>

namespace muduo {

class MemoryPool {
public:
    explicit MemoryPool(size_t blockSize, size_t initialBlocks = 64);
    ~MemoryPool();

    void* allocate();
    void deallocate(void* ptr);

    size_t blockSize() const { return blockSize_; }
    size_t totalBlocks() const { return totalBlocks_; }
    size_t freeBlocks() const { return freeBlocks_; }

private:
    struct Block {
        Block* next;
    };

    void expandPool(size_t initialBlocks);

    size_t blockSize_;
    size_t totalBlocks_;
    size_t freeBlocks_;
    Block* freeList_;
    std::mutex mutex_;
};

inline MemoryPool::MemoryPool(size_t blockSize, size_t initialBlocks)
    : blockSize_(blockSize),
      totalBlocks_(0),
      freeBlocks_(0),
      freeList_(nullptr) {
    if (blockSize < sizeof(Block)) {
        blockSize_ = sizeof(Block);
    }
    expandPool(initialBlocks);
}

inline MemoryPool::~MemoryPool() {
    while (freeList_) {
        Block* block = freeList_;
        freeList_ = freeList_->next;
        ::free(block);
    }
}

inline void* MemoryPool::allocate() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (!freeList_) {
        expandPool(16);
    }

    Block* block = freeList_;
    freeList_ = freeList_->next;
    --freeBlocks_;

    return block;
}

inline void MemoryPool::deallocate(void* ptr) {
    if (!ptr) return;

    std::lock_guard<std::mutex> lock(mutex_);

    Block* block = static_cast<Block*>(ptr);
    block->next = freeList_;
    freeList_ = block;
    ++freeBlocks_;
}

inline void MemoryPool::expandPool(size_t blocksToAllocate) {
    for (size_t i = 0; i < blocksToAllocate; ++i) {
        void* mem = ::malloc(blockSize_);
        if (!mem) {
            break;
        }
        Block* block = static_cast<Block*>(mem);
        block->next = freeList_;
        freeList_ = block;
        ++totalBlocks_;
        ++freeBlocks_;
    }
}

template<typename T>
class ObjectPool {
public:
    template<typename... Args>
    T* create(Args&&... args) {
        void* mem = pool_.allocate();
        return new (mem) T(std::forward<Args>(args)...);
    }

    void destroy(T* obj) {
        if (obj) {
            obj->~T();
            pool_.deallocate(obj);
        }
    }

    size_t blockSize() const { return pool_.blockSize(); }

private:
    MemoryPool pool_;
};

} // namespace muduo
