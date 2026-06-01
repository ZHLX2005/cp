#pragma once

#include "noncopyable.h"
#include "Atomic.h"
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <list>
#include <vector>
#include <cstddef>

namespace muduo {

template<typename Key, typename Value>
class ConcurrentHashMap : noncopyable {
public:
    ConcurrentHashMap(size_t numBuckets = 16, size_t numShards = 4)
        : numShards_(numShards),
          buckets_(numShards_),
          shardLocks_(numShards_) {
        for (size_t i = 0; i < numShards_; ++i) {
            buckets_[i].resize(numBuckets / numShards_);
        }
    }

    struct ValueWrapper {
        Value value;
        uint64_t version;
        bool deleted;
    };

    bool get(const Key& key, Value* value) const {
        size_t shard = getShard(key);
        std::shared_lock<std::shared_mutex> lock(shardLocks_[shard]);

        const auto& bucket = buckets_[shard];
        size_t bucketIndex = getBucketIndex(key, bucket.size());
        for (const auto& [k, wrapper] : bucket[bucketIndex]) {
            if (k == key && !wrapper.deleted) {
                if (value) *value = wrapper.value;
                return true;
            }
        }
        return false;
    }

    bool put(const Key& key, const Value& value) {
        size_t shard = getShard(key);
        std::unique_lock<std::shared_mutex> lock(shardLocks_[shard]);

        auto& bucket = buckets_[shard];
        size_t bucketIndex = getBucketIndex(key, bucket.size());
        auto& list = bucket[bucketIndex];

        for (auto& [k, wrapper] : list) {
            if (k == key) {
                wrapper.value = value;
                wrapper.version++;
                wrapper.deleted = false;
                return true;
            }
        }

        list.emplace_back(key, ValueWrapper{value, 1, false});
        return false;
    }

    bool remove(const Key& key) {
        size_t shard = getShard(key);
        std::unique_lock<std::shared_mutex> lock(shardLocks_[shard]);

        auto& bucket = buckets_[shard];
        size_t bucketIndex = getBucketIndex(key, bucket.size());
        auto& list = bucket[bucketIndex];

        for (auto& [k, wrapper] : list) {
            if (k == key) {
                wrapper.deleted = true;
                return true;
            }
        }
        return false;
    }

    size_t size() const {
        size_t total = 0;
        for (size_t i = 0; i < numShards_; ++i) {
            std::shared_lock<std::shared_mutex> lock(shardLocks_[i]);
            for (const auto& bucketList : buckets_[i]) {
                for (const auto& [k, wrapper] : bucketList) {
                    (void)k;
                    if (!wrapper.deleted) ++total;
                }
            }
        }
        return total;
    }

    void clear() {
        for (size_t i = 0; i < numShards_; ++i) {
            std::unique_lock<std::shared_mutex> lock(shardLocks_[i]);
            for (auto& bucketList : buckets_[i]) {
                bucketList.clear();
            }
        }
    }

private:
    size_t getShard(const Key& key) const {
        return std::hash<Key>{}(key) % numShards_;
    }

    template<typename K>
    size_t getBucketIndex(const K& key, size_t numBuckets) const {
        return std::hash<K>{}(key) % numBuckets;
    }

    size_t numShards_;
    std::vector<std::vector<std::list<std::pair<Key, ValueWrapper>>>> buckets_;
    mutable std::vector<std::shared_mutex> shardLocks_;
};

} // namespace muduo
