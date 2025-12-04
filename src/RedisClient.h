#pragma once

#include <hiredis/hiredis.h>
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>
#include <cstdarg>

class RedisClient {
public:
    // Constructor / Destructor
    RedisClient(const std::string& host = "127.0.0.1", int port = 6379);
    ~RedisClient() = default;

    // Disable copy (connection should be unique)
    RedisClient(const RedisClient&) = delete;
    RedisClient& operator=(const RedisClient&) = delete;

    // Allow move
    RedisClient(RedisClient&&) noexcept = default;
    RedisClient& operator=(RedisClient&&) noexcept = default;

    // ------------------ Low-level command execution ------------------
    std::unique_ptr<redisReply, decltype(&freeReplyObject)>
    execCommand(const char* format, ...);

    // ------------------ String commands ------------------
    void set(const std::string& key, const std::string& value);
    std::string get(const std::string& key);

    // ------------------ Hash commands ------------------
    void hset(const std::string& key, const std::string& field, const std::string& value);
    std::string hget(const std::string& key, const std::string& field);
    void hincrby(const std::string& key, const std::string& field, int increment);
    std::vector<std::pair<std::string, std::string>> hgetall(const std::string& key);
    std::vector<std::string> hgetall_flat(const std::string& key);
    // ------------------ Key management ------------------
    bool exists(const std::string& key);
    void del(const std::string& key);
    void hdel(const std::string& key, const std::string& field);

private:
    std::unique_ptr<redisContext, decltype(&redisFree)> context;
};
