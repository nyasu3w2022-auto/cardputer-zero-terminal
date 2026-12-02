/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "desktop_simulator_frame.h"

#if USE_DESKTOP

#include "asset_manager.h"
#include "desktop_virtual_keypad.h"
#include "linux_input.h"
#include "logger.h"
#include "theme.h"

#include <SDL.h>
#include <png.h>

#include <algorithm>
#include <utility>
#include <vector>

namespace app {
namespace {

constexpr SDL_Rect kScreenRect{DesktopSimulatorFrame::kScreenX,
                               DesktopSimulatorFrame::kScreenY,
                               view::kScreenWidth,
                               view::kScreenHeight};

uint32_t map_control_key(SDL_Keycode key) {
    switch (key) {
        case SDLK_RIGHT:
        case SDLK_KP_PLUS:
            return LV_KEY_RIGHT;
        case SDLK_LEFT:
        case SDLK_KP_MINUS:
            return LV_KEY_LEFT;
        case SDLK_UP:
            return LV_KEY_UP;
        case SDLK_DOWN:
            return LV_KEY_DOWN;
        case SDLK_ESCAPE:
            return LV_KEY_ESC;
        case SDLK_BACKSPACE:
            return LV_KEY_BACKSPACE;
        case SDLK_DELETE:
            return LV_KEY_DEL;
        case SDLK_KP_ENTER:
        case SDLK_RETURN:
            return LV_KEY_ENTER;
        case SDLK_TAB:
        case SDLK_PAGEDOWN:
            return LV_KEY_NEXT;
        case SDLK_PAGEUP:
            return LV_KEY_PREV;
        case SDLK_HOME:
            return LV_KEY_HOME;
        case SDLK_END:
            return LV_KEY_END;
        case SDLK_PRINTSCREEN:
            return platform::kKeyPrintScreen;
        case SDLK_HELP:
            return platform::kKeyHelp;
        case SDLK_4:
        case SDLK_KP_4:
            return '4';
        default:
            return 0;
    }
}

uint32_t utf8_character_size(const char* text) {
    const auto lead = static_cast<uint8_t>(*text);
    if ((lead & 0x80U) == 0) return 1;
    if ((lead & 0xe0U) == 0xc0U) return 2;
    if ((lead & 0xf0U) == 0xe0U) return 3;
    if ((lead & 0xf8U) == 0xf0U) return 4;
    return 1;
}

VTermModifier terminal_modifiers(uint16_t sdl_modifiers) {
    int modifiers = VTERM_MOD_NONE;
    if (sdl_modifiers & KMOD_SHIFT) modifiers |= VTERM_MOD_SHIFT;
    if (sdl_modifiers & KMOD_CTRL) modifiers |= VTERM_MOD_CTRL;
    // Right Alt is exclusively the simulator's Fn key, never terminal Alt.
    if (sdl_modifiers & KMOD_LALT) modifiers |= VTERM_MOD_ALT;
    return static_cast<VTermModifier>(modifiers);
}

VTermKey terminal_control_key(SDL_Keycode key) {
    switch (key) {
        case SDLK_RETURN: return VTERM_KEY_ENTER;
        case SDLK_TAB: return VTERM_KEY_TAB;
        case SDLK_BACKSPACE: return VTERM_KEY_BACKSPACE;
        case SDLK_ESCAPE: return VTERM_KEY_ESCAPE;
        case SDLK_UP: return VTERM_KEY_UP;
        case SDLK_DOWN: return VTERM_KEY_DOWN;
        case SDLK_LEFT: return VTERM_KEY_LEFT;
        case SDLK_RIGHT: return VTERM_KEY_RIGHT;
        case SDLK_INSERT: return VTERM_KEY_INS;
        case SDLK_DELETE: return VTERM_KEY_DEL;
        case SDLK_HOME: return VTERM_KEY_HOME;
        case SDLK_END: return VTERM_KEY_END;
        case SDLK_PAGEUP: return VTERM_KEY_PAGEUP;
        case SDLK_PAGEDOWN: return VTERM_KEY_PAGEDOWN;
        case SDLK_KP_ENTER: return VTERM_KEY_KP_ENTER;
        case SDLK_KP_0: return VTERM_KEY_KP_0;
        case SDLK_KP_1: return VTERM_KEY_KP_1;
        case SDLK_KP_2: return VTERM_KEY_KP_2;
        case SDLK_KP_3: return VTERM_KEY_KP_3;
        case SDLK_KP_4: return VTERM_KEY_KP_4;
        case SDLK_KP_5: return VTERM_KEY_KP_5;
        case SDLK_KP_6: return VTERM_KEY_KP_6;
        case SDLK_KP_7: return VTERM_KEY_KP_7;
        case SDLK_KP_8: return VTERM_KEY_KP_8;
        case SDLK_KP_9: return VTERM_KEY_KP_9;
        case SDLK_KP_MULTIPLY: return VTERM_KEY_KP_MULT;
        case SDLK_KP_PLUS: return VTERM_KEY_KP_PLUS;
        case SDLK_KP_COMMA: return VTERM_KEY_KP_COMMA;
        case SDLK_KP_MINUS: return VTERM_KEY_KP_MINUS;
        case SDLK_KP_PERIOD: return VTERM_KEY_KP_PERIOD;
        case SDLK_KP_DIVIDE: return VTERM_KEY_KP_DIVIDE;
        case SDLK_KP_EQUALS: return VTERM_KEY_KP_EQUAL;
        default:
            if (key >= SDLK_F1 && key <= SDLK_F12) {
                return static_cast<VTermKey>(VTERM_KEY_FUNCTION(key - SDLK_F1 + 1));
            }
            return VTERM_KEY_NONE;
    }
}

char terminal_ascii(SDL_Keycode key, uint16_t modifiers) {
    if (key < 32 || key > 126) return 0;
    char character = static_cast<char>(key);
    const bool shift = (modifiers & KMOD_SHIFT) != 0;
    if (character >= 'a' && character <= 'z') {
        if (shift != ((modifiers & KMOD_CAPS) != 0)) character = static_cast<char>(character - 'a' + 'A');
    }
    else if (shift) {
        constexpr char base[] = "1234567890-=[]\\;',./`";
        constexpr char shifted[] = "!@#$%^&*()_+{}|:\"<>?~";
        for (size_t index = 0; base[index] != '\0'; ++index) {
            if (character == base[index]) {
                character = shifted[index];
                break;
            }
        }
    }
    return character;
}

bool is_modifier_key(SDL_Keycode key) {
    return key == SDLK_LSHIFT || key == SDLK_RSHIFT || key == SDLK_LCTRL || key == SDLK_RCTRL ||
           key == SDLK_LALT || key == SDLK_RALT || key == SDLK_LGUI || key == SDLK_RGUI ||
           key == SDLK_CAPSLOCK || key == SDLK_NUMLOCKCLEAR || key == SDLK_SCROLLLOCK;
}

bool is_pan(terminal::LocalAction action) {
    using terminal::LocalAction;
    return action == LocalAction::PanUp || action == LocalAction::PanLeft ||
           action == LocalAction::PanDown || action == LocalAction::PanRight;
}

uint16_t modifier_flag(SDL_Keycode key) {
    switch (key) {
        case SDLK_LSHIFT: return KMOD_LSHIFT;
        case SDLK_RSHIFT: return KMOD_RSHIFT;
        case SDLK_LCTRL: return KMOD_LCTRL;
        case SDLK_RCTRL: return KMOD_RCTRL;
        case SDLK_LALT: return KMOD_LALT;
        case SDLK_RALT: return KMOD_RALT;
        default: return 0;
    }
}

std::string duplicate_text_candidate(SDL_Keycode key, uint16_t modifiers) {
    if (const auto character = terminal_ascii(key, modifiers)) return std::string(1, character);
    switch (key) {
        case SDLK_ESCAPE: return std::string(1, '\x1b');
        case SDLK_KP_0: return "0";
        case SDLK_KP_1: return "1";
        case SDLK_KP_2: return "2";
        case SDLK_KP_3: return "3";
        case SDLK_KP_4: return "4";
        case SDLK_KP_5: return "5";
        case SDLK_KP_6: return "6";
        case SDLK_KP_7: return "7";
        case SDLK_KP_8: return "8";
        case SDLK_KP_9: return "9";
        case SDLK_KP_MULTIPLY: return "*";
        case SDLK_KP_PLUS: return "+";
        case SDLK_KP_COMMA: return ",";
        case SDLK_KP_MINUS: return "-";
        case SDLK_KP_PERIOD: return ".";
        case SDLK_KP_DIVIDE: return "/";
        case SDLK_KP_EQUALS: return "=";
        default: return {};
    }
}

std::uint64_t terminal_event_time(uint32_t timestamp) {
    const auto now = terminal::EscapeHold::clock_ms();
    // SDL timestamps are 32-bit ticks. Signed subtraction is wrap-safe for
    // recent events; synthetic future timestamps clamp to current time.
    const auto age = static_cast<int32_t>(SDL_GetTicks() - timestamp);
    return age > 0 ? now - std::min<std::uint64_t>(now, static_cast<uint32_t>(age)) : now;
}

} // namespace

DesktopSimulatorFrame::DesktopSimulatorFrame(const AssetManager& assets) {
    initialized_ = initialize_sdl() && load_shell_textures(assets) && initialize_display();
    if (!initialized_) {
        LOG_ERROR("failed to initialize desktop SDL compositor");
    }
}

DesktopSimulatorFrame::~DesktopSimulatorFrame() {
    set_terminal_input_callback({});
    if (theme_observer_) {
        lv_observer_remove(theme_observer_);
        theme_observer_ = nullptr;
    }

    keypad_.reset();
    if (pointer_) lv_indev_delete(pointer_);
    if (encoder_) lv_indev_delete(encoder_);
    pointer_ = nullptr;
    encoder_ = nullptr;

    if (display_) {
        lv_display_delete(display_);
        display_ = nullptr;
    }
    if (lvgl_texture_) SDL_DestroyTexture(lvgl_texture_);
    if (light_texture_) SDL_DestroyTexture(light_texture_);
    if (dark_texture_) SDL_DestroyTexture(dark_texture_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);

    SDL_StopTextInput();
    SDL_Quit();
}

lv_display_t* DesktopSimulatorFrame::display() const {
    return initialized_ ? display_ : nullptr;
}

bool DesktopSimulatorFrame::initialize_sdl() {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
    SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        LOG_ERROR("SDL_Init failed: {}", SDL_GetError());
        return false;
    }

