#include <gst/gst.h>
#include <stdio.h>

/* A small x86_64 probe for Wine's Box64/GStreamer bridge. Avoid the newer
 * gst-inspect CLI logging APIs that are absent from Box64's wrapper table. */
int main(int argc, char **argv)
{
    GError *error = NULL;
    if (!gst_init_check(NULL, NULL, &error)) {
        fprintf(stderr, "gst_init_check failed: %s\n", error ? error->message : "unknown");
        g_clear_error(&error);
        return 1;
    }
    GstElement *decoder = gst_element_factory_make("decodebin", NULL);
    if (!decoder) {
        fputs("decodebin missing\n", stderr);
        return 2;
    }
    gst_object_unref(decoder);
    puts("decodebin OK");
    if (argc < 2) return 0;

    GstElement *pipeline = gst_parse_launch(argv[1], &error);
    if (!pipeline || error) {
        fprintf(stderr, "pipeline creation failed: %s\n", error ? error->message : "unknown");
        g_clear_error(&error);
        if (pipeline) gst_object_unref(pipeline);
        return 3;
    }
    GstBus *bus = gst_element_get_bus(pipeline);
    GstStateChangeReturn state = gst_element_set_state(pipeline, GST_STATE_PLAYING);
    GstMessage *message = state == GST_STATE_CHANGE_FAILURE ? NULL :
        gst_bus_timed_pop_filtered(bus, 15 * GST_SECOND, GST_MESSAGE_EOS | GST_MESSAGE_ERROR);
    int result = 0;
    if (!message) {
        fprintf(stderr, "pipeline failed or timed out (state=%d)\n", state);
        result = 4;
    } else if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR) {
        gchar *debug = NULL;
        gst_message_parse_error(message, &error, &debug);
        fprintf(stderr, "decode error: %s; %s\n", error->message, debug ? debug : "");
        g_clear_error(&error);
        g_free(debug);
        result = 5;
    } else {
        puts("audio/video decode reached EOS");
    }
    if (message) gst_message_unref(message);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    return result;
}
