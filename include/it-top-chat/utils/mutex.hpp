
#ifndef INCLUDE_UTILS_MUTEX_HPP_
#define INCLUDE_UTILS_MUTEX_HPP_

#include <mutex>

namespace ittopchat::utils {

template <typename T>
class Mutex {
   public:
    class Guard {
       public:
        explicit Guard(Mutex& wrapper)
            : _wrapper(_wrapper), _guard(wrapper._mtx) {}
        Guard(const Guard&) = delete;
        auto operator=(const Guard&) -> Guard& = delete;

        [[nodiscard]] auto get() const noexcept -> T& { return _wrapper._data; }
        [[nodiscard]] auto getView() const noexcept -> const T& {
            return _wrapper._data;
        }

       private:
        Mutex& _wrapper;
        std::scoped_lock<std::mutex> _guard;
    };

    Mutex() = default;
    explicit Mutex(T data) : _data(std::move(data)) {}

    auto lock() noexcept -> Guard { return Guard(*this); }

   private:
    std::mutex _mtx;
    T _data;
};

}  // namespace ittopchat::utils

#endif  // INCLUDE_UTILS_MUTEX_HPP_