    window_ = SDL_CreateWindow("ZRTerm",
                               SDL_WINDOWPOS_CENTERED,
                               SDL_WINDOWPOS_CENTERED,
                               kWidth,
                               kHeight,
                               SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window_) {
        LOG_ERROR("SDL_CreateWindow failed: {}", SDL_GetError());
        return false;
    }

    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        LOG_WARN("accelerated vsync renderer unavailable: {}", SDL_GetError());
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED);
    }
    if (!renderer_) {
        LOG_WARN("hardware renderer unavailable, falling back to software: {}", SDL_GetError());
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer_) {
        LOG_ERROR("SDL_CreateRenderer failed: {}", SDL_GetError());
        return false;
    }

    if (SDL_RenderSetLogicalSize(renderer_, kWidth, kHeight) != 0) {
        LOG_ERROR("SDL_RenderSetLogicalSize failed: {}", SDL_GetError());
        return false;
    }

    SDL_RendererInfo info{};
    SDL_GetRendererInfo(renderer_, &info);
    LOG_INFO("SDL renderer: {} accelerated={} vsync={}",
             info.name ? info.name : "unknown",
             (info.flags & SDL_RENDERER_ACCELERATED) != 0,
             (info.flags & SDL_RENDERER_PRESENTVSYNC) != 0);
    SDL_StartTextInput();
    lv_tick_set_cb(SDL_GetTicks);
    lv_delay_set_cb(SDL_Delay);
    return true;
}

