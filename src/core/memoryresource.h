#pragma once
#include <memory_resource>

class debug_memory_resource : public std::pmr::memory_resource {
    void *do_allocate(size_t size, size_t alignment) override;
    void do_deallocate(void *p, size_t size, size_t alignment) override;
    bool do_is_equal(const std::pmr::memory_resource &) const noexcept override { return true; }
public:
    ~debug_memory_resource() override {}
};
