#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace MissingFigure::Audio
{

// Lock-free for exactly one pushing thread and one popping thread.
template <typename Element, std::uint32_t capacity>
class EventQueue
{
public:
    static_assert(capacity > 0 && (capacity & (capacity - 1)) == 0,
                  "The capacity must be a power of two");

    bool push(const Element& element) noexcept
    {
        auto writePosition = written.load(std::memory_order_relaxed);
        auto readPosition = consumed.load(std::memory_order_acquire);

        if (writePosition - readPosition >= capacity)
            return false;

        elements[writePosition & (capacity - 1)] = element;
        written.store(writePosition + 1, std::memory_order_release);
        return true;
    }

    bool pop(Element& element) noexcept
    {
        auto readPosition = consumed.load(std::memory_order_relaxed);
        auto writePosition = written.load(std::memory_order_acquire);

        if (readPosition == writePosition)
            return false;

        element = elements[readPosition & (capacity - 1)];
        consumed.store(readPosition + 1, std::memory_order_release);
        return true;
    }

private:
    std::array<Element, capacity> elements {};
    alignas(64) std::atomic<std::uint32_t> written {0};
    alignas(64) std::atomic<std::uint32_t> consumed {0};
};

} // namespace MissingFigure::Audio