bool DesktopSimulatorFrame::load_shell_textures(const AssetManager& assets) {
    const auto light_path = assets.resolve("images/cp0-light.png");
    const auto dark_path = assets.resolve("images/cp0-dark.png");
    if (light_path.empty() || dark_path.empty()) {
        LOG_ERROR("desktop simulator shell assets are missing");
        return false;
    }

    light_texture_ = load_png_texture(light_path.string().c_str());
    dark_texture_ = load_png_texture(dark_path.string().c_str());
    return light_texture_ && dark_texture_;
}

SDL_Texture* DesktopSimulatorFrame::load_png_texture(const char* path) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&image, path)) {
        LOG_ERROR("failed to read PNG {}: {}", path, image.message);
        return nullptr;
    }

    image.format = PNG_FORMAT_RGBA;
    std::vector<uint8_t> pixels(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr)) {
        LOG_ERROR("failed to decode PNG {}: {}", path, image.message);
        png_image_free(&image);
        return nullptr;
    }

    auto* surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(),
                                                        static_cast<int>(image.width),
                                                        static_cast<int>(image.height),
                                                        32,
                                                        static_cast<int>(image.width * 4U),
                                                        SDL_PIXELFORMAT_RGBA32);
    if (!surface) {
        LOG_ERROR("failed to create SDL surface for {}: {}", path, SDL_GetError());
        png_image_free(&image);
        return nullptr;
    }

    auto* texture = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_FreeSurface(surface);
    png_image_free(&image);
    if (!texture) {
        LOG_ERROR("failed to create SDL texture for {}: {}", path, SDL_GetError());
    }
    return texture;
}

