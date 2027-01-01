/* MSHV macOS PortAudio playback backend
 * Drop-in replacement for linsound_out.cpp on macOS.
 * Implements Rawplayer::mac_* methods using PortAudio over CoreAudio.
 */

#include "mpegsound.h"

#if defined _MACOS_

#include <portaudio.h>
#include "../../Mac/mac_pcm.h"
#include <QString>
#include <QByteArray>

static PaStream *s_pa_tx = NULL;
static int s_pa_tx_device = paNoDevice;
static bool s_pa_initialized = false;
static int  s_pa_tx_chans = 2;       // channels actually opened on the stream
static PaSampleFormat s_pa_tx_fmt = paInt16;
// Cached open params — used to skip the close+reopen dance if MSHV calls
// resetsoundtype() with the same configuration (which it does for every TX
// message block; CoreAudio close+open takes ~100 ms each → distorted TX).
static int s_pa_tx_open_speed = 0;
static int s_pa_tx_open_size  = 0;
static int s_pa_tx_open_chans = 0;
static int s_pa_tx_open_dev   = paNoDevice;

static void ensure_pa_init()
{
    if (!s_pa_initialized)
    {
        Pa_Initialize();
        s_pa_initialized = true;
    }
}

static int pick_output_device(const char *device_name)
{
    QString needle = QString::fromUtf8(device_name ? device_name : "");
    if (needle.isEmpty() || needle == "default" || needle.startsWith("default:") || needle.startsWith("pulse: "))
        return Pa_GetDefaultOutputDevice();

    int n = Pa_GetDeviceCount();
    for (int i = 0; i < n; ++i)
    {
        const PaDeviceInfo *info = Pa_GetDeviceInfo(i);
        if (info && info->maxOutputChannels > 0 && needle == QString::fromUtf8(info->name))
            return i;
    }
    return paNoDevice; // Never replace a missing selected radio device.
}

void Rawplayer::mac_destroy()
{
    // Deliberately keep s_pa_tx alive across Rawplayer destructor calls.
    // MSHV news/deletes a Rawplayer per TX message (msplayerhv.cpp:560/582),
    // and CoreAudio close+open takes ~100 ms each — re-doing it per message
    // produces audible flutter and chopped TX audio. The next message hits
    // mac_resetsoundtype's cache and reuses the existing open stream. The
    // stream gets a real close on process exit via Pa_Terminate (or never,
    // which CoreAudio handles fine).
}

void Rawplayer::mac_abort(){if(s_pa_tx){Pa_AbortStream(s_pa_tx);Pa_CloseStream(s_pa_tx);s_pa_tx=nullptr;}s_pa_tx_open_speed=0;}
bool Rawplayer::mac_initialize(char *device_name, int bpsmpl)
{
    ensure_pa_init();
    rawspeed       = 11025;
    rawsamplesize  = bpsmpl;
    rawstereo      = 1;
    rawchannels    = 2;
    s_pa_tx_device = pick_output_device(device_name);
    return s_pa_tx_device != paNoDevice;
}

