// ==============================================================================
// windows-media-session-0.8.0 - Public API Implementation
// ==============================================================================
// Description: Implementation of MediaSession public API (forwards to PIMPL)
// License:     PolyForm Noncommercial License 1.0.0
// Created:     2026-06-22
// ==============================================================================

#include <media_session/media_session.h>
#include "media_session_impl.h"
#include "thumbnail_converter.h"

#include <limits>

namespace windows_platform {

// ==============================================================================
// Factory Method
// ==============================================================================
std::unique_ptr<MediaSession> MediaSession::create(HWND hwnd) {
    try {
        // Validate HWND if provided
        // NULL/nullptr is OK (uses UWP GetForCurrentView mode)
        // But if HWND is provided, it must be a valid window
        if (hwnd != NULL && !IsWindow(hwnd)) {
            return nullptr;  // Invalid HWND provided
        }
        
        // Create MediaSession instance (unique_ptr with private constructor)
        auto session = std::unique_ptr<MediaSession>(new MediaSession());
        
        // Create PIMPL implementation
        session->impl_ = std::make_unique<Impl>(hwnd);
        
        // Initialize SystemMediaTransportControls
        auto error = session->impl_->initialize();
        if (!error.isSuccess()) {
            return nullptr;  // Initialization failed
        }
        
        return session;
    }
    catch (const std::exception&) {
        return nullptr;  // Allocation or initialization failed
    }
    catch (...) {
        return nullptr;  // Allocation or initialization failed
    }
}

// ==============================================================================
// Constructor & Destructor
// ==============================================================================
MediaSession::MediaSession() = default;

MediaSession::~MediaSession() = default;

// ==============================================================================
// Playback State Management
// ==============================================================================
ErrorInfo MediaSession::setPlaybackState(PlaybackState state) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }

    switch (state) {
        case PlaybackState::Closed:
        case PlaybackState::Playing:
        case PlaybackState::Paused:
        case PlaybackState::Stopped:
            break;
        default:
            return {ErrorCode::InvalidParameter, "Invalid playback state"};
    }

    const auto result = Impl::wrapWinRTCall([this, state]() {
        auto winrtState = Impl::toWinRTPlaybackStatus(state);
        impl_->controls_.PlaybackStatus(winrtState);
    });
    if (result.isSuccess()) {
        impl_->currentPlaybackState_ = state;
    }
    return result;
}

PlaybackState MediaSession::getPlaybackState() const noexcept {
    if (!impl_) {
        return PlaybackState::Closed;
    }
    return impl_->currentPlaybackState_;
}

ErrorInfo MediaSession::setEnabled(bool enabled) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    // Forward to PIMPL: Enable/disable WinRT controls
    return Impl::wrapWinRTCall([this, enabled]() {
        impl_->controls_.IsEnabled(enabled);
    });
}

bool MediaSession::isEnabled() const noexcept {
    if (!impl_) {
        return false;
    }
    
    try {
        return impl_->controls_.IsEnabled();
    }
    catch (...) {
        return false;
    }
}

// ==============================================================================
// Metadata Management
// ==============================================================================
ErrorInfo MediaSession::setMetadata(const Metadata& meta) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    if (!meta.title || meta.title[0] == '\0') {
        return {ErrorCode::InvalidParameter, "Metadata title is required"};
    }
    constexpr auto maximumTimelineMilliseconds =
        std::numeric_limits<std::chrono::milliseconds::rep>::max() / 10000;
    if (meta.duration.count() < 0 ||
        meta.duration.count() > maximumTimelineMilliseconds) {
        return {ErrorCode::InvalidParameter, "Metadata duration is outside the supported range"};
    }
    
    // Forward to PIMPL: Update WinRT metadata
    const auto result = Impl::wrapWinRTCall([this, &meta]() {
        // Set media type first (required before setting properties)
        impl_->updater_.Type(winrt::Windows::Media::MediaPlaybackType::Music);
        
        auto musicProps = impl_->updater_.MusicProperties();
        
        // Set title (required)
        musicProps.Title(winrt::to_hstring(meta.title));
        
        // Set artist (optional)
        if (meta.artist && meta.artist[0] != '\0') {
            musicProps.Artist(winrt::to_hstring(meta.artist));
        } else {
            musicProps.Artist(L"");
        }
        
        // Set album (optional) - use AlbumTitle, not AlbumArtist
        if (meta.album && meta.album[0] != '\0') {
            musicProps.AlbumTitle(winrt::to_hstring(meta.album));
        } else {
            musicProps.AlbumTitle(L"");
        }
        
        // Set track number (optional)
        musicProps.TrackNumber(meta.trackNumber);
        
        // Set app media ID (optional)
        impl_->updater_.AppMediaId(
            meta.appMediaId && meta.appMediaId[0] != '\0'
                ? winrt::to_hstring(meta.appMediaId)
                : winrt::hstring{});
        
        // Apply changes (this pushes to system UI)
        impl_->updater_.Update();
    });
    if (!result.isSuccess() || meta.duration.count() == 0) {
        return result;
    }
    return updateTimeline(std::chrono::milliseconds{0}, meta.duration);
}