bool DesktopSimulatorFrame::initialize_display() {
    lvgl_texture_ = SDL_CreateTexture(renderer_,
                                      SDL_PIXELFORMAT_ARGB8888,
                                      SDL_TEXTUREACCESS_STREAMING,
                                      view::kScreenWidth,
                                      view::kScreenHeight);
    if (!lvgl_texture_) {
        LOG_ERROR("failed to create LVGL SDL texture: {}", SDL_GetError());
        return false;
    }
    SDL_SetTextureBlendMode(lvgl_texture_, SDL_BLENDMODE_NONE);
#if SDL_VERSION_ATLEAST(2, 0, 12)
    SDL_SetTextureScaleMode(lvgl_texture_, SDL_ScaleModeNearest);
#endif

    display_ = lv_display_create(view::kScreenWidth, view::kScreenHeight);
    if (!display_) {
        return false;
    }

    framebuffer_.resize(static_cast<size_t>(view::kScreenWidth) * view::kScreenHeight);
    lv_display_set_driver_data(display_, this);
    lv_display_set_color_format(display_, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display_,
                           framebuffer_.data(),
                           nullptr,
                           framebuffer_.size() * sizeof(framebuffer_[0]),
                           LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(display_, flush_cb);

    pointer_ = lv_indev_create();
    lv_indev_set_type(pointer_, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer_, pointer_read_cb);
    lv_indev_set_driver_data(pointer_, this);
    lv_indev_set_mode(pointer_, LV_INDEV_MODE_EVENT);
    lv_indev_set_display(pointer_, display_);

    encoder_ = lv_indev_create();
    lv_indev_set_type(encoder_, LV_INDEV_TYPE_ENCODER);
    lv_indev_set_read_cb(encoder_, encoder_read_cb);
    lv_indev_set_driver_data(encoder_, this);
    lv_indev_set_mode(encoder_, LV_INDEV_MODE_EVENT);
    lv_indev_set_display(encoder_, display_);

    keypad_ = std::make_unique<DesktopVirtualKeypad>(display_);
    render();
    return true;
}

void DesktopSimulatorFrame::set_terminal_input_callback(terminal::InputCallback callback) {
    terminal_escape_hold_.cancel(terminal_input_callback_);
    terminal_input_callback_ = std::move(callback);
    terminal_pressed_keys_.clear();
    terminal_suppressed_text_.clear();
    terminal_blocked_text_.clear();
    terminal_text_needs_keydown_ = terminal_modal_;
    terminal_sdl_modifiers_ = static_cast<uint16_t>(SDL_GetModState());
    terminal_held_modifiers_ = terminal_sdl_modifiers_ & (KMOD_SHIFT | KMOD_CTRL | KMOD_ALT);
    terminal_fn_pressed_ = (terminal_sdl_modifiers_ & KMOD_RALT) != 0;
    suppress_terminal_text_ = false;
    if (keypad_) {
        keypad_->set_terminal_input_callback(terminal_input_callback_);
        keypad_->physical_modifiers_ = terminal_modifiers(terminal_sdl_modifiers_);
        keypad_->physical_fn_active_ = terminal_fn_pressed_;
        keypad_->set_terminal_modal(terminal_modal_);
    }
    if (terminal_input_callback_) quarantine_terminal_keys();
}

void DesktopSimulatorFrame::capture_terminal_text(const std::string& candidate, bool suppress) {
    if (candidate.empty()) return;
    const auto capture = [this, suppress](const std::string& text) {
        if (suppress) terminal_blocked_text_.insert(text);
        else terminal_blocked_text_.erase(text);
    };
    capture(candidate);
    // SDL may deliver the character after Shift has changed. Keep both letter
    // cases owned by the original chord until a new ordinary down of that key.
    if (candidate.size() == 1 && candidate[0] >= 'a' && candidate[0] <= 'z')
        capture(std::string(1, static_cast<char>(candidate[0] - 'a' + 'A')));
    else if (candidate.size() == 1 && candidate[0] >= 'A' && candidate[0] <= 'Z')
        capture(std::string(1, static_cast<char>(candidate[0] - 'A' + 'a')));
}

void DesktopSimulatorFrame::set_terminal_modal(bool modal) {
    terminal_modal_ = modal;
    if (modal) {
        terminal_text_needs_keydown_ = true;
        for (auto& entry : terminal_pressed_keys_) {
            auto& press = entry.second;
            press.quarantined = true;
            press.suppress_text = true;
            capture_terminal_text(press.suppressed_text, true);
        }
    }
    // Never call quarantine_terminal_keys() here: it cancels EscapeHold.
    if (keypad_) keypad_->set_terminal_modal(modal);
}

void DesktopSimulatorFrame::quarantine_terminal_keys() {
    terminal_escape_hold_.cancel(terminal_input_callback_);
    SDL_PumpEvents();
    int count = 0;
    const auto* keys = SDL_GetKeyboardState(&count);
    for (int scan = 0; scan < count; ++scan) {
        if (!keys[scan]) continue;
        TerminalPress press{};
        press.quarantined = true;
        press.suppress_text = true;
        const auto key = SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(scan));
        press.suppressed_text = duplicate_text_candidate(key, terminal_sdl_modifiers_);
        capture_terminal_text(press.suppressed_text, true);
        terminal_pressed_keys_[key] = press;
    }
}

