#ifndef ARENA_ALLOCATER_H
#define ARENA_ALLOCATER_H

#include <vector>
#include <cstddef>
#include <utility>
#include <type_traits>
#include <memory>

class ArenaAllocator
{
public:
    ArenaAllocator(size_t blockSize = 64 * 1024);
    ~ArenaAllocator();

    ArenaAllocator(const ArenaAllocator &) = delete; // no copy/move => only 1 ArenaAllocator in compiler
    ArenaAllocator &operator=(const ArenaAllocator &) = delete;
    ArenaAllocator(ArenaAllocator &&) = delete;
    ArenaAllocator &operator=(ArenaAllocator &&) = delete;

    // Allocates memory already retrieved instead of calling OS's syscall
    template <typename T, typename... Args>
    T *alloc(Args &&...args)
    {
        void *ptr = allocateBytes(sizeof(T), alignof(T));

        T *obj = new (ptr) T(std::forward<Args>(args)...);

        if constexpr (!std::is_trivially_destructible_v<T>)
        {
            registerDestructor(obj, [](void *p)
                               { static_cast<T *>(p)->~T(); });
        }

        return obj;
    }

    void reset();

private:
    struct Block
    {
        char *data;
        size_t size;
        size_t used;
    };

    // Linked-list of destructors for complex objs
    struct DestructorNode
    {
        void (*destroyFn)(void *);
        void *obj;
        DestructorNode *next;
    };

    std::vector<Block> _blocks;
    size_t _blockSize;
    DestructorNode *_dtorList;

    void *allocateBytes(size_t size, size_t alignment);
    void allocateNewBlock(size_t minSize);
    void registerDestructor(void *obj, void (*destroyFn)(void *)); // Register destructor func for complex obj
};

#endif