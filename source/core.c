/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "core.h"
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
enum retro_pixel_format pixel_format=RETRO_PIXEL_FORMAT_0RGB1555;
bool core_shutdown=false;
FILE *core_log=NULL;
static bool log_deferred=false;
/* Optional bounded RAM log for the native PICA frontend. Stable frontends
 * never enable it. Keep the newest complete lines on overflow, never write
 * to SD just because the buffer filled. Errors still persist diagnostics. */
static char *capture;
static size_t capture_cap, capture_len;
static unsigned capture_rotations;
static void capture_dump(void) {
    if(!capture||!core_log)return;
    if(capture_rotations)fprintf(core_log,"RAM log: %u rotations; older gameplay lines omitted\n",capture_rotations);
    if(capture_len)fwrite(capture,1,capture_len,core_log);
    capture_len=0;capture_rotations=0;
}
void core_log_capture_begin(char *buffer,size_t capacity) {
    if(!core_log||!buffer||capacity<4096||capture)return;
    fflush(core_log);
    capture=buffer;capture_cap=capacity;capture_len=0;capture_rotations=0;
}
void core_log_capture_end(void) {
    if(!capture)return;
    capture_dump();
    capture=NULL;capture_cap=capture_len=0;capture_rotations=0;
    if(core_log)fflush(core_log);
}
static void write_log(const char *fmt, va_list ap) {
    if(!capture){vfprintf(core_log,fmt,ap);return;}
    va_list copy; va_copy(copy,ap);
    int needed=vsnprintf(capture+capture_len,capture_cap-capture_len,fmt,copy);
    va_end(copy);
    if(needed<0)return;
    if((size_t)needed>=capture_cap-capture_len && capture_len) {
        size_t drop=capture_len/2;
        while(drop<capture_len && capture[drop]!='\n')drop++;
        if(drop<capture_len)drop++;
        memmove(capture,capture+drop,capture_len-drop);
        capture_len-=drop;
        capture_rotations++;
        va_copy(copy,ap);
        needed=vsnprintf(capture+capture_len,capture_cap-capture_len,fmt,copy);
        va_end(copy);
        if(needed<0)return;
    }
    size_t remaining=capture_cap-capture_len-1;
    capture_len+=(size_t)needed>remaining?remaining:(size_t)needed;
}
void core_log_defer(bool enabled) {
    log_deferred=enabled;
    if(!enabled){core_log_capture_end();if(core_log)fflush(core_log);}
}
int core_log_flush(void) { return core_log && !capture ? fflush(core_log) : 0; }
const char *system_dir=".", *save_dir=".";
const char *bios_mode="auto";
bool bios_boot_logo=false, legacy_gpu=false,gpu_skipline=false,fast_effects=false,fast_lighting=false,downscale_hires=false;
unsigned frame_skip=0;
bool drc_requested=false;
bool gpu_thread_requested=false;
const char *psx_clock="auto";
retro_audio_sample_batch_t audio_sink=NULL;
static retro_audio_buffer_status_callback_t audio_feedback=NULL;
void core_audio_status(bool active,unsigned occupancy,bool underrun){
    if(audio_feedback)audio_feedback(active,occupancy,underrun);
}
void core_note(const char *fmt, ...) {
    if (!core_log) return;
    va_list ap; va_start(ap,fmt); write_log(fmt,ap); va_end(ap);
    if(!log_deferred && !capture)fflush(core_log);
}
static void logger(enum retro_log_level level, const char *fmt, ...) {
    if (!core_log) return;
    va_list ap; va_start(ap,fmt); write_log(fmt,ap); va_end(ap);
    if(level==RETRO_LOG_ERROR){capture_dump();fflush(core_log);}
    else if(!log_deferred&&!capture)fflush(core_log);
}
static bool env(unsigned cmd, void *data) {
    switch(cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char**)data=system_dir; return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char**)data=save_dir; return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback*)data)->log=logger; return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
        enum retro_pixel_format f=*(enum retro_pixel_format*)data;
        if(f!=RETRO_PIXEL_FORMAT_RGB565 && f!=RETRO_PIXEL_FORMAT_XRGB8888 &&
           f!=RETRO_PIXEL_FORMAT_0RGB1555) return false;
        pixel_format=f; return true;
    }
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool*)data=true; return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*)data=false; return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *(unsigned*)data=0; return true;
    case RETRO_ENVIRONMENT_GET_MESSAGE_INTERFACE_VERSION: *(unsigned*)data=0; return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v=data;
        static const char *const opts[][2]={

            
            {"pcsx_rearmed_memcard1","libretro"},
            {"pcsx_rearmed_memcard2","none"},
            
            
            {"pcsx_rearmed_drc_thread","disabled"}
        };
        v->value=NULL;
        if (!strcmp(v->key,"pcsx_rearmed_gpu_thread_rendering")) {v->value=gpu_thread_requested?"enabled":"disabled";return true;}
        if (!strcmp(v->key,"pcsx_rearmed_drc")) {v->value=drc_requested?"enabled":"disabled";return true;}
        if (!strcmp(v->key,"pcsx_rearmed_psxclock")) {v->value=psx_clock;return true;}
        if (!strcmp(v->key,"pcsx_rearmed_frameskip_type")) {
            v->value=frame_skip==3?"auto":(frame_skip==1||frame_skip==2)?"fixed_interval":"disabled";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_frameskip_interval")) {
            v->value=frame_skip==2?"2":"1";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_bios")) { v->value=bios_mode; return true; }
        if (!strcmp(v->key,"pcsx_rearmed_show_bios_bootlogo")) {
            v->value=bios_boot_logo?"enabled_no_pcsx":"disabled"; return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_spu_reverb")) {
            v->value=fast_effects?"disabled":"enabled";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_spu_interpolation")) {
            v->value=fast_effects?"off":"simple";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_gpu_unai_fast_lighting")) {
            v->value=fast_lighting?"enabled":"disabled";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_scale_hires")) {
            v->value=downscale_hires?"enabled":"disabled";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_gpu_unai_skipline")) {
            v->value=gpu_skipline?"enabled":"disabled";return true;
        }
        if (!strcmp(v->key,"pcsx_rearmed_gpu_unai_old_renderer")) {
            v->value=legacy_gpu?"enabled":"disabled"; return true;
        }
        for (unsigned i=0;i<sizeof(opts)/sizeof(opts[0]);i++)
            if (!strcmp(v->key,opts[i][0])) { v->value=opts[i][1]; return true; }
        return false;
    }
    case RETRO_ENVIRONMENT_SET_AUDIO_BUFFER_STATUS_CALLBACK:
        audio_feedback=data?((struct retro_audio_buffer_status_callback*)data)->callback:NULL;
        return true;
    case RETRO_ENVIRONMENT_SET_MINIMUM_AUDIO_LATENCY:
        // The frontend has an explicit, preallocated audio queue.
        return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE:
        logger(RETRO_LOG_INFO,"%s\n",((struct retro_message*)data)->msg); return true;
    case RETRO_ENVIRONMENT_SHUTDOWN: core_shutdown=true; return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_PERFORMANCE_LEVEL:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS: return true;
    default: return false;
    }
}
static void mute(int16_t l,int16_t r) { (void)l;(void)r; }
static size_t mute_batch(const int16_t *p,size_t n) { return audio_sink?audio_sink(p,n):n; }
void connect_core(retro_video_refresh_t video, retro_input_poll_t poll,
                  retro_input_state_t input) {
    core_shutdown=false;audio_feedback=NULL;
    pixel_format=RETRO_PIXEL_FORMAT_0RGB1555;
    retro_set_environment(env);
    retro_set_video_refresh(video);
    retro_set_audio_sample(mute);
    retro_set_audio_sample_batch(mute_batch);
    retro_set_input_poll(poll);
    retro_set_input_state(input);
}
