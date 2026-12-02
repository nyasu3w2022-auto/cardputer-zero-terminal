/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#if USE_DESKTOP

#include "lvgl.h"
#include "terminal_input.h"
#include "escape_hold.h"

#include <cstdint>
#include <string>

struct SDL_Renderer;

namespace app {

class DesktopVirtualKeypad {
public:
    explicit DesktopVirtualKeypad(lv_display_t* display);
    ~DesktopVirtualKeypad();

    DesktopVirtualKeypad(const DesktopVirtualKeypad&) = delete;
    DesktopVirtualKeypad& operator=(const DesktopVirtualKeypad&) = delete;

    bool handle_pointer(int32_t x, int32_t y, bool pressed);
    void emit_key(uint32_t key);
    void emit_key_state(uint32_t key, bool pressed);
    void render(SDL_Renderer* renderer) const;
    void set_terminal_input_callback(terminal::InputCallback callback);
    void set_terminal_modal(bool modal);

private:
    friend class DesktopSimulatorFrame;

    enum class Mode : uint8_t {
        Base,
        Shift,
        Sym,
    };

    static void read_cb(lv_indev_t* indev, lv_indev_data_t* data);
    void handle_key(uint8_t key_index);
    void set_mode(Mode mode);
    void clear_one_shot_modifiers();
    VTermModifier terminal_modifiers() const;
    std::string terminal_text(std::string text) const;
    static bool make_fn_event(uint32_t key, VTermModifier modifiers,
                              terminal::TerminalInputEvent& event);
    void emit_terminal_key(uint8_t key_index);
    void poll_terminal_repeat();

    lv_indev_t* indev_{nullptr};
    lv_group_t* group_{nullptr};
    lv_group_t* previous_default_group_{nullptr};
    uint32_t pending_key_{0};
    bool pending_pressed_{false};
    bool fn_active_{false};
    bool ctrl_active_{false};
    bool alt_active_{false};
    int16_t pressed_key_{-1};
    uint32_t held_pointer_key_{0};
    Mode mode_{Mode::Base};
    terminal::InputCallback terminal_input_callback_;
    terminal::EscapeHold pointer_escape_hold_;
    terminal::TerminalInputEvent pointer_repeat_event_{};
    VTermModifier physical_modifiers_{VTERM_MOD_NONE};
    bool physical_fn_active_{false};
    uint32_t pointer_repeat_at_{0};
    bool pointer_terminal_dispatched_{false};
    bool pointer_repeat_active_{false};
    bool terminal_modal_{false};
};

} // namespace app

#endif
