#pragma once

#include "error.h"
#include "types.h"

#include <functional>
#include <memory>

// Forward declare Windows types (avoid including <windows.h> in public header)
#ifndef _WINDEF_
struct HWND__;
typedef HWND__* HWND;
#endif

namespace windows_platform {

// ==============================================================================
// MediaSession Class
// ==============================================================================
/**
 * @brief Access Windows System Media Transport Controls for a desktop window.
 *
 * Create, use, and destroy an instance on the same thread. That thread must
 * service its Windows Runtime apartment while the session is active. Callbacks
 * are invoked by the Windows Runtime event handler; this class does not provide
 * general cross-thread synchronization. If the library initializes WinRT for
 * a thread, that apartment remains initialized until the thread exits.
 *
 * The factory returns nullptr on initialization failure. Operations that can
 * fail return ErrorInfo; inspect isSuccess() before treating them as successful.
 */
class MediaSession {
public:
    // ==========================================================================
    // Factory Method
    // ==========================================================================
    /**
     * @brief Create a new MediaSession instance
     * 
     * @param hwnd Window handle (HWND) for desktop applications. Pass nullptr
     *             for apps using the current-view WinRT API.
     * 
     * @return std::unique_ptr<MediaSession> on success, nullptr on failure
     * 
     * Example:
     * @code
     *   HWND hwnd = GetActiveWindow();
     *   auto session = MediaSession::create(hwnd);
     *   if (!session) {
     *       // Handle error
     *   }
     * @endcode
     */
    [[nodiscard]] static std::unique_ptr<MediaSession> create(HWND hwnd);
    
    // ==========================================================================
    // Playback State Management
    // ==========================================================================
    /**
     * @brief Set current playback state
     * 
     * Updates the playback status shown in Windows media controls.
     * 
     * @param state New playback state (Playing, Paused, Stopped, Closed)
     * @return ErrorInfo (Success or error details)
     * 
     * Example:
     * @code
     *   session->setPlaybackState(PlaybackState::Playing);
     * @endcode
     */
    [[nodiscard]] ErrorInfo setPlaybackState(PlaybackState state) noexcept;
    
    /**
     * @brief Get current playback state
     * 
     * @return Current PlaybackState
     */
    [[nodiscard]] PlaybackState getPlaybackState() const noexcept;
    
    /**
     * @brief Enable or disable media controls visibility
     * 
     * Controls whether this session is enabled in Windows media controls.
     * 
     * @param enabled true to show controls, false to hide them
     * @return ErrorInfo (Success or error details)
     * 
     * Example:
     * @code
     *   // When starting playback
     *   session->setEnabled(true);
     *   session->setPlaybackState(PlaybackState::Playing);
     *   
     *   // When stopping playback
     *   session->setPlaybackState(PlaybackState::Stopped);
     *   session->setEnabled(false);
     * @endcode
     */
    [[nodiscard]] ErrorInfo setEnabled(bool enabled) noexcept;
    
    /**
     * @brief Get current enabled state
     * 
     * @return true if controls are visible, false if hidden
     */
    [[nodiscard]] bool isEnabled() const noexcept;
    
    // ==========================================================================
    // Metadata Management
    // ==========================================================================
    /**
     * @brief Set media metadata (title, artist, album, duration)
     * 
     * Updates the track information displayed in Windows media controls.
     * All string pointers must remain valid for the duration of this call.
     * 
     * @param meta Metadata structure (title required, others optional). A
     *             positive duration also initializes the timeline at position 0.
     * @return ErrorInfo (Success or error details)
     * 
     * Example:
     * @code
     *   Metadata meta;
     *   meta.title = "Hotel California";
     *   meta.artist = "Eagles";
     *   meta.album = "Hotel California";
     *   meta.duration = std::chrono::minutes(6) + std::chrono::seconds(30);
     *   session->setMetadata(meta);
     * @endcode
     */
    [[nodiscard]] ErrorInfo setMetadata(const Metadata& meta) noexcept;
    
    /**
     * @brief Clear all metadata
     * 
     * Removes title, artist, album from media controls.
     * 
     * @return ErrorInfo (Success or error details)
     */
    [[nodiscard]] ErrorInfo clearMetadata() noexcept;
    
    // ==========================================================================
    // Thumbnail Management
    // ==========================================================================
    /**
     * @brief Set an image thumbnail for this media session.
     *
     * The input must contain PNG, JPEG, or BMP data. Windows may reject
     * malformed image data even when its format signature is recognized.
     * 
     * @param data Raw image data (PNG/JPEG/BMP bytes)
     * @param size Size in bytes
     * @return ErrorInfo (Success or InvalidImageFormat or other error)
     * 
     * Example:
     * @code
     *   std::vector<uint8_t> png = loadImageFile("cover.png");
     *   session->setThumbnail(png.data(), png.size());
     * @endcode
     */
    [[nodiscard]] ErrorInfo setThumbnail(const uint8_t* data, size_t size) noexcept;
    
    /**
     * @brief Clear thumbnail
     * 
     * Removes album art from media controls.
     * 
     * @return ErrorInfo (Success or error details)
     */
    [[nodiscard]] ErrorInfo clearThumbnail() noexcept;
    
