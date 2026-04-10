#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <GL/gl.h>
#include <GL/glx.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

#include "heart_a_mari/config.hpp"
#include "heart_a_mari/engine.hpp"

namespace {

using heart_a_mari::HeartAMariEngine;
using heart_a_mari::HeartConfig;

struct Options {
    HeartConfig config;
    bool fullscreen = true;
    bool write_default_config = false;
    int width = 1280;
    int height = 720;
    unsigned long parent_window = 0;
};

std::string config_path() {
    const char* home = std::getenv("HOME");
    return home == nullptr ? "heart-a-mari/config.ini" : std::string(home) + "/.config/heart-a-mari/config.ini";
}

std::string read_text_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        return {};
    }
    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

void write_text_file(const std::string& path, const std::string& text) {
    const std::filesystem::path file_path(path);
    if (file_path.has_parent_path()) {
        std::filesystem::create_directories(file_path.parent_path());
    }
    std::ofstream output(path);
    output << text;
}

Options parse_options(int argc, char** argv) {
    Options options;
    options.config = heart_a_mari::merge_config_text(options.config, read_text_file(config_path()));

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        auto next_value = [&](std::string_view name) -> std::string {
            if (index + 1 >= argc) {
                throw std::runtime_error(std::string("Missing value for ") + std::string(name));
            }
            return argv[++index];
        };

        if (argument == "--windowed") {
            options.fullscreen = false;
        } else if (argument == "--write-default-config") {
            options.write_default_config = true;
        } else if (argument == "--width") {
            options.width = std::stoi(next_value(argument));
        } else if (argument == "--height") {
            options.height = std::stoi(next_value(argument));
        } else if (argument == "--window-id" || argument == "-window-id") {
            options.parent_window = std::stoul(next_value(argument));
            options.fullscreen = false;
        } else if (argument == "--direction" || argument == "--motion-mode") {
            options.config = heart_a_mari::merge_config_text(options.config, "motion_mode=" + next_value(argument) + "\n");
        } else if (argument == "--colors" || argument == "--color-mode") {
            options.config = heart_a_mari::merge_config_text(options.config, "color_mode=" + next_value(argument) + "\n");
        } else if (argument == "--solid-color") {
            options.config = heart_a_mari::merge_config_text(options.config, "solid_color=" + next_value(argument) + "\n");
        } else {
            throw std::runtime_error("Unknown argument: " + argument);
        }
    }

    return options;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parse_options(argc, argv);
        if (options.write_default_config) {
            write_text_file(config_path(), heart_a_mari::serialize_config(options.config));
            return 0;
        }

        Display* display = XOpenDisplay(nullptr);
        if (display == nullptr) {
            std::cerr << "Unable to open X display\n";
            return 1;
        }

        const int screen = DefaultScreen(display);
        int attributes[] = {GLX_RGBA, GLX_DOUBLEBUFFER, GLX_DEPTH_SIZE, 16, None};
        XVisualInfo* visual = glXChooseVisual(display, screen, attributes);
        if (visual == nullptr) {
            std::cerr << "Unable to choose GLX visual\n";
            XCloseDisplay(display);
            return 1;
        }

        Window parent = RootWindow(display, screen);
        int window_x = 0;
        int window_y = 0;
        unsigned int window_width = static_cast<unsigned int>(options.width);
        unsigned int window_height = static_cast<unsigned int>(options.height);

        if (options.parent_window != 0) {
            parent = static_cast<Window>(options.parent_window);
            XWindowAttributes parent_attributes {};
            XGetWindowAttributes(display, parent, &parent_attributes);
            window_width = static_cast<unsigned int>(parent_attributes.width);
            window_height = static_cast<unsigned int>(parent_attributes.height);
        } else if (options.fullscreen) {
            window_width = static_cast<unsigned int>(DisplayWidth(display, screen));
            window_height = static_cast<unsigned int>(DisplayHeight(display, screen));
        }

        Colormap color_map = XCreateColormap(display, parent, visual->visual, AllocNone);
        XSetWindowAttributes swa {};
        swa.colormap = color_map;
        swa.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask;
        swa.background_pixel = BlackPixel(display, screen);

        Window window = XCreateWindow(display,
            parent,
            window_x,
            window_y,
            window_width,
            window_height,
            0,
            visual->depth,
            InputOutput,
            visual->visual,
            CWBackPixel | CWColormap | CWEventMask,
            &swa);

        if (options.parent_window == 0) {
            XStoreName(display, window, "heart-a-mari");
        }

        Atom wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(display, window, &wm_delete, 1);
        XMapWindow(display, window);

        GLXContext context = glXCreateContext(display, visual, nullptr, True);
        XFree(visual);
        if (context == nullptr) {
            std::cerr << "Unable to create GLX context\n";
            XDestroyWindow(display, window);
            XCloseDisplay(display);
            return 1;
        }
        glXMakeCurrent(display, window, context);

        HeartAMariEngine engine;
        engine.set_config(options.config);
        engine.resize(static_cast<int>(window_width), static_cast<int>(window_height));

        bool running = true;
        auto last_tick = std::chrono::steady_clock::now();
        float elapsed = 0.0f;

        while (running) {
            while (XPending(display) > 0) {
                XEvent event {};
                XNextEvent(display, &event);
                switch (event.type) {
                    case ClientMessage:
                        running = static_cast<Atom>(event.xclient.data.l[0]) != wm_delete ? running : false;
                        break;
                    case ConfigureNotify:
                        engine.resize(event.xconfigure.width, event.xconfigure.height);
                        break;
                    case KeyPress:
                        running = false;
                        break;
                    default:
                        break;
                }
            }

            const auto now = std::chrono::steady_clock::now();
            const std::chrono::duration<float> delta = now - last_tick;
            last_tick = now;
            elapsed += delta.count();
            engine.update(delta.count());
            engine.render(elapsed);
            glXSwapBuffers(display, window);
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }

        glXMakeCurrent(display, None, nullptr);
        glXDestroyContext(display, context);
        XDestroyWindow(display, window);
        XCloseDisplay(display);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
