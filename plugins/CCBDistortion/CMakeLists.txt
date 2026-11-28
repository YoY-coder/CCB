juce_add_plugin(CCBDistortion
    PRODUCT_NAME              "CCB Distortion"
    COMPANY_NAME              "CCB"
    BUNDLE_ID                 "com.ccb.distortion"
    PLUGIN_MANUFACTURER_CODE  Ccbx      # 4 caracteres, commun a toute la suite CCB
    PLUGIN_CODE               CDst      # 4 caracteres, unique dans la suite CCB, ne plus jamais changer
    FORMATS                   ${CCB_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES           Fx Distortion
    AU_MAIN_TYPE              kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(CCBDistortion PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/TransferCurveDisplay.cpp)

target_compile_definitions(CCBDistortion PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CCBDistortion
    PRIVATE
        ccb::dsp
        ccb::util
        ccb::ui
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