ErrorInfo MediaSession::clearMetadata() noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    // Forward to PIMPL: Clear WinRT metadata
    return Impl::wrapWinRTCall([this]() {
        auto musicProps = impl_->updater_.MusicProperties();
        musicProps.Title(L"");
        musicProps.Artist(L"");
        musicProps.AlbumTitle(L"");
        musicProps.AlbumArtist(L"");
        musicProps.TrackNumber(0);
        impl_->updater_.AppMediaId(L"");
        impl_->updater_.Update();
    });
}

// ==============================================================================
// Thumbnail Management
// ==============================================================================
ErrorInfo MediaSession::setThumbnail(const uint8_t* data, size_t size) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    if (!data || size == 0) {
        return {ErrorCode::InvalidParameter, "Invalid thumbnail data"};
    }
    
    // Convert image data to WinRT stream
    winrt::Windows::Storage::Streams::RandomAccessStreamReference streamRef{nullptr};
    auto error = ThumbnailConverter::createStreamFromMemory(data, size, streamRef);
    
    if (!error.isSuccess()) {
        return error;
    }
    
    // Forward to PIMPL: Set thumbnail in DisplayUpdater
    return Impl::wrapWinRTCall([this, streamRef]() {
        impl_->updater_.Thumbnail(streamRef);
        impl_->updater_.Update();
    });
}

ErrorInfo MediaSession::clearThumbnail() noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    // Forward to PIMPL: Clear thumbnail
    return Impl::wrapWinRTCall([this]() {
        impl_->updater_.Thumbnail(nullptr);
        impl_->updater_.Update();
    });
}

// ==============================================================================
// Timeline Management
// ==============================================================================
ErrorInfo MediaSession::setPosition(std::chrono::milliseconds position,
                                    std::chrono::milliseconds duration) noexcept {
    return updateTimeline(position, duration);
}

ErrorInfo MediaSession::enableSeekbar(bool enable) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    // Note: SystemMediaTransportControls does not have direct seekbar enable/disable
    // Seekbar visibility is controlled by whether position/duration are set
    // This is a no-op for current API version
    (void)enable;
    return kSuccess;
}

// ==============================================================================
// Button Availability
// ==============================================================================
ErrorInfo MediaSession::setButtonEnabled(MediaButton button, bool enabled) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    // Forward to PIMPL: Update WinRT button availability
    return Impl::wrapWinRTCall([this, button, enabled]() {
        switch (button) {
            case MediaButton::Play:
                impl_->controls_.IsPlayEnabled(enabled);
                break;
            case MediaButton::Pause:
                impl_->controls_.IsPauseEnabled(enabled);
                break;
            case MediaButton::Stop:
                impl_->controls_.IsStopEnabled(enabled);
                break;
            case MediaButton::Next:
                impl_->controls_.IsNextEnabled(enabled);
                break;
            case MediaButton::Previous:
                impl_->controls_.IsPreviousEnabled(enabled);
                break;
            case MediaButton::FastForward:
                impl_->controls_.IsFastForwardEnabled(enabled);
                break;
            case MediaButton::Rewind:
                impl_->controls_.IsRewindEnabled(enabled);
                break;
            default:
                throw winrt::hresult_invalid_argument(L"Invalid MediaButton");
        }
    });
}

// ==============================================================================
// Event Callbacks
// ==============================================================================
void MediaSession::onPlay(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->playCallback_ = std::move(callback);
    }
}

void MediaSession::onPause(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->pauseCallback_ = std::move(callback);
    }
}

void MediaSession::onStop(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->stopCallback_ = std::move(callback);
    }
}

