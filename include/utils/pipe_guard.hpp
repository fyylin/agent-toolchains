#pragma once

#include <cstdio>

namespace toolchains {

class PipeGuard {
    FILE* pipe_;
public:
    explicit PipeGuard(FILE* p) : pipe_(p) {}
    ~PipeGuard() {
        if (pipe_) {
#ifdef _WIN32
            _pclose(pipe_);
#else
            pclose(pipe_);
#endif
        }
    }
    FILE* get() const { return pipe_; }
    operator bool() const { return pipe_ != nullptr; }
    PipeGuard(const PipeGuard&) = delete;
    PipeGuard& operator=(const PipeGuard&) = delete;
};

} // namespace toolchains
