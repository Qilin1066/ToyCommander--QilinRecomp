// The disc's next sectors, read on a thread of their own while the game works on the last ones: a slow or
// sleeping drive, or a .chd's decompression, held up the picture and the sound at every read. (From
// 18 Wheeler's drive.cpp.) Runtime code: no std::format.
#pragma once

#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace shinobi {

// One batch kept and one being read. `read` is only called on this object's thread, so its files and
// decompression are its own.
class ReadAhead {
public:
    static constexpr uint32_t kSector = 2048, kMaxSectors = 256;  // half a megabyte
    using Read = std::function<bool(uint32_t sector, uint32_t count, uint8_t* out)>;

    explicit ReadAhead(Read read)
        : read_(std::move(read)), cached_(size_t{kMaxSectors} * kSector), staging_(cached_.size()), thread_([this] { run(); }) {}
    ReadAhead(const ReadAhead&) = delete;
    ReadAhead& operator=(const ReadAhead&) = delete;
    ~ReadAhead() {
        {
            const std::lock_guard held(mutex_);
            stopping_ = true;
        }
        changed_.notify_one();
        thread_.join();
    }

    // Have `count` sectors from `sector` ready. One that covers it already, or failed there, is kept.
    void request(uint32_t sector, uint32_t count) {
        if (!count) return;
        const std::lock_guard held(mutex_);
        if (state_ != State::idle && covered(sector)) return;
        ++generation_;
        sector_ = sector, count_ = std::min(count, kMaxSectors);
        state_ = State::queued;
        changed_.notify_one();
    }

    // The sectors ready from `sector` on, `count` at most, copied to `out`: how many (0: none).
    uint32_t copy(uint32_t sector, uint32_t count, uint8_t* out) {
        const std::lock_guard held(mutex_);
        if (state_ != State::ready) return 0;
        const uint32_t n = std::min(count, covered(sector));
        if (n) std::memcpy(out, cached_.data() + size_t{sector - sector_} * kSector, size_t{n} * kSector);
        return n;
    }

private:
    enum class State { idle, queued, reading, ready, failed };
    Read read_;
    std::vector<uint8_t> cached_, staging_;
    std::mutex mutex_;
    std::condition_variable changed_;
    uint64_t generation_ = 0;
    uint32_t sector_ = 0, count_ = 0;
    State state_ = State::idle;
    bool stopping_ = false;
    std::thread thread_;  // (last: it uses the rest)

    uint32_t covered(uint32_t sector) const { return sector >= sector_ && sector - sector_ < count_ ? count_ - (sector - sector_) : 0; }

    void run() {
        std::unique_lock held(mutex_);
        for (;;) {
            changed_.wait(held, [&] { return stopping_ || state_ == State::queued; });
            if (stopping_) return;
            const uint64_t generation = generation_;
            const uint32_t sector = sector_, count = count_;
            state_ = State::reading;
            held.unlock();
            bool ok = false;
            try {
                ok = read_(sector, count, staging_.data());
            } catch (const std::exception&) {
                // (Nobody asked for it yet: a read that is asked for says its error itself.)
            }
            held.lock();
            if (generation != generation_) continue;
            if (ok) cached_.swap(staging_);
            state_ = ok ? State::ready : State::failed;
        }
    }
};

}  // namespace shinobi