void DesktopSimulatorFrame::bind_dark_mode(lv_subject_t* dark_mode_subject) {
    if (!dark_mode_subject) {
        return;
    }
    if (theme_observer_) {
        lv_observer_remove(theme_observer_);
    }
    theme_observer_ = lv_subject_add_observer(dark_mode_subject, theme_observer, this);
}

void DesktopSimulatorFrame::theme_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* frame = static_cast<DesktopSimulatorFrame*>(lv_observer_get_user_data(observer));
    if (frame) {
        frame->set_dark_mode(lv_subject_get_int(subject) != 0);
    }
}

void DesktopSimulatorFrame::set_dark_mode(bool dark_mode) {
    dark_mode_ = dark_mode;
    render();
}

void DesktopSimulatorFrame::flush_cb(lv_display_t* display, const lv_area_t* area, uint8_t* px_map) {
    LV_UNUSED(area);
    LV_UNUSED(px_map);
    auto* frame = static_cast<DesktopSimulatorFrame*>(lv_display_get_driver_data(display));
    if (frame && lv_display_flush_is_last(display)) {
        SDL_UpdateTexture(frame->lvgl_texture_,
                          nullptr,
                          frame->framebuffer_.data(),
                          view::kScreenWidth * static_cast<int>(sizeof(uint32_t)));
        frame->render();
    }
    lv_display_flush_ready(display);
}

