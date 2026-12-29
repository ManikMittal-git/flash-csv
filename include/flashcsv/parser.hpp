#pragma once

#include <string_view>
#include <cstddef>
#include <charconv>
#include <type_traits>
#include <flashcsv/result.hpp>
#include <string>
#include <cstring>

namespace flashcsv {

    class Field {
        private:

            std::string_view data_;

        public:

            explicit Field(std::string_view data) noexcept: data_(data) {}

            [[nodiscard]] std::string_view view() const noexcept {
                return data_;
            }

            [[nodiscard]] std::size_t size() const noexcept {
                return data_.size();
            }

            [[nodiscard]] bool empty() const noexcept {
                return data_.empty();
            } 

            template < typename T> 
            requires (std::is_arithmetic_v<T> && !std::is_same_v < T, bool>)
            [[nodiscard]] Result <T> as() const noexcept {
                if (data_.empty()) return Error::InvalidNumber;
                T value {};
                const char* begin = data_.data();
                const char* end = data_.data() + data_.size();

                auto [x,y] = std::from_chars(begin,end,value);
                if (x != end || y!=std::errc{}) {
                    return Error::InvalidNumber;
                }
                return value;
            }

            [[nodiscard]] std::string unescape() const {
                std::string out;
                out.reserve(data_.size());
                for (std::size_t i = 0;i < data_.size();++i){
                    out.push_back(data_[i]);
                    if (data_[i] == '"' && (i+1) < (data_.size()) && data_[i+1] == '"') ++i;
                }
                return out;
            }
    };


    class Row {
        private:

            std::string_view line_;
            char delimiter_ = ',';

        public:

            class FieldIterator {
                private:

                    const char* curr_ = nullptr;
                    const char* next_ = nullptr;
                    const char* end_ = nullptr;
                    char delimiter_ = ',';

                    void find_next() noexcept {
                        if (next_ == end_) return;
                        if (*next_ != '"') {
                            const char* delim = static_cast < const char* > (std::memchr(next_,delimiter_,static_cast<std::size_t>(end_-next_)));
                            next_ = delim ? delim : end_;
                            return;
                        }
                        bool inside_quotes = false;
                        while (next_ != end_) {
                            if (*next_ == '"') {
                                inside_quotes = !inside_quotes;
                            }
                            else if (*next_ == delimiter_ && !inside_quotes) break;
                            next_++;
                        }
                    }

                public:

                    FieldIterator() noexcept = default;

                    FieldIterator(const char* begin, const char* end,char delimiter = ',') noexcept: curr_(begin),next_(begin),end_(end),delimiter_(delimiter) {
                        find_next();
                    }

                    Field operator* () const noexcept {
                        const char* actual_start = curr_;
                        const char* actual_finish = next_;
                        if ((actual_finish-actual_start) >= 2 && *actual_start == '"' && *(actual_finish-1) == '"') {
                            ++actual_start;
                            --actual_finish;
                        }
                        return Field(std::string_view(actual_start,static_cast<std::size_t>(actual_finish-actual_start)));
                    }

                    FieldIterator& operator++ () noexcept {
                        if (next_ == end_) curr_ = nullptr;
                        else {
                            next_++;
                            curr_ = next_;
                            find_next();
                        }
                        return *this;
                    }

                    FieldIterator operator++(int) noexcept {
                        FieldIterator temp = *this;
                        ++(*this);
                        return temp;
                    }

                    bool operator!= (const FieldIterator& second) const noexcept {
                        return (curr_ != second.curr_);
                    }

                    bool operator== (const FieldIterator& second) const noexcept {
                        return (curr_ == second.curr_);
                    }

            };

            explicit Row(std::string_view line, char delimiter = ',') noexcept : line_(line), delimiter_(delimiter) {}

            [[nodiscard]] std::string_view view() const noexcept {
                return line_;
            }

            [[nodiscard]] FieldIterator begin() const noexcept {
                if (line_.empty()) return end();
                return FieldIterator(line_.data(),line_.data()+line_.size(),delimiter_);
            }
            
            [[nodiscard]] FieldIterator end() const noexcept {
                return FieldIterator();
            }

            [[nodiscard]] std::size_t size() const noexcept {
                return line_.size();
            }

            [[nodiscard]] bool empty() const noexcept {
                return line_.empty();
            }
    };

    class Parser {
        private:

            std::string_view para_;
            char delimiter_ = ',';

        public:

            class RowIterator{
                private:

                    const char* curr_ = nullptr;
                    const char* next_ = nullptr;
                    const char* end_ = nullptr;
                    char delimiter_ = ',';

                    void find_next() noexcept {
                        while (next_ != end_) {
                            const auto remaining = static_cast < std::size_t > (end_-next_);
                            const char* newl = static_cast < const char* > (std::memchr(next_,'\n',remaining));
                            const char* scan = newl ? newl: end_;
                            const char* quote = static_cast < const char* > (std::memchr(next_,'"',static_cast <std::size_t > (scan-next_)));
                            if (!quote) {
                                next_ = scan;
                                return;
                            }
                            next_ = quote;
                            bool inside_quotes = false;
                            while (next_ != end_) {
                                if (*next_ == '"') {
                                    inside_quotes = !inside_quotes;
                                }
                                else if (*next_ == '\n' && !inside_quotes) return;
                                next_++;
                            }
                        }
                    }

                public:

                    RowIterator() noexcept = default;

                    RowIterator(const char* begin, const char* end, char delimiter = ',') noexcept: curr_(begin),next_(begin),end_(end),delimiter_(delimiter) {
                        find_next();
                    }

                    Row operator*() const noexcept {
                        const char* line_end = next_;
                        if (line_end > curr_ && *(line_end-1) == '\r') {
                            line_end--;
                        }
                        return Row(std::string_view(curr_,static_cast<std::size_t>(line_end-curr_)),delimiter_);
                    }

                    RowIterator& operator++() noexcept {
                        if (next_ == end_) curr_ = end_;
                        else {
                            next_++;
                            curr_ = next_;
                            find_next();
                        }
                        return *this;
                    }

                    RowIterator operator++(int) noexcept {
                        RowIterator temp = *this;
                        ++(*this);
                        return temp;
                    }

                    bool operator!= (const RowIterator& second) const noexcept {
                        return (curr_ != second.curr_);
                    }

                    bool operator== (const RowIterator& second) const noexcept {
                        return (curr_ == second.curr_);
                    }

            };

            explicit Parser(std::string_view para, char delimiter = ',') noexcept: para_(para),delimiter_(delimiter) {
                if (para_.starts_with("\xEF\xBB\xBF")) {
                    para_.remove_prefix(3);
                }
            }

            [[nodiscard]] std::string_view view() const noexcept {
                return para_;
            }

            [[nodiscard]] RowIterator begin() const noexcept {
                return RowIterator(para_.data(),para_.data()+para_.size(),delimiter_);
            }
            
            [[nodiscard]] RowIterator end() const noexcept {
                return RowIterator(para_.data()+para_.size(),para_.data()+para_.size(),delimiter_);
            }

            [[nodiscard]] std::size_t size() const noexcept {
                return para_.size();
            }

            [[nodiscard]] bool empty() const noexcept {
                return para_.empty();
            }

    };

}