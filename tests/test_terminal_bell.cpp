#include "model/terminal_model.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using terminal::TerminalModel;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"BEL counts events and advances revision without damage or output", [] {
            TerminalModel model;
            check(model.bell_count() == 0, "new model must not have a pending bell");
            model.feed("\x1b[?25l\x1b[31;44;1mCONTENT\x1b[4;7H");
            const auto before = model.revision();
            const auto cursor = model.cursor();
            const auto cell = model.cell(0,0);
            std::string output;
            model.set_output_callback([&](std::string_view bytes) { output.append(bytes); });
            model.feed("\a\a\a");
            check(model.bell_count() == 3, "every BEL in a batch must be counted");
            check(model.revision() == before+3, "a bell wakes renderers even without cell damage");
            check(model.cursor().row == cursor.row && model.cursor().col == cursor.col &&
                  !model.cursor_visible() && !model.alternate_screen(), "BEL cannot change cursor or modes");
            const auto after = model.cell(0,0);
            check(after.chars[0] == cell.chars[0] && after.width == cell.width &&
                  after.attrs.bold == cell.attrs.bold && after.fg.rgb.red == cell.fg.rgb.red &&
                  after.bg.rgb.blue == cell.bg.rgb.blue && model.cell(0,6).chars[0] == 'T',
                  "BEL cannot alter terminal content, attributes or palette");
            check(output.empty(), "received BEL has no PTY reply or audio side effect");
            const auto clean = model.revision();
            model.feed(""); model.flush_damage();
            check(model.bell_count() == 3 && model.revision() == clean, "clean flush must not manufacture bells");
            model.feed("\a");
            check(model.bell_count() == 4, "separate feed counts another event");
            model.feed("\x1b" "c");
            check(model.bell_count() == 4, "terminal reset must not replay or erase lifetime events");
            model.feed("\a");
            check(model.bell_count() == 5, "bell callback remains installed after reset");
        }},
        {"OSC title BEL terminators never ring across any receive split", [] {
            for (const std::string prefix : {std::string("\x1b]0;"),std::string("\x1b]2;")}) {
                const std::string bytes = prefix + "日本 shell\a";
                for (size_t split = 0; split <= bytes.size(); ++split) {
                    TerminalModel model;
                    model.feed(std::string_view(bytes).substr(0,split));
                    model.feed(std::string_view(bytes).substr(split));
                    check(model.title() == "日本 shell", "BEL must still terminate the title OSC");
                    check(model.bell_count() == 0, "OSC terminator is not a terminal bell");
                    model.feed("\a");
                    check(model.bell_count() == 1, "the next standalone BEL must ring");
                }
                TerminalModel bytewise;
                for (const char& byte : bytes) bytewise.feed(std::string_view(&byte,1));
                check(bytewise.title() == "日本 shell" && bytewise.bell_count() == 0,
                      "bytewise OSC including UTF-8 must not manufacture a bell");
            }
        }},
        {"OSC ST and empty title terminators remain distinct from general BEL", [] {
            TerminalModel model;
            model.feed("\a\x1b]2;ST title\x1b"); model.feed("\\\a");
            check(model.title() == "ST title" && model.bell_count() == 2,
                  "ST ends the OSC; bells on either side are counted");
            model.feed("\x1b]2;\a");
            check(model.title().empty() && model.bell_count() == 2, "empty title BEL terminator is not a bell");
            model.feed("A\aB\x1b[?1049h\a\x1b[?1049l\a");
            check(model.bell_count() == 5 && model.cell(0,0).chars[0] == 'A' &&
                  model.cell(0,1).chars[0] == 'B', "BEL works in primary and alternate screens without printing a cell");
        }}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) {
            ++failures; std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - static_cast<size_t>(failures) << "/" << tests.size() << " bell tests passed\n";
    return failures ? 1 : 0;
}
