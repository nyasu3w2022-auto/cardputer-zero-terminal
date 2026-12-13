#include "model/terminal_model.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using terminal::TerminalModel;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
void cursor(const TerminalModel& model, int row, int col) {
    const auto pos = model.cursor();
    check(pos.row == row && pos.col == col,
        "cursor expected " + std::to_string(row + 1) + ";" + std::to_string(col + 1) +
        " got " + std::to_string(pos.row + 1) + ";" + std::to_string(pos.col + 1));
}
void text(const TerminalModel& model, int row, int col, std::string_view expected) {
    for (const unsigned char ch : expected)
        check(model.cell(row, col++).chars[0] == ch, "unexpected visible buffer content");
}
void blank(const TerminalModel& model) {
    for (int row = 0; row < TerminalModel::kRows; ++row)
        for (int col = 0; col < TerminalModel::kCols; ++col) {
            const auto cell = model.cell(row, col);
            check(cell.chars[0] == 0 && !cell.attrs.reverse, "RIS must clear primary and global reverse");
        }
}

// The same finite stream is tested whole, at every two-chunk boundary, and
// bytewise. No model-side escape rewriting and no oversized parser probes.
void all_feeds(const std::string& bytes,
        const std::function<void(TerminalModel&, const std::string&)>& verify) {
    for (size_t split = 0; split <= bytes.size(); ++split) {
        std::string output;
        TerminalModel model;
        model.set_output_callback([&](std::string_view part) { output.append(part); });
        model.feed(std::string_view(bytes).substr(0, split));
        model.feed(std::string_view(bytes).substr(split));
        try { verify(model, output); }
        catch (const std::exception& error) {
            throw std::runtime_error("split " + std::to_string(split) + ": " + error.what());
        }
    }
    std::string output;
    TerminalModel model;
    model.set_output_callback([&](std::string_view part) { output.append(part); });
    for (const char& byte : bytes) model.feed(std::string_view(&byte, 1));
    try { verify(model, output); }
    catch (const std::exception& error) {
        throw std::runtime_error(std::string("bytewise: ") + error.what());
    }
}
void feed(TerminalModel& model, const std::string& bytes, bool bytewise) {
    if (bytewise) for (const char& byte : bytes) model.feed(std::string_view(&byte, 1));
    else model.feed(bytes);
}
} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"CSI s/u saves without homing and restores cursor and CPR", [] {
            all_feeds("\x1b[5;11H\x1b[s\x1b[6n\x1b[8;21H\x1b[u\x1b[6n",
                [](TerminalModel& model, const std::string& output) {
                    cursor(model, 4, 10);
                    check(output == "\x1b[5;11R\x1b[5;11R", "save must not move cursor; restore must affect CPR");
                });
        }},
        {"cp0-ime repeated overlay drawing and clearing keeps anchor column 3", [] {
            // Synthetic cp0-ime write_at: save, absolute overlay, temporary
            // no-wrap, body, re-enable wrap, restore. The child anchor is > .
            std::string bytes = "> ";
            std::string replies;
            int previous_width = 0;
            for (const std::string body : {"[あ]", "[あい]", "[あいう]", "[あ]"}) {
                if (previous_width) {
                    bytes += "\x1b[s\x1b[1;3H\x1b[?7l" + std::string(previous_width, ' ') +
                        "\x1b[?7h\x1b[u\x1b[6n";
                    replies += "\x1b[1;3R";
                }
                bytes += "\x1b[6n\x1b[s\x1b[1;3H\x1b[?7l" + body +
                    "\x1b[?7h\x1b[u\x1b[6n";
                replies += "\x1b[1;3R\x1b[1;3R";
                previous_width = 2 + static_cast<int>((body.size() - 2) / 3) * 2;
            }
            all_feeds(bytes, [replies](TerminalModel& model, const std::string& output) {
                cursor(model, 0, 2);
                check(output == replies, "every overlay/clear CPR must keep the original 1;3 anchor");
                text(model, 0, 0, "> [");
                check(model.cell(0, 3).chars[0] == 0x3042 && model.cell(0, 3).width == 2 &&
                      model.cell(0, 4).chars[0] == UINT32_MAX && model.cell(0, 5).chars[0] == ']',
                    "overlay Japanese glyph and closing bracket remain at fixed anchor");
                check(model.cell(0, 6).chars[0] == ' ' && model.cell(0, 9).chars[0] == ' ',
                    "shorter overlay clears the previous longer body");
            });
        }},
        {"DECLRMM preserves DECSLRM homing and does not overwrite saved slot", [] {
            all_feeds("\x1b[9;11H\x1b" "7\x1b[?69h\x1b[3;20s\x1b[6n"
                      "\x1b[u\x1b[6n\x1b[?6h\x1b[HL\x1b[1;99HR",
                [](TerminalModel& model, const std::string& output) {
                    check(output == "\x1b[1;1R\x1b[9;11R", "DECSLRM homes but does not save cursor");
                    check(model.cell(0, 2).chars[0] == 'L' && model.cell(0, 19).chars[0] == 'R',
                        "left/right margins still constrain origin addressing");
                    cursor(model, 0, 20); // Existing printing/margin behavior is not changed here.
                });
        }},
        {"bare CSI s with DECLRMM enabled resets margins rather than saving", [] {
            all_feeds("\x1b[?69h\x1b[3;20s\x1b[?6h\x1b[4;5H\x1b[s\x1b[6n"
                      "L\x1b[1;99HR",
                [](TerminalModel& model, const std::string& output) {
                    check(output == "\x1b[1;1R", "default DECSLRM homes to the origin");
                    check(model.cell(0, 0).chars[0] == 'L' && model.cell(0, 79).chars[0] == 'R',
                        "default DECSLRM restores full-width margins");
                });
        }},
        {"CSI save/restore defaults and parameterized forms do not steal margins", [] {
            all_feeds("\x1b[?69h\x1b[3;20s\x1b[?69l\x1b[7;9H\x1b[0s"
                      "\x1b[5;30s\x1b[6n\x1b[8;10H\x1b[2u\x1b[6n"
                      "\x1b[0u\x1b[6n\x1b[?69h\x1b[?6h\x1b[HL",
                [](TerminalModel& model, const std::string& output) {
                    check(output == "\x1b[7;9R\x1b[8;10R\x1b[7;9R", "only default/zero SCO parameters are accepted");
                    check(model.cell(0, 2).chars[0] == 'L', "CSI s while DECLRMM is off cannot rewrite latent margins");
                });
        }},
        {"CSI and DEC aliases share the existing save slot including rendition", [] {
            all_feeds("\x1b[3;4H\x1b[1;4m\x1b(0\x1b[s\x1b[0m\x1b(B"
                      "\x1b[8;9H\x1b" "8q\x1b" "7\x1b[0m\x1b(B"
                      "\x1b[10;11H\x1b[uq",
                [](TerminalModel& model, const std::string&) {
                    cursor(model, 2, 5);
                    for (int col = 3; col <= 4; ++col) {
                        const auto cell = model.cell(2, col);
                        check(cell.chars[0] == 0x2500 && cell.attrs.bold && cell.attrs.underline,
                            "CSI and ESC aliases restore the same DEC rendition and charset");
                    }
                });
        }},
        {"ESC 7/8 restores G0 G1 designation and SI selection", [] {
            all_feeds("\x1b(0\x1b)A\x0f\x1b" "7\x1b(B\x1b)B\x0e"
                      "\x1b" "8q\x0e#\x0fq",
                [](TerminalModel& model, const std::string&) {
                    cursor(model, 0, 3);
                    check(model.cell(0, 0).chars[0] == 0x2500 &&
                          model.cell(0, 1).chars[0] == 0x00a3 &&
                          model.cell(0, 2).chars[0] == 0x2500,
                        "G0 DEC graphics, G1 UK and GL=G0 must all be restored");
                });
        }},
        {"ESC 7/8 restores G1 selection and G2 G3 designations", [] {
            all_feeds("\x1b(A\x1b)0\x1b*0\x1b+A\x0e\x1b" "7"
                      "\x1b(B\x1b)B\x1b*B\x1b+B\x0f\x1b" "8q\x0f#"
                      "\x1bnq\x1bo#",
                [](TerminalModel& model, const std::string&) {
                    cursor(model, 0, 4);
                    check(model.cell(0, 0).chars[0] == 0x2500 && model.cell(0, 1).chars[0] == 0x00a3 &&
                          model.cell(0, 2).chars[0] == 0x2500 && model.cell(0, 3).chars[0] == 0x00a3,
                        "all four designated sets and saved SO selection must survive restore");
                });
        }},
        {"ESC save does not extend the existing origin or autowrap save scope", [] {
            all_feeds("\x1b[5;20r\x1b[?6h\x1b[?7h\x1b[2;3H\x1b" "7"
                      "\x1b[?6l\x1b[?7l\x1b" "8\x1b[6n\x1b[?6$p\x1b[?7$p"
                      "\x1b[3;80HAB",
                [](TerminalModel& model, const std::string& output) {
                    check(output == "\x1b[6;3R\x1b[?6;2$y\x1b[?7;2$y",
                        "origin/autowrap remain live modes, not newly added DEC saved fields");
                    check(model.cell(2, 79).chars[0] == 'B' && model.cell(3, 0).chars[0] == 0,
                        "live no-wrap mode is unchanged by ESC restore");
                    cursor(model, 2, 79);
                });
        }},
        {"fresh and RIS-reset saved state has safe default charset pen and cursor", [] {
            all_feeds("\x1b" "8q\x1b[?25l\x1b[1;4;7m\x1b(0\x1b)0\x0e"
                      "\x1b[5;20r\x1b[?6h\x1b[?7l\x1b[2;3H\x1b[s"
                      "\x1b" "c\x1b" "8q\x1b[8;9H\x1b[u#\x1b[6n",
                [](TerminalModel& model, const std::string& output) {
                    cursor(model, 0, 1);
                    check(model.cursor_visible(), "RIS resets saved cursor visibility");
                    const auto cell = model.cell(0, 0);
                    check(cell.chars[0] == '#' && !cell.attrs.bold && !cell.attrs.underline && !cell.attrs.reverse,
                        "RIS clears the shared saved state rather than resurrecting graphics or old rendition");
                    check(output == "\x1b[1;2R", "RIS resets saved position and origin");
                });
        }},
        {"normal and DECOM CPR use the same coordinate system as CUP", [] {
            all_feeds("\x1b[5;20r\x1b[7;9H\x1b[6n\x1b[?6h\x1b[2;3H"
                      "\x1b[6n\x1b[?6n\x1b[99;99H\x1b[6n\x1b[?6l"
                      "\x1b[7;9H\x1b[6n\x1b[5n",
                [](TerminalModel& model, const std::string& output) {
                    check(output == "\x1b[7;9R\x1b[2;3R\x1b[?2;3R\x1b[16;80R\x1b[7;9R\x1b[0n",
                        "CPR rows must be relative only while DECOM is on; ordinary replies stay unchanged");
                    cursor(model, 6, 8);
                });
        }},
        {"CPR also respects horizontal origin when DECLRMM is active", [] {
            all_feeds("\x1b[5;20r\x1b[?69h\x1b[3;20s\x1b[?6h\x1b[2;3H\x1b[6n",
                [](TerminalModel& model, const std::string& output) {
                    cursor(model, 5, 4);
                    check(output == "\x1b[2;3R", "CPR column is relative to the active left margin in origin mode");
                });
        }},
        {"RIS reverse and alternate mode queries match visible primary buffer", [] {
            for (const bool bytewise : {false, true}) {
                TerminalModel model;
                std::string output;
                model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
                for (int repeat = 0; repeat < 3; ++repeat) {
                    feed(model, "MAIN\x1b[?5h\x1b[?1049h\x1b[HALT", bytewise);
                    check(model.alternate_screen() && model.cell(0, 0).attrs.reverse,
                        "alternate and global reverse are enabled before RIS");
                    feed(model, "\x1b" "c", bytewise);
                    check(!model.alternate_screen() && model.cursor_visible(), "RIS publishes primary-screen mode");
                    cursor(model, 0, 0);
                    blank(model);
                    output.clear();
                    feed(model, "\x1b[?5$p\x1b[?1047$p\x1b[?6$p\x1b[?7$p\x1b[6n", bytewise);
                    check(output == "\x1b[?5;2$y\x1b[?1047;2$y\x1b[?6;2$y\x1b[?7;1$y\x1b[1;1R",
                        "libvterm mode bits agree with reset model flag and screen buffer");
                    feed(model, "NEW\x1b[4;5H\x1b[?1049h", bytewise);
                    check(model.alternate_screen(), "alternate can be enabled again after RIS");
                    blank(model);
                    feed(model, "\x1b[HSECOND\x1b[?1049l", bytewise);
                    check(!model.alternate_screen(), "alternate exits to primary after RIS");
                    text(model, 0, 0, "NEW");
                    check(model.cell(0, 3).chars[0] == 0, "pre-RIS primary content cannot reappear");
                    cursor(model, 3, 4);
                    feed(model, "\x1b" "c\x1b" "c", bytewise);
                    blank(model);
                    cursor(model, 0, 0);
                }
            }
        }},
        {"combined charset origin CPR alternate RIS sequence is chunk independent", [] {
            const std::string cycle = "PRIMARY\x1b[5;20r\x1b[?6h\x1b[2;3H\x1b(0\x1b[s"
                "\x1b(B\x1b[?6l\x1b[uq\x1b[6n\x1b[?1047h\x1b[?5hALT"
                "\x1b" "c\x1b[u\x1b" "8\x1b[6n\x1b[?1047h\x1b[HSECOND"
                "\x1b[?1047lNEW\x1b" "c\x1b" "c";
            all_feeds(cycle + cycle, [](TerminalModel& model, const std::string& output) {
                check(output == "\x1b[6;4R\x1b[1;1R\x1b[6;4R\x1b[1;1R",
                    "combined charset, live origin, alternate and repeated RIS replies");
                check(!model.alternate_screen(), "combined sequence ends on primary");
                blank(model);
                cursor(model, 0, 0);
            });
        }},
        {"previous combining-kana and REP local fixes remain chunk independent", [] {
            all_feeds("か\u3099は\u309aX\x1b[12;65H-\x1b[14b-",
                [](TerminalModel& model, const std::string&) {
                    const auto voiced = model.cell(0, 0), semi = model.cell(0, 2);
                    check(voiced.chars[0] == 0x304b && voiced.chars[1] == 0x3099 && voiced.width == 2 &&
                          semi.chars[0] == 0x306f && semi.chars[1] == 0x309a && semi.width == 2 &&
                          model.cell(0, 4).chars[0] == 'X', "combining kana retains its existing cell widths");
                    for (int col = 64; col < 80; ++col)
                        check(model.cell(11, col).chars[0] == '-', "existing REP right-edge fix remains intact");
                    check(model.cell(12, 0).chars[0] == 0, "REP must not wrap the final corner early");
                    cursor(model, 11, 79);
                });
        }}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - static_cast<size_t>(failures) << "/" << tests.size()
              << " VT100 compatibility tests passed\n";
    return failures ? 1 : 0;
}
