#pragma once

#include <unordered_map>
#include <optional>
#include <string>
#include <cstddef>
#include "../data_models/models.hpp"

class KeyDir
{
private:
    std::unordered_map<std::string, RecordLocation> m_index{};

public:
    void upsert(const std::string& key,
                const RecordLocation& location)
    {
        m_index.insert_or_assign(key, location);
    }

    std::optional<RecordLocation> get(const std::string& key) const 
    {
        auto it = m_index.find(key);

        if (it == m_index.end())
        {
            return std::nullopt;
        };
        return it->second;
    }

    bool remove(const std::string& key)
    {
        return m_index.erase(key) > 0;
    }

    bool contains(const std::string& key) const
    {
        return m_index.contains(key);
    }

    std::size_t size() const
    {
        return m_index.size();
    }

    const std::unordered_map<std::string, RecordLocation>&
    entries() const
    {
        return m_index;
    }

    void swap(KeyDir& other) noexcept
    {
        m_index.swap(other.m_index);
    }

    void clear() 
    {
        m_index.clear();
    }
};

