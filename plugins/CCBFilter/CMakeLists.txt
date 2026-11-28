juce_add_plugin(CCBFilter
    PRODUCT_NAME              "CCB Filter"
    COMPANY_NAME              "CCB"
    BUNDLE_ID                 "com.ccb.filter"
    PLUGIN_MANUFACTURER_CODE  Ccbx      # 4 caracteres, ne plus jamais changer
    PLUGIN_CODE               CFlt      # 4 caracteres, unique dans la suite CCB
    FORMATS                   ${CCB_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES           Fx Filter
    AU_MAIN_TYPE              kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(CCBFilter PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp)

target_compile_definitions(CCBFilter PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CCBFilter
    PRIVATE
        ccb::dsp
        ccb::util
        ccb::ui
        ccb::panel_filter
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
