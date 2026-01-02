#include <iostream>
#include <X11/X.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

constexpr int width  = 1920 / 2;
constexpr int height = 1080 / 2;

Status toggle_maximize(Display* display, Window window) {
    XClientMessageEvent event = {};
    Atom wm_state             = XInternAtom(display, "_NET_WM_STATE", False);
    Atom max_hort = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom max_vert = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_VERT", False);

    if (wm_state == None) return 0;

    event.type         = ClientMessage;
    event.format       = 32;
    event.window       = window;
    event.message_type = wm_state;
    event.data.l[0] =
     2; // _NET_WM_STATE_TOGGLE 2 according to spec; Not defined in my headers
    event.data.l[1] = max_hort;
    event.data.l[2] = max_vert;
    event.data.l[3] = 1;

    return XSendEvent(display, DefaultRootWindow(display), False,
                      SubstructureNotifyMask, (XEvent*) &event);
}

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
    if (!setlocale(LC_ALL, ""))
        std::cerr << "Warning: Could not set default locale." << std::endl;
    // Set Xlib to use the locale you just set
    XSetLocaleModifiers("");

    // Display location
    Display* display = XOpenDisplay(0);
    if (!display) {
        std::cout << "No display available" << std::endl;
        return -1;
    }

    // Window and screen identification
    Window root        = DefaultRootWindow(display);
    int default_screen = DefaultScreen(display);

    // Screen info gathering
    int screen_bit_depth    = 24;
    XVisualInfo visual_info = {};
    if (!XMatchVisualInfo(display, default_screen, screen_bit_depth, TrueColor,
                          &visual_info)) {
        std::cout << "No matching visual info" << std::endl;
        return -2;
    }

    // Window creation
    XSetWindowAttributes window_attributes;
    window_attributes.background_pixel = 0;
    window_attributes.event_mask =
     StructureNotifyMask | KeyPressMask | KeyReleaseMask;
    window_attributes.colormap =
     XCreateColormap(display, root, visual_info.visual, AllocNone);
    unsigned long attribute_mask = CWBackPixel | CWColormap | CWEventMask;

    Window window = XCreateWindow(
     display, root, 1920 / 4, 1080 / 4, width, height, 0, visual_info.depth,
     InputOutput, visual_info.visual, attribute_mask, &window_attributes);

    if (!window) {
        std::cout << "Window wasn't created properly" << std::endl;
        return -3;
    }

    XStoreName(display, window, "Cachiv X11 Window Test");
    XSizeHints hints  = {};
    hints.flags      |= PMinSize;
    hints.flags      |= PMaxSize;
    hints.min_width   = 1920 / 8;
    hints.min_height  = 1080 / 8;
    hints.max_width   = 1920;
    hints.max_height  = 1080;
    XSetWMNormalHints(display, window, &hints);

    XIM input_method = XOpenIM(display, 0, 0, 0);
    if (!input_method)
        std::cout << "Input Method could not be opened" << std::endl;
    XIMStyles* styles = 0;
    if (XGetIMValues(input_method, XNQueryInputStyle, &styles, NULL) || !styles)
        std::cout << "Input Styles could not be retrieved" << std::endl;
    XIMStyle best_style = 0;
    for (int i = 0; i < styles->count_styles; i++) {
        XIMStyle thisStyle = styles->supported_styles[i];
        if (thisStyle == (XIMPreeditNothing | XIMStatusNothing)) {
            best_style = thisStyle;
            break;
        }
    }
    XFree(styles);
    if (!best_style)
        std::cout << "No matching input style could be determined" << std::endl;
    ;
    XIC xInputContext =
     XCreateIC(input_method, XNInputStyle, best_style, XNClientWindow, window,
               XNFocusWindow, window, NULL);
    if (!xInputContext)
        std::cout << "Input Context could not be created" << std::endl;
    ;

    XMapWindow(display, window);
    XFlush(display);

    Atom WM_DELETE_WINDOW = XInternAtom(display, "WM_DELETE_WINDOW", False);
    if (!XSetWMProtocols(display, window, &WM_DELETE_WINDOW, 1))
        std::cout << "Couldn't register WM_DELETE_WINDOW property" << std::endl;

    bool should_close = false;
    while (!should_close) {
        XEvent event = {};
        while (XPending(display) > 0) {
            XNextEvent(display, &event);
            if (XFilterEvent(&event, window)) continue;

            switch (event.type) {
                case DestroyNotify: {
                    XDestroyWindowEvent* evt_data =
                     (XDestroyWindowEvent*) &event;
                    if (evt_data->window == window) should_close = 1;
                } break;
                case ClientMessage: {
                    XClientMessageEvent* evt_data =
                     (XClientMessageEvent*) &event;
                    if ((Atom) evt_data->data.l[0] == WM_DELETE_WINDOW) {
                        XDestroyWindow(display, window);
                        should_close = 1;
                    }
                } break;
                case KeyPress: {
                    XKeyPressedEvent* evt_data = (XKeyPressedEvent*) &event;

                    int symbol    = 0;
                    Status status = 0;
                    Xutf8LookupString(xInputContext, evt_data, (char*) &symbol,
                                      4, 0, &status);

                    if (status == XBufferOverflow) {
                        // Should not happen since there are no utf-8 characters
                        // larger than 24bits, but something to be aware of when
                        // used to directly write to a string buffer
                        std::cout
                         << "Buffer overflow when trying to create keyboard "
                            "symbol map"
                         << std::endl;
                    } else if (status == XLookupChars) {
                        std::cout << (char*) &symbol << std::endl;
                    }

                    /* char buffer[32];
                    Status status = 0;
                    Xutf8LookupString(xInputContext, evt_data, buffer,
                                      sizeof(buffer) - 1, 0, &status);

                    if (status == XBufferOverflow) {
                        // Should not happen since there are no utf-8 characters
                        // larger than 24bits, but something to be aware of when
                        // used to directly write to a string buffer
                        std::cout
                         << "Buffer overflow when trying to create keyboard "
                            "symbol map"
                         << std::endl;
                    } else if (status == XLookupChars ||
                               status == XLookupBoth) {
                        buffer[sizeof(buffer) - 1] =
                         '\0'; // Ensure it is null-terminated
                        std::cout << buffer << std::endl;
                    } */

                    if (evt_data->keycode == XKeysymToKeycode(display, XK_Left))
                        std::cout << "left arrow pressed" << std::endl;
                    if (evt_data->keycode ==
                        XKeysymToKeycode(display, XK_Right))
                        std::cout << "right arrow pressed" << std::endl;
                    if (evt_data->keycode == XKeysymToKeycode(display, XK_Up))
                        std::cout << "up arrow pressed" << std::endl;
                    if (evt_data->keycode == XKeysymToKeycode(display, XK_Down))
                        std::cout << "down arrow pressed" << std::endl;
                } break;
                case KeyRelease: {
                    XKeyPressedEvent* evt_data = (XKeyPressedEvent*) &event;

                    if (evt_data->keycode == XKeysymToKeycode(display, XK_Left))
                        std::cout << "left arrow released" << std::endl;
                    if (evt_data->keycode ==
                        XKeysymToKeycode(display, XK_Right))
                        std::cout << "right arrow released" << std::endl;
                    if (evt_data->keycode == XKeysymToKeycode(display, XK_Up))
                        std::cout << "up arrow released" << std::endl;
                    if (evt_data->keycode == XKeysymToKeycode(display, XK_Down))
                        std::cout << "down arrow released" << std::endl;
                } break;
            }
        }
    };

    return 0;
}
