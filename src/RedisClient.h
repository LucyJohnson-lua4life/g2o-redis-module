#pragma once

#include <hiredis/hiredis.h>
#include <memory>
#include <string>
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

    // Low-level command execution
    std::unique_ptr<redisReply, decltype(&freeReplyObject)>
    execCommand(const char* format, ...);

    // High-level helpers
    void set(const std::string& key, const std::string& value);
    std::string get(const std::string& key);



private:
    std::unique_ptr<redisContext, decltype(&redisFree)> context;
};