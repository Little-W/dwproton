#define COBJMACROS
#include <windows.h>
#include <dshow.h>
#include <stdio.h>

/* Silent, hidden DirectShow playback for older PE32 games using MPEG-1. */
int main(int argc, char **argv)
{
    WCHAR filename[1024];
    IGraphBuilder *graph = NULL;
    IMediaControl *control = NULL;
    IMediaEvent *events = NULL;
    IVideoWindow *window = NULL;
    IBasicAudio *audio = NULL;
    HRESULT hr;
    long event_code = 0;
    int result = 1;
    if (argc != 2 || !MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, filename, 1024)) return 2;
    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) return 3;
    hr = CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER,
                          &IID_IGraphBuilder, (void **)&graph);
    if (FAILED(hr)) goto done;
    hr = IGraphBuilder_QueryInterface(graph, &IID_IVideoWindow, (void **)&window);
    if (SUCCEEDED(hr)) IVideoWindow_put_AutoShow(window, OAFALSE);
    hr = IGraphBuilder_QueryInterface(graph, &IID_IBasicAudio, (void **)&audio);
    if (SUCCEEDED(hr)) IBasicAudio_put_Volume(audio, -10000);
    hr = IGraphBuilder_RenderFile(graph, filename, NULL);
    if (FAILED(hr)) goto done;
    hr = IGraphBuilder_QueryInterface(graph, &IID_IMediaControl, (void **)&control);
    if (FAILED(hr)) goto done;
    hr = IGraphBuilder_QueryInterface(graph, &IID_IMediaEvent, (void **)&events);
    if (FAILED(hr)) goto done;
    hr = IMediaControl_Run(control);
    if (FAILED(hr)) goto done;
    hr = IMediaEvent_WaitForCompletion(events, 15000, &event_code);
    if (SUCCEEDED(hr) && event_code == EC_COMPLETE) {
        puts("DirectShow silent playback reached EOS");
        result = 0;
    }
done:
    if (FAILED(hr)) fprintf(stderr, "DirectShow failed: 0x%08lx\n", (unsigned long)hr);
    if (control) IMediaControl_Stop(control);
    if (events) IMediaEvent_Release(events);
    if (control) IMediaControl_Release(control);
    if (window) IVideoWindow_Release(window);
    if (audio) IBasicAudio_Release(audio);
    if (graph) IGraphBuilder_Release(graph);
    CoUninitialize();
    return result;
}