void DesktopSimulatorFrame::pointer_read_cb(lv_indev_t* indev, lv_indev_data_t* data) {
    auto* frame = static_cast<DesktopSimulatorFrame*>(lv_indev_get_driver_data(indev));
    data->point.x = frame->pointer_x_;
    data->point.y = frame->pointer_y_;
    data->state = frame->pointer_pressed_ ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void DesktopSimulatorFrame::encoder_read_cb(lv_indev_t* indev, lv_indev_data_t* data) {
    auto* frame = static_cast<DesktopSimulatorFrame*>(lv_indev_get_driver_data(indev));
    data->enc_diff = frame->encoder_diff_;
    data->state = frame->encoder_pressed_ ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    frame->encoder_diff_ = 0;
}

bool DesktopSimulatorFrame::process_events() {
    if (!initialized_) {
        return false;
    }

    bool running = true;
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        handle_event(event, running);
    }
    if (terminal_input_callback_) {
        if (keypad_ && (keypad_->terminal_modifiers() != VTERM_MOD_NONE || keypad_->fn_active_ ||
                        keypad_->mode_ != DesktopVirtualKeypad::Mode::Base)) {
            terminal_escape_hold_.cancel(terminal_input_callback_);
        }
        terminal_escape_hold_.advance(terminal::EscapeHold::clock_ms(), terminal_input_callback_);
    }
    if (keypad_) keypad_->poll_terminal_repeat();
    return running;
}

void DesktopSimulatorFrame::handle_event(const SDL_Event& event, bool& running) {
    switch (event.type) {
        case SDL_QUIT:
            running = false;
            set_terminal_input_callback({});
            return;
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_CLOSE) {
                running = false;
                set_terminal_input_callback({});
            }
            if (event.window.event == SDL_WINDOWEVENT_EXPOSED) render();
            if (event.window.event == SDL_WINDOWEVENT_LEAVE) {
                update_pointer(0, 0, false);
                if (terminal_input_callback_ && keypad_) keypad_->handle_pointer(-1, -1, false);
            }
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST && terminal_input_callback_) {
                terminal_escape_hold_.cancel(terminal_input_callback_);
                terminal_pressed_keys_.clear();
                terminal_suppressed_text_.clear();
                terminal_sdl_modifiers_ = 0;
                terminal_held_modifiers_ = 0;
                terminal_fn_pressed_ = false;
                suppress_terminal_text_ = false;
                if (keypad_) {
                    keypad_->handle_pointer(-1, -1, false);
                    keypad_->clear_one_shot_modifiers();
                    keypad_->physical_modifiers_ = VTERM_MOD_NONE;
                    keypad_->physical_fn_active_ = false;
                }
            }
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED && terminal_input_callback_) {
                quarantine_terminal_keys();
            }
            return;
        case SDL_MOUSEMOTION:
            update_pointer(event.motion.x, event.motion.y, pointer_pressed_);
            return;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
            const bool pressed = event.type == SDL_MOUSEBUTTONDOWN;
            if (event.button.button == SDL_BUTTON_LEFT) {
                float logical_x = 0.0F;
                float logical_y = 0.0F;
                SDL_RenderWindowToLogical(renderer_, event.button.x, event.button.y, &logical_x, &logical_y);
                const auto x = static_cast<int32_t>(logical_x);
                const auto y = static_cast<int32_t>(logical_y);
                const bool in_screen = x >= kScreenRect.x && x < kScreenRect.x + kScreenRect.w &&
                                       y >= kScreenRect.y && y < kScreenRect.y + kScreenRect.h;
                update_pointer(event.button.x, event.button.y, pressed && in_screen);
                keypad_->handle_pointer(x, y, pressed);
                if (terminal_input_callback_ &&
                    (keypad_->terminal_modifiers() != VTERM_MOD_NONE || keypad_->fn_active_ ||
                     keypad_->mode_ != DesktopVirtualKeypad::Mode::Base)) {
                    terminal_escape_hold_.cancel(terminal_input_callback_);
                }
                render();
            }
            else if (event.button.button == SDL_BUTTON_MIDDLE) {
                encoder_pressed_ = pressed;
                lv_indev_read(encoder_);
            }
            return;
        }
        case SDL_MOUSEWHEEL:
            encoder_diff_ = static_cast<int16_t>(-event.wheel.y);
            lv_indev_read(encoder_);
            return;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            if (terminal_input_callback_) {
                handle_terminal_key(event);
                return;
            }
            if (event.key.repeat) {
                return;
            }
            const auto control = map_control_key(event.key.keysym.sym);
            if (control != 0) {
                emit_physical_key(static_cast<int32_t>(control), event.type == SDL_KEYDOWN);
            }
            return;
        }
        case SDL_TEXTINPUT: {
            if (terminal_input_callback_) {
                const std::string text = event.text.text;
                const bool duplicate = suppress_terminal_text_ && !terminal_suppressed_text_.empty() &&
                    text == terminal_suppressed_text_;
                suppress_terminal_text_ = false;
                if (terminal_modal_ || terminal_text_needs_keydown_ ||
                    terminal_blocked_text_.count(text) || duplicate || terminal_fn_pressed_ ||
                    (terminal_sdl_modifiers_ & (KMOD_CTRL | KMOD_LALT | KMOD_RALT)) ||
                    (keypad_ && keypad_->fn_active_)) {
                    return;
                }
                terminal::TerminalInputEvent input{};
                input.kind = terminal::TerminalInputEvent::Kind::Text;
                input.modifiers = terminal_modifiers(terminal_sdl_modifiers_);
                input.text = text;
                if (keypad_) {
                    input.modifiers = static_cast<VTermModifier>(input.modifiers | keypad_->terminal_modifiers());
                    input.text = keypad_->terminal_text(std::move(input.text));
                    keypad_->clear_one_shot_modifiers();
                }
                if (!input.text.empty()) terminal_input_callback_(input);
                render();
                return;
            }
            const char* cursor = event.text.text;
            while (*cursor != '\0') {
                const auto length = utf8_character_size(cursor);
                uint32_t key = 0;
                std::copy_n(reinterpret_cast<const uint8_t*>(cursor),
                            std::min<uint32_t>(length, sizeof(key)),
                            reinterpret_cast<uint8_t*>(&key));
                if (keypad_ && key != '4') {
                    keypad_->emit_key(key);
                }
                cursor += length;
            }
            return;
        }
        default:
            return;
    }
}

