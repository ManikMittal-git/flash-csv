#pragma once

#include <variant>
#include <utility>

namespace flashcsv{

    enum class Error {
        FileNotFound,InvalidFile,InvalidNumber,MmapFailed
    };

    template<typename T, typename E = Error>
    class Result {

        private:
            std::variant < T,E> storage_;
        public:
            Result(T t) : storage_(std::move(t)) {}
            Result(E e) : storage_(std::move(e)) {}

            [[nodiscard]] bool has_value() const noexcept {
                return std::holds_alternative<T>(storage_);
            }

            T& value() {
                return std::get<T>(storage_);
            }

            E& error() {
                return std::get < E > (storage_);
            }

            const T& value() const {
                return std::get<T>(storage_);
            }

            const E& error() const {
                return std::get < E > (storage_);
            }

            explicit operator bool() const noexcept{
                return has_value();
            }
    };

}