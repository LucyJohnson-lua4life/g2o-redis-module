#include "RedisClient.h"

RedisClient::RedisClient(const std::string& host, int port)
    : context(nullptr, &redisFree)
{
    redisContext* ctx = redisConnect(host.c_str(), port);
    if (!ctx || ctx->err) {
        std::string errMsg = ctx ? ctx->errstr : "Can't allocate redisContext";
        throw std::runtime_error("Redis connection failed: " + errMsg);
    }
    context.reset(ctx);
}

std::unique_ptr<redisReply, decltype(&freeReplyObject)>
RedisClient::execCommand(const char* format, ...) {
    va_list args;
    va_start(args, format);
    redisReply* reply = static_cast<redisReply*>(
        redisvCommand(context.get(), format, args)
    );
    va_end(args);

    if (!reply) {
        throw std::runtime_error("Redis command failed");
    }

    return std::unique_ptr<redisReply, decltype(&freeReplyObject)>(reply, &freeReplyObject);
}

void RedisClient::set(const std::string& key, const std::string& value) {
    auto reply = execCommand("SET %s %s", key.c_str(), value.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        throw std::runtime_error("Redis SET failed: " + std::string(reply->str));
    }
}

std::string RedisClient::get(const std::string& key) {
    auto reply = execCommand("GET %s", key.c_str());
    if (reply->type == REDIS_REPLY_NIL) {
        return ""; // key does not exist
    }
    if (reply->type != REDIS_REPLY_STRING) {
        throw std::runtime_error("Redis GET unexpected reply type");
    }
    return std::string(reply->str, reply->len);
}

