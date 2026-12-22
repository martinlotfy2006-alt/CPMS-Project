#pragma once
// The current time comes from an IClock so tests can control it (dependency inversion).
#include "DateTime.h"

namespace cpms {

class IClock {
public:
    virtual ~IClock() {}
    virtual DateTime now() const = 0;
};

class SystemClock : public IClock {        // real time (university local time)
public:
    DateTime now() const override;
};

class FixedClock : public IClock {         // fake time for tests and the demo
public:
    explicit FixedClock(const DateTime& start) : current_(start) {}
    DateTime now() const override { return current_; }
    void set(const DateTime& moment) { current_ = moment; }
    void advanceMinutes(long long minutes) { current_ = current_.plusMinutes(minutes); }
    void advanceHours(long long hours) { current_ = current_.plusHours(hours); }

private:
    DateTime current_;
};

}  // namespace cpms