void DesktopSimulatorFrame::handle_terminal_key(const SDL_Event& event) {
    const auto key = event.key.keysym.sym;
    const bool pressed = event.type == SDL_KEYDOWN;
    const auto flag = modifier_flag(key);
    if (flag != 0) {
        if (pressed) terminal_held_modifiers_ |= flag;
        else terminal_held_modifiers_ &= ~flag;
    }
    terminal_sdl_modifiers_ = event.key.keysym.mod | terminal_held_modifiers_;
    if (!pressed) terminal_sdl_modifiers_ &= ~flag;
    if (key == SDLK_RALT) {
        terminal_fn_pressed_ = pressed;
        if (!pressed) terminal_sdl_modifiers_ &= ~KMOD_RALT;
    }
    if (keypad_) {
        keypad_->physical_modifiers_ = terminal_modifiers(terminal_sdl_modifiers_);
        keypad_->physical_fn_active_ = terminal_fn_pressed_ || (terminal_sdl_modifiers_ & KMOD_RALT);
    }
    if (is_modifier_key(key)) {
        if (pressed && !event.key.repeat) {
            terminal_escape_hold_.cancel(terminal_input_callback_);
            if (keypad_) keypad_->pointer_escape_hold_.cancel(keypad_->terminal_input_callback_);
        }
        if (!pressed) terminal_pressed_keys_.erase(key);
        return;
    }
    if (!pressed) {
        const auto found = terminal_pressed_keys_.find(key);
        const bool escape = found != terminal_pressed_keys_.end() && found->second.escape_hold;
        terminal_pressed_keys_.erase(key);
        if (escape) terminal_escape_hold_.cancel(terminal_input_callback_);
        return;
    }

    auto found = terminal_pressed_keys_.find(key);
    if (found != terminal_pressed_keys_.end()) {
        const auto press = found->second;
        if (press.quarantined || !event.key.repeat) return;
        suppress_terminal_text_ = press.suppress_text;
        terminal_suppressed_text_ = press.suppressed_text;
        if (press.escape_hold && terminal_escape_hold_.held()) return;
        // All local actions are edges except pan (including help and zoom).
        if (press.emit && !(press.event.kind == terminal::TerminalInputEvent::Kind::Local &&
                            !is_pan(press.event.action))) {
            terminal_input_callback_(press.event);
        }
        return;
    }
    // Stale repeats cannot arm/restart a hold or create a captured shortcut.
    if (event.key.repeat) return;

    TerminalPress press{};
    auto& input = press.event;
    input.modifiers = terminal_modifiers(terminal_sdl_modifiers_);
    if (keypad_) input.modifiers = static_cast<VTermModifier>(input.modifiers | keypad_->terminal_modifiers());
    const bool fn = terminal_fn_pressed_ || (terminal_sdl_modifiers_ & KMOD_RALT) ||
                    (keypad_ && keypad_->fn_active_);
    if (fn) {
        press.suppress_text = true;
        press.emit = DesktopVirtualKeypad::make_fn_event(key, input.modifiers, input);
    }
    else if (const auto control = terminal_control_key(key); control != VTERM_KEY_NONE) {
        input.kind = terminal::TerminalInputEvent::Kind::Key;
        input.key = control;
        press.suppress_text = true;
        press.emit = true;
    }
    else if (input.modifiers & (VTERM_MOD_CTRL | VTERM_MOD_ALT)) {
        press.suppress_text = true;
        if (const char character = terminal_ascii(key, terminal_sdl_modifiers_)) {
            input.kind = terminal::TerminalInputEvent::Kind::Text;
            input.text.assign(1, character);
            if (keypad_) input.text = keypad_->terminal_text(std::move(input.text));
            press.emit = true;
        }
    }
    // For ordinary text, SDL_TEXTINPUT is the sole source (including UTF-8/IME).
    press.suppressed_text = duplicate_text_candidate(key, terminal_sdl_modifiers_);
    press.escape_hold = key == SDLK_ESCAPE && !fn && input.modifiers == VTERM_MOD_NONE &&
        !(terminal_sdl_modifiers_ & (KMOD_GUI | KMOD_ALT | KMOD_SHIFT | KMOD_CTRL)) &&
        !(keypad_ && keypad_->mode_ != DesktopVirtualKeypad::Mode::Base);
    if (terminal_modal_) {
        // Choose the owner on down, before the VM callback can close help.
        press.quarantined = true;
        press.suppress_text = true;
        const bool allowed = press.escape_hold ||
            (input.kind == terminal::TerminalInputEvent::Kind::Local &&
             (input.action == terminal::LocalAction::ToggleHelp || input.action == terminal::LocalAction::Quit));
        press.emit = press.emit && allowed;
    }
    capture_terminal_text(press.suppressed_text, press.suppress_text);
    if (!press.suppress_text && !press.emit && key >= 32 && !(key & SDLK_SCANCODE_MASK))
        terminal_text_needs_keydown_ = false;
    if (press.escape_hold) terminal_escape_hold_.arm(terminal_event_time(event.key.timestamp));
    suppress_terminal_text_ = press.suppress_text;
    terminal_suppressed_text_ = press.suppressed_text;
    terminal_pressed_keys_[key] = press;
    if (press.suppress_text && keypad_) keypad_->clear_one_shot_modifiers();
    if (press.emit) {
        terminal_input_callback_(input);
    }
    render();
}

