#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <thread>

namespace ob {

class Context;
class Frame;
class PlaybackDevice;

}  // namespace ob

namespace orbbec {

/// State for serving a recording in place of a camera. Inert until open() is called.
class Playback {
   public:
    Playback() = default;
    ~Playback();
    Playback(const Playback&) = delete;
    Playback& operator=(const Playback&) = delete;

    /// Opens the recording at bagPath. From then on enabled() is true and timestampUs() reports
    /// frame times shifted to the present.
    std::shared_ptr<ob::PlaybackDevice> open(const std::string& bagPath);

    /// Starts a thread that calls restart each time the recording reaches its end.
    void startLoop(std::function<void()> restart);

    /// Stops the thread started by startLoop and releases the recording. Safe to call more than once.
    void stopLoop();

    bool enabled() const;

    /// The best available capture time for a frame, in microseconds since the epoch. Returns 0 for
    /// a null frame.
    std::uint64_t timestampUs(const std::shared_ptr<ob::Frame>& frame) const;

    /// Re-bases timestampUs() so that frame reads as captured now, if it has drifted from the
    /// present, as it does on the first frame and each time the recording loops.
    void anchorTimestamps(const std::shared_ptr<ob::Frame>& frame);

   private:
    std::atomic<bool> enabled_{false};
    std::atomic<std::int64_t> timestamp_offset_us_{0};
    std::atomic<bool> stopped_{false};
    std::atomic<bool> loop_should_exit_{false};
    std::shared_ptr<ob::PlaybackDevice> device_;
    std::thread loop_thread_;
};

/// The state shared by the module's camera resources and the Orbbec SDK's callbacks. Create one
/// at the top of main, call start(), and hand it to each camera resource.
class ModuleContext {
   public:
    explicit ModuleContext(std::shared_ptr<ob::Context> ob);
    ~ModuleContext();
    ModuleContext(const ModuleContext&) = delete;
    ModuleContext& operator=(const ModuleContext&) = delete;

    /// Registers the cameras that are attached and begins tracking plug and unplug events, or, if
    /// VIAM_ORBBEC_PLAYBACK_BAG is set, serves that recording as the only device. Call once.
    void start();

    const std::shared_ptr<ob::Context>& ob() const;
    const std::shared_ptr<Playback>& playback() const;

   private:
    std::shared_ptr<ob::Context> ob_;
    std::shared_ptr<Playback> playback_;
};

}  // namespace orbbec
