#define COBJMACROS
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <stdio.h>

/* Run as a PE32 application to test the same WoW64/media path as old games.
 * Decode to RGB32 without opening a window or touching any game data. */
int main(int argc, char **argv)
{
    WCHAR filename[1024];
    IMFSourceReader *reader = NULL;
    IMFMediaType *type = NULL;
    IMFAttributes *attributes = NULL;
    HRESULT hr;
    unsigned int frames = 0;
    int startup = 0, result = 1;
    if (argc != 2 || !MultiByteToWideChar(CP_UTF8, 0, argv[1], -1,
                                        filename, 1024)) return 2;
    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) return 3;
    hr = MFStartup(MF_VERSION, MFSTARTUP_FULL);
    if (FAILED(hr)) goto done;
    startup = 1;
    hr = MFCreateAttributes(&attributes, 1);
    if (FAILED(hr)) goto done;
    hr = IMFAttributes_SetUINT32(attributes, &MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
    if (FAILED(hr)) goto done;
    hr = MFCreateSourceReaderFromURL(filename, attributes, &reader);
    if (FAILED(hr)) goto done;
    hr = MFCreateMediaType(&type);
    if (FAILED(hr)) goto done;
    hr = IMFMediaType_SetGUID(type, &MF_MT_MAJOR_TYPE, &MFMediaType_Video);
    if (FAILED(hr)) goto done;
    hr = IMFMediaType_SetGUID(type, &MF_MT_SUBTYPE, &MFVideoFormat_RGB32);
    if (FAILED(hr)) goto done;
    hr = IMFSourceReader_SetCurrentMediaType(reader,
        MF_SOURCE_READER_FIRST_VIDEO_STREAM, NULL, type);
    if (FAILED(hr)) goto done;
    for (unsigned int i = 0; i < 200; ++i) {
        DWORD flags = 0;
        IMFSample *sample = NULL;
        LONGLONG timestamp;
        hr = IMFSourceReader_ReadSample(reader, MF_SOURCE_READER_FIRST_VIDEO_STREAM,
            0, NULL, &flags, &timestamp, &sample);
        if (sample) {
            ++frames;
            IMFSample_Release(sample);
        }
        if (FAILED(hr) || (flags & MF_SOURCE_READERF_ERROR)) goto done;
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
            printf("Media Foundation decoded %u video frames to RGB32; EOS\n", frames);
            result = frames ? 0 : 4;
            goto done;
        }
    }
    fputs("Media Foundation did not reach EOS\n", stderr);
done:
    if (FAILED(hr)) fprintf(stderr, "Media Foundation failed: 0x%08lx\n", (unsigned long)hr);
    if (type) IMFMediaType_Release(type);
    if (reader) IMFSourceReader_Release(reader);
    if (attributes) IMFAttributes_Release(attributes);
    if (startup) MFShutdown();
    CoUninitialize();
    return result;
}
