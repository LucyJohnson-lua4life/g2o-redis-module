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

// ---------------- Generic command ----------------
std::unique_ptr<redisReply, decltype(&freeReplyObject)>
RedisClient::execCommand(const char* format, ...) {
    va_list args;
    va_start(args, format);

    va_list args_copy;
    va_copy(args_copy, args); // required on some platforms
    redisReply* reply = static_cast<redisReply*>(redisvCommand(context.get(), format, args_copy));
    va_end(args_copy);
    va_end(args);

    if (!reply) {
        throw std::runtime_error("Redis command failed");
    }

    return std::unique_ptr<redisReply, decltype(&freeReplyObject)>(reply, &freeReplyObject);
}

// ---------------- String commands ----------------
void RedisClient::set(const std::string& key, const std::string& value) {
    auto reply = execCommand("SET %s %s", key.c_str(), value.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        throw std::runtime_error("Redis SET failed: " + std::string(reply->str));
    }
}

std::string RedisClient::get(const std::string& key) {
    auto reply = execCommand("GET %s", key.c_str());
    if (reply->type == REDIS_REPLY_NIL) return "";
    if (reply->type != REDIS_REPLY_STRING) throw std::runtime_error("Redis GET unexpected reply type");
    return std::string(reply->str, reply->len);
}

// ---------------- Hash commands ----------------
void RedisClient::hset(const std::string& key, const std::string& field, const std::string& value) {
    auto reply = execCommand("HSET %s %s %s", key.c_str(), field.c_str(), value.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        throw std::runtime_error("Redis HSET failed: " + std::string(reply->str));
    }
}

std::string RedisClient::hget(const std::string& key, const std::string& field) {
    auto reply = execCommand("HGET %s %s", key.c_str(), field.c_str());
    if (reply->type == REDIS_REPLY_NIL) return "";
    if (reply->type != REDIS_REPLY_STRING) return "";
    return std::string(reply->str, reply->len);
}

void RedisClient::hincrby(const std::string& key, const std::string& field, int increment) {
    auto reply = execCommand("HINCRBY %s %s %d", key.c_str(), field.c_str(), increment);
    if (reply->type == REDIS_REPLY_ERROR) {
        throw std::runtime_error("Redis HINCRBY failed: " + std::string(reply->str));
    }
}

std::vector<std::pair<std::string, std::string>> RedisClient::hgetall(const std::string& key) {
    auto reply = execCommand("HGETALL %s", key.c_str());
    if (reply->type != REDIS_REPLY_ARRAY) {
        throw std::runtime_error("Redis HGETALL unexpected reply type");
    }

    std::vector<std::pair<std::string, std::string>> result;
    for (size_t i = 0; i < reply->elements; i += 2) {
        if (!reply->element[i] || !reply->element[i + 1]) continue;
        std::string field(reply->element[i]->str, reply->element[i]->len);
        std::string value(reply->element[i + 1]->str, reply->element[i + 1]->len);
        result.emplace_back(field, value);
    }
    return result;
}

std::vector<std::string> RedisClient::hgetall_flat(const std::string& key) {
    auto reply = execCommand("HGETALL %s", key.c_str());
    if (reply->type != REDIS_REPLY_ARRAY) return {};

    std::vector<std::string> result;
    result.reserve(reply->elements);

    for (size_t i = 0; i < reply->elements; ++i) {
        redisReply* element = reply->element[i];
        if (element && element->type == REDIS_REPLY_STRING && element->str) {
            result.emplace_back(element->str, element->len);
        } else {
            result.emplace_back("");
        }
    }

    return result;
}

// ---------------- Key management ----------------
bool RedisClient::exists(const std::string& key) {
    auto reply = execCommand("EXISTS %s", key.c_str());
    return reply->integer > 0;
}

void RedisClient::del(const std::string& key) {
    auto reply = execCommand("DEL %s", key.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        throw std::runtime_error("Redis DEL failed: " + std::string(reply->str));
    }
}

void RedisClient::hdel(const std::string& key, const std::string& field) {
    auto reply = execCommand("HDEL %s %s", key.c_str(), field.c_str());
    if (reply->type == REDIS_REPLY_ERROR) {
        throw std::runtime_error("Redis HDEL failed: " + std::string(reply->str));
    }
}