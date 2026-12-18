foreach(example IN ITEMS basic_player advanced_player complete_demo)
    add_executable(windows_media_session_${example} "${example}.cpp")
    target_link_libraries(windows_media_session_${example}
        PRIVATE windows_media_session::windows_media_session
    )
    windows_media_session_enable_warnings(windows_media_session_${example})
endforeach()