bool Rawplayer::mac_resetsoundtype()
{
    if (s_pa_tx_device == paNoDevice) return false;

    // Skip the open dance if nothing actually changed. MSHV calls
    // setsoundtype/resetsoundtype on every TX message block; closing and
    // reopening a CoreAudio stream takes ~100 ms each and produces audible
    // clicks plus phase discontinuities → "low + distorted" TX.
    if (s_pa_tx
        && s_pa_tx_open_speed == rawspeed
        && s_pa_tx_open_size  == rawsamplesize
        && s_pa_tx_open_chans == rawchannels
        && s_pa_tx_open_dev   == s_pa_tx_device)
    {
        return true;
    }

    if (s_pa_tx)
    {
        Pa_StopStream(s_pa_tx);
        Pa_CloseStream(s_pa_tx);
        s_pa_tx = NULL;
    }

    PaSampleFormat fmt = paInt16;
    if (rawsamplesize == 24) fmt = paInt24;
    else if (rawsamplesize == 32) fmt = paInt32;

    // For 24-bit on Mac, force paFloat32 stream format. PortAudio's internal
    // int24 → CoreAudio-native-Float32 conversion produces audible
    // distortion against virtual SDR audio devices (CommonRadioAudio,
    // observed). We do the int24 → float32 conversion ourselves in
    // mac_putblock — same byte budget, fewer surprises.
    if (rawsamplesize == 24) fmt = paFloat32;

    const PaDeviceInfo *info = Pa_GetDeviceInfo(s_pa_tx_device);

    // Clamp channel count to what the device exposes. Virtual SDR sinks
    // (FlexRadio DAX TX, AetherSDR CommonRadioAudio In N) accept mono only;
    // a hardcoded stereo open silently fails and TX produces no audio.
    int chans = rawchannels;
    if (info && info->maxOutputChannels > 0 && info->maxOutputChannels < chans)
        chans = info->maxOutputChannels;

    PaStreamParameters params;
    params.device                    = s_pa_tx_device;
    params.channelCount              = chans;
    params.sampleFormat              = fmt;
    // Match the RX path: ~200 ms of CoreAudio output buffer. The default
    // (~5 ms) underflows between MSHV's putblock calls (~57 ms each at 24-
    // bit stereo 48k), producing periodic silence gaps that sound like
    // fluttering. 200 ms gives comfortable headroom; FT8 TX has no latency
    // requirement tighter than that.
    params.suggestedLatency          = 0.2;
    params.hostApiSpecificStreamInfo = NULL;

    // Preserve the exact modem sample rate and the PCM format written below.
    // PortAudio/CoreAudio performs the device-format conversion internally.
    double rates[1] = { double(rawspeed) };
    PaSampleFormat formats[1] = { MacPcm::format(rawsamplesize) };

    bool opened_ok = false;
    PaError last_err = paUnanticipatedHostError;
    for (int ri = 0; ri < 1 && !opened_ok; ++ri)
    {
        if (rates[ri] <= 0.0) continue;
        for (int fi = 0; fi < 1 && !opened_ok; ++fi)
        {
            params.sampleFormat = formats[fi];
            if (Pa_IsFormatSupported(NULL, &params, rates[ri]) != paFormatIsSupported)
                continue;
            PaError err = Pa_OpenStream(&s_pa_tx, NULL, &params, rates[ri],
                                        paFramesPerBufferUnspecified, paClipOff, NULL, NULL);
            last_err = err;
            if (err == paNoError && s_pa_tx != NULL)
            {
                s_pa_tx_chans = chans;
                s_pa_tx_fmt   = formats[fi];
                s_pa_tx_open_speed = rawspeed;
                s_pa_tx_open_size  = rawsamplesize;
                s_pa_tx_open_chans = rawchannels;
                s_pa_tx_open_dev   = s_pa_tx_device;
                fprintf(stderr, "[MSHV mac audio out] %s: %.0f Hz %d ch fmt=0x%lx\n",
                        info ? info->name : "?", rates[ri], chans, (unsigned long)formats[fi]);
                opened_ok = true;
            }
        }
    }
    if (!opened_ok)
    {
        fprintf(stderr, "[MSHV mac audio out] OPEN FAILED: %s (dev=%s req=%dch %dHz)\n",
                Pa_GetErrorText(last_err), info ? info->name : "?", chans, rawspeed);
        s_pa_tx = NULL;
        return false;
    }
    PaError err = paNoError;
    err = Pa_StartStream(s_pa_tx);
    if (err != paNoError)
    {
        fprintf(stderr, "[MSHV mac audio out] START FAILED: %s\n", Pa_GetErrorText(err));
        Pa_CloseStream(s_pa_tx);
        s_pa_tx = NULL;
        return false;
    }
    audiobuffersize = 8192;
    return true;
}

bool Rawplayer::mac_putblock(void *buffer, int size)
{
    if (!s_pa_tx || s_pa_tx_fmt != MacPcm::format(rawsamplesize)) return false;
    return MacPcm::write(buffer,size,rawsamplesize,rawchannels,s_pa_tx_chans,
        [](const void *pcm,unsigned long frames){return Pa_WriteStream(s_pa_tx,pcm,frames);});
}

#endif // _MACOS_