void MediaSession::onNext(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->nextCallback_ = std::move(callback);
    }
}

void MediaSession::onPrevious(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->previousCallback_ = std::move(callback);
    }
}

void MediaSession::onFastForward(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->fastForwardCallback_ = std::move(callback);
    }
}

void MediaSession::onRewind(std::function<void()> callback) noexcept {
    if (impl_) {
        impl_->rewindCallback_ = std::move(callback);
    }
}

void MediaSession::onSeekRequested(std::function<void(std::chrono::milliseconds)> callback) noexcept {
    if (impl_) {
        impl_->seekRequestedCallback_ = std::move(callback);
    }
}

void MediaSession::onShuffleChangeRequested(std::function<void(bool)> callback) noexcept {
    if (impl_) {
        impl_->shuffleChangeRequestedCallback_ = std::move(callback);
    }
}

void MediaSession::onRepeatModeChangeRequested(std::function<void(RepeatMode)> callback) noexcept {
    if (impl_) {
        impl_->repeatModeChangeRequestedCallback_ = std::move(callback);
    }
}

// ==============================================================================
// Timeline Management (NEW - Full Implementation)
// ==============================================================================
ErrorInfo MediaSession::updateTimeline(std::chrono::milliseconds position,
                                       std::chrono::milliseconds duration) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    constexpr auto maximumTimelineMilliseconds =
        std::numeric_limits<std::chrono::milliseconds::rep>::max() / 10000;
    if (position.count() < 0 || duration.count() < 0 || position > duration ||
        position.count() > maximumTimelineMilliseconds ||
        duration.count() > maximumTimelineMilliseconds) {
        return {ErrorCode::InvalidParameter,
            "Timeline values must be non-negative, within the Windows time range, and position cannot exceed duration"};
    }
    
    // Forward to PIMPL: Update WinRT timeline with SystemMediaTransportControlsTimelineProperties
    return Impl::wrapWinRTCall([this, position, duration]() {
        // Create timeline properties
        winrt::Windows::Media::SystemMediaTransportControlsTimelineProperties timelineProps;
        
        // Convert milliseconds to TimeSpan (100-nanosecond units)
        auto toTimeSpan = [](std::chrono::milliseconds ms) {
            return winrt::Windows::Foundation::TimeSpan{
                std::chrono::duration_cast<std::chrono::duration<int64_t, std::ratio<1, 10000000>>>(ms).count()
            };
        };
        
        timelineProps.StartTime(toTimeSpan(std::chrono::milliseconds{0}));
        timelineProps.EndTime(toTimeSpan(duration));
        timelineProps.Position(toTimeSpan(position));
        timelineProps.MinSeekTime(toTimeSpan(std::chrono::milliseconds{0}));
        timelineProps.MaxSeekTime(toTimeSpan(duration));
        
        // Update timeline
        impl_->controls_.UpdateTimelineProperties(timelineProps);
    });
}

// ==============================================================================
// Shuffle & Repeat
// ==============================================================================
ErrorInfo MediaSession::setShuffleEnabled(bool enabled) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    const auto result = Impl::wrapWinRTCall([this, enabled]() {
        impl_->controls_.ShuffleEnabled(enabled);
    });
    if (result.isSuccess()) {
        impl_->shuffleEnabled_ = enabled;
    }
    return result;
}

bool MediaSession::isShuffleEnabled() const noexcept {
    if (!impl_) {
        return false;
    }
    return impl_->shuffleEnabled_;
}

ErrorInfo MediaSession::setRepeatMode(RepeatMode mode) noexcept {
    if (!impl_) {
        return {ErrorCode::NotInitialized, "MediaSession not initialized"};
    }
    
    switch (mode) {
        case RepeatMode::None:
        case RepeatMode::Track:
        case RepeatMode::List:
            break;
        default:
            return {ErrorCode::InvalidParameter, "Invalid repeat mode"};
    }

    const auto result = Impl::wrapWinRTCall([this, mode]() {
        auto winrtMode = Impl::toWinRTRepeatMode(mode);
        impl_->controls_.AutoRepeatMode(winrtMode);
    });
    if (result.isSuccess()) {
        impl_->repeatMode_ = mode;
    }
    return result;
}

RepeatMode MediaSession::getRepeatMode() const noexcept {
    if (!impl_) {
        return RepeatMode::None;
    }
    return impl_->repeatMode_;
}

} // namespace windows_platform

