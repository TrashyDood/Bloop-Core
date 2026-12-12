#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

template <typename TWord = std::uint64_t> requires std::is_integral_v<TWord>
class Bitset
{
    static constexpr std::size_t BitsPerWord = sizeof(TWord) * 8;

    std::vector<TWord> words;

public:
    // Sets or clears the bit at index.
    void Set(const std::size_t index, const bool value = true)
    {
        const std::size_t wordIndex = index / BitsPerWord;
        const TWord mask = TWord{1} << (index % BitsPerWord);

        if (value)
        {
            if (wordIndex >= words.size())
                words.resize(wordIndex + 1, 0);
            words[wordIndex] |= mask;
        }
        else if (wordIndex < words.size())
            words[wordIndex] &= ~mask;
    }

    // Returns whether the bit at index is set.
    bool Get(const std::size_t index) const noexcept
    {
        const std::size_t wordIndex = index / BitsPerWord;
        return wordIndex < words.size() &&
            (words[wordIndex] & (TWord{1} << (index % BitsPerWord))) != 0;
    }

    // Returns whether the bit at index is set.
    [[nodiscard]] bool operator[](const std::size_t index) const noexcept { return Get(index); }

    // Clears all bits.
    void Clear() noexcept { words.clear(); }

    // Returns the number of set bits.
    [[nodiscard]] std::size_t Count() const noexcept
    {
        std::size_t count = 0;
        for (const TWord word : words)
            count += std::popcount(word);
        return count;
    }

    // Returns whether every set bit in other is also set here.
    [[nodiscard]] bool ContainsAll(const Bitset &other) const noexcept
    {
        for (std::size_t i = 0; i < other.words.size(); ++i)
        {
            const TWord word = i < words.size() ? words[i] : 0;
            if ((word & other.words[i]) != other.words[i])
                return false;
        }

        return true;
    }

    // Returns whether any bit is set in both bitsets.
    [[nodiscard]] bool Intersects(const Bitset &other) const noexcept
    {
        const std::size_t wordCount = words.size() < other.words.size() ? words.size() : other.words.size();
        for (std::size_t i = 0; i < wordCount; ++i)
        {
            if ((words[i] & other.words[i]) != 0)
                return true;
        }

        return false;
    }

    // Compares the set bits in both bitsets.
    friend bool operator==(const Bitset &left, const Bitset &right) noexcept
    {
        const std::size_t wordCount = left.words.size() > right.words.size()
            ? left.words.size()
            : right.words.size();
        for (std::size_t i = 0; i < wordCount; ++i)
        {
            const TWord leftWord = i < left.words.size() ? left.words[i] : 0;
            const TWord rightWord = i < right.words.size() ? right.words[i] : 0;
            if (leftWord != rightWord)
                return false;
        }

        return true;
    }
};