    // ==========================================================================
    // Timeline Management
    // ==========================================================================
    /**
     * @brief Update timeline with position and duration
     * 
     * Updates the timeline/seekbar in Windows media controls.
     * This method uses SystemMediaTransportControlsTimelineProperties
     * for proper seekbar display and position tracking.
     * 
     * @param position Current playback position
     * @param duration Total media duration
     * @return ErrorInfo (Success or error details)
     * 
     * Example:
     * @code
     *   session->updateTimeline(std::chrono::seconds(90), 
     *                           std::chrono::minutes(6) + std::chrono::seconds(30));
     * @endcode
     */
    [[nodiscard]] ErrorInfo updateTimeline(std::chrono::milliseconds position,
                                           std::chrono::milliseconds duration) noexcept;
    
    /**
     * @brief Set playback position and duration.
     *
     * @deprecated Use updateTimeline() instead.
     */
    [[nodiscard]] ErrorInfo setPosition(std::chrono::milliseconds position,
                                        std::chrono::milliseconds duration) noexcept;
    
    /**
     * @brief Legacy compatibility method.
     *
     * Windows exposes timeline properties but no independent seekbar
     * visibility switch. This method currently has no effect; use
     * updateTimeline() to publish timeline data.
     * 
     * @param enable true to show seekbar, false to hide
     * @return ErrorInfo (Success or error details)
     */
    [[nodiscard]] ErrorInfo enableSeekbar(bool enable) noexcept;
    
    // ==========================================================================
    // Button Availability
    // ==========================================================================
    /**
     * @brief Enable or disable a media button
     * 
     * Controls which buttons are shown/enabled in media controls.
     * Example: Disable "Previous" button when at first track.
     * 
     * @param button MediaButton to configure
     * @param enabled true to enable, false to disable
     * @return ErrorInfo (Success or error details)
     * 
     * Example:
     * @code
     *   session->setButtonEnabled(MediaButton::Previous, false);
     * @endcode
     */
    [[nodiscard]] ErrorInfo setButtonEnabled(MediaButton button, bool enabled) noexcept;
    
    // ==========================================================================
    // Event Callbacks
    // ==========================================================================
    /**
     * @brief Register callback for Play button press.
     *
     * The callback runs from the Windows Runtime event handler when the user
     * presses Play in system media controls or via a hardware key.
     * 
     * @param callback Function to call (can be lambda)
     * 
     * Example:
     * @code
     *   session->onPlay([] { printf("Play pressed\n"); });
     * @endcode
     */
    void onPlay(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for Pause button press
     * @param callback Function to call when Pause is pressed
     */
    void onPause(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for Stop button press
     * @param callback Function to call when Stop is pressed
     */
    void onStop(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for Next button press
     * @param callback Function to call when Next is pressed
     */
    void onNext(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for Previous button press
     * @param callback Function to call when Previous is pressed
     */
    void onPrevious(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for FastForward button press
     * @param callback Function to call when FastForward is pressed
     */
    void onFastForward(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for Rewind button press
     * @param callback Function to call when Rewind is pressed
     */
    void onRewind(std::function<void()> callback) noexcept;
    
    /**
     * @brief Register callback for seek position change request
     * @param callback Function to call with requested position in milliseconds
     */
    void onSeekRequested(std::function<void(std::chrono::milliseconds)> callback) noexcept;
    
    // ==========================================================================
    // Shuffle & Repeat
    // ==========================================================================
    /**
     * @brief Enable or disable shuffle mode
     * 
     * @param enabled true to enable shuffle, false to disable
     * @return ErrorInfo (Success or error details)
     */
    [[nodiscard]] ErrorInfo setShuffleEnabled(bool enabled) noexcept;
    
    /**
     * @brief Get current shuffle state
     * @return true if shuffle is enabled
     */
    [[nodiscard]] bool isShuffleEnabled() const noexcept;
    
    /**
     * @brief Register callback for shuffle change request
     * @param callback Function to call with requested shuffle state
     */
    void onShuffleChangeRequested(std::function<void(bool)> callback) noexcept;
    
    /**
     * @brief Set repeat mode
     * 
     * @param mode Repeat mode (None/Track/List)
     * @return ErrorInfo (Success or error details)
     */
    [[nodiscard]] ErrorInfo setRepeatMode(RepeatMode mode) noexcept;
    
    /**
     * @brief Get current repeat mode
     * @return Current RepeatMode
     */
    [[nodiscard]] RepeatMode getRepeatMode() const noexcept;
    
    /**
     * @brief Register callback for repeat mode change request
     * @param callback Function to call with requested repeat mode
     */
    void onRepeatModeChangeRequested(std::function<void(RepeatMode)> callback) noexcept;
    
    // ==========================================================================
    // Lifecycle
    // ==========================================================================
    /**
     * @brief Destructor (cleanup WinRT resources)
     */
    ~MediaSession();
    
    // Delete copy/move (PIMPL with unique ownership)
    MediaSession(const MediaSession&) = delete;
    MediaSession& operator=(const MediaSession&) = delete;
    MediaSession(MediaSession&&) = delete;
    MediaSession& operator=(MediaSession&&) = delete;

private:
    // Constructor is private (use factory create())
    MediaSession();
    
    // PIMPL: Hide WinRT implementation details
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace windows_platform
