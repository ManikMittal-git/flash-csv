#pragma once

#include <cstddef>
#include <string_view>
#include <utility>
#include <flashcsv/result.hpp>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

namespace flashcsv {

    class MappedFile {
        private:
            const char* data_ = nullptr;
            std::size_t size_ = 0;

            // every file is associated with string view pointer and size
            MappedFile (const char* data, std::size_t size) noexcept: data_(data), size_(size) {}

        public:

            [[nodiscard]] static Result <MappedFile> open(const char* path) noexcept{
                if (path == nullptr) return Error::InvalidFile;
                int fd = ::open(path,O_RDONLY);
                if (fd == -1) {
                    return Error::FileNotFound;
                }
                struct stat sb{};
                if (::fstat(fd,&sb) == -1) {
                    ::close(fd);
                    return Error::InvalidFile;
                }
                if (!S_ISREG(sb.st_mode)) {
                    ::close(fd);
                    return Error::InvalidFile;
                }
                if (sb.st_size == 0) {
                    ::close(fd);
                    return MappedFile{nullptr,0};
                }
                std::size_t size = static_cast < std::size_t > (sb.st_size);
                void *ptr = ::mmap(nullptr,size,PROT_READ,MAP_PRIVATE,fd,0);
                ::close(fd);
                if (ptr == MAP_FAILED){
                    return Error::MmapFailed;
                }
                const char *data = static_cast < const char* > (ptr);
                return MappedFile(data,size);
            }

            [[nodiscard]] static Result<MappedFile> open(const std::string& path) noexcept {
                return open(path.c_str());
            }
            
            [[nodiscard]] std::string_view view() const noexcept{
                if (data_ == nullptr) return {};
                return std::string_view(data_,size_);
            }
            
            [[nodiscard]] std::size_t size() const noexcept {
                return size_;
            }
            
            [[nodiscard]] bool empty() const noexcept {
                return (size_ == 0);
            }

            // Rule of 5
            ~MappedFile() {
                if (data_ != nullptr && size_ != 0) {
                    ::munmap(const_cast < char*> (data_),size_);
                }
            }

            MappedFile(const MappedFile&) = delete;

            MappedFile& operator= (const MappedFile&) = delete;

            MappedFile(MappedFile&& second) noexcept : data_(std::exchange(second.data_,nullptr)), size_(std::exchange(second.size_,0)) {}

            MappedFile& operator= (MappedFile&& second) noexcept {
                if (this == &second) return *this;

                if (data_ != nullptr && size_ != 0) {
                    ::munmap(const_cast<char*>(data_),size_);
                }

                data_ = std::exchange(second.data_,nullptr);
                size_ = std::exchange(second.size_,0);

                return *this;

            }
        };



}