#ifdef PICO_HDMI_RUNTIME_MODES
    #include "video_output_rt.c"   // Only included if the macro is defined
#else
    #include "video_output.c"      // Default fallback
#endif