void DesktopSimulatorFrame::update_pointer(int32_t window_x, int32_t window_y, bool pressed) {
    float logical_x = 0.0F;
    float logical_y = 0.0F;
    SDL_RenderWindowToLogical(renderer_, window_x, window_y, &logical_x, &logical_y);
    pointer_x_ = std::clamp(static_cast<int32_t>(logical_x) - kScreenRect.x,
                            0,
                            view::kScreenWidth - 1);
    pointer_y_ = std::clamp(static_cast<int32_t>(logical_y) - kScreenRect.y,
                            0,
                            view::kScreenHeight - 1);
    pointer_pressed_ = pressed;
    lv_indev_read(pointer_);
}

void DesktopSimulatorFrame::emit_physical_key(int32_t key, bool pressed) {
    if (keypad_) {
        keypad_->emit_key_state(static_cast<uint32_t>(key), pressed);
    }
}

void DesktopSimulatorFrame::render() {
    if (!renderer_) {
        return;
    }

    SDL_SetRenderDrawColor(renderer_, 0x20, 0x21, 0x24, 0xff);
    SDL_RenderClear(renderer_);
    auto* shell = dark_mode_ ? dark_texture_ : light_texture_;
    if (shell) SDL_RenderCopy(renderer_, shell, nullptr, nullptr);
    if (keypad_) keypad_->render(renderer_);
    if (lvgl_texture_) SDL_RenderCopy(renderer_, lvgl_texture_, nullptr, &kScreenRect);
    SDL_RenderPresent(renderer_);
}

} // namespace app

#endif
