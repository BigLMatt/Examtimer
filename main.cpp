#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>

#include <atomic>
#include <ctime>
#include <chrono>
#include <thread>
#include <vector>


struct TimeParts {
    int d, h, m, s, ms;
};

struct Exam {
    std::time_t when;
};

TimeParts split_milliseconds(long long milliseconds){
    if (milliseconds < 0) milliseconds = 0;

    TimeParts t{};
    t.d    = static_cast<int>(milliseconds/ 86400000);              // 24 * 60 * 60 * 1000
    milliseconds %= 86400000;

    t.h  = static_cast<int>(milliseconds / 3600000);
    milliseconds %= 3600000;

    t.m = static_cast<int>(milliseconds / 60000);
    milliseconds %= 60000;

    t.s = static_cast<int>(milliseconds / 1000);
    milliseconds %= 1000;

    t.ms = static_cast<int>(milliseconds);
    return t;
    }

std::string format_percent(double pct) {
    std::ostringstream oss;
    if (pct == 0.0 || pct == 100.0) {
        oss << static_cast<int>(pct);
    } else {
        oss << std::setprecision(6) << pct;
        std::string s = oss.str();
        // trailing zeroes gone
        s.erase(s.find_last_not_of('0') + 1);
        // Remove .
        if (s.back() == '.') s.pop_back();
        return s;
    }
    return oss.str();
}

int main() {
    auto screen = ftxui::ScreenInteractive::TerminalOutput();
    tm start{};
    tm end{};

    // Begin date
    start.tm_year = 2026 - 1900; // Number of years since 1900
    start.tm_mon = 5-1; // Number of months since January
    start.tm_mday = 22;
    start.tm_hour = 20;
    start.tm_min = 0;
    start.tm_sec = 0;
    // Daylight Savings must be specified
    // -1 uses the computer's timezone setting
    end.tm_isdst = -1;

    // End date
    end.tm_year = 2026 - 1900;
    end.tm_mon = 6-1;
    end.tm_mday = 26;
    end.tm_hour = 11;
    end.tm_min = 30;
    end.tm_sec = 0;
    end.tm_isdst = -1;

    const std::time_t start_t {std::mktime(&start)};
    const std::time_t end_t {std::mktime(&end)};

    const auto start_tp {std::chrono::system_clock::from_time_t(start_t)};
    const auto end_tp {std::chrono::system_clock::from_time_t(end_t)};

    // For testing purposes to shift time into exam period
    std::tm fake_tm {};
    fake_tm.tm_year = 2026 - 1900;
    fake_tm.tm_mon = 0;
    fake_tm.tm_mday = 23;
    fake_tm.tm_hour = 16;
    fake_tm.tm_min = 0;
    fake_tm.tm_sec = 0;
    fake_tm.tm_isdst = -1;

    const auto fake_tp {std::chrono::system_clock::from_time_t(std::mktime(&fake_tm))};

    const auto time_offset {fake_tp - std::chrono::system_clock::now()};

    // Exam dates
    std::vector<Exam> exams {};
    const std::vector<std::string> names = {"Operations management","Religions","Visiesystemen","Sterkteleer voor de machinebouw", "Manufacturing Technologies 2", "Information Management"};
    const std::vector<ftxui::Color> exam_colors = {
        ftxui::Color::RGB(0x30, 0x30, 0xD0),
        ftxui::Color::RGB(0xB0, 0x20, 0xB0),
        ftxui::Color::RGB(0xFF, 0xED, 0x10),
        ftxui::Color::RGB(0xFF, 0x00, 0x00),
        ftxui::Color::RGB(0x00, 0xBF, 0x00),
        ftxui::Color::RGB(0xFF, 0x00, 0xB3),
    };

    for (int i {0}; i < 6; i++) {
        const int days[6] = {8,12,15,18,22,26};
        const int hours[6] = {8,8,8,8,8,8};
        const int minutes[6] = {30,30,30,30,30,30};

        std::tm result{};
        result.tm_year = 2026 - 1900;
        result.tm_mon = 6 - 1;
        result.tm_mday = days[i];
        result.tm_hour = hours[i];
        result.tm_min = minutes[i];
        result.tm_sec = 0;
        result.tm_isdst = -1;
        exams.push_back({std::mktime(&result)});
    }

    std::atomic<bool> running {true};

    std::thread ticker([&] {
        while (running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            screen.PostEvent(ftxui::Event::Custom);
        }
    });

    const auto renderer = ftxui::Renderer([&] {

#ifdef TIMESHIFT
        const auto now {std::chrono::system_clock::now() + time_offset};
#else
        const auto now {std::chrono::system_clock::now()};
#endif
        [[maybe_unused]]const auto now_ms {std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()};
        const auto total {std::chrono::duration_cast<std::chrono::milliseconds>(end_tp-start_tp).count()};
        auto passed {std::chrono::duration_cast<std::chrono::milliseconds>(now - start_tp).count()};

        if (passed < 0) passed = 0;
        if (passed > total) passed = total;

        const double percent = static_cast<double>(passed) / static_cast<double>(total);

        const auto remaining_ms {std::chrono::duration_cast<std::chrono::milliseconds>(end_tp-now).count()};
        auto [d, h, m, s, ms] = split_milliseconds(remaining_ms);

        // next exam time
        std::string currentExam{};
        ftxui::Color exam_color{};


        long long next_exam_sec {-1};
        for (int i {0}; i < names.size(); i++) {

            auto exam_tp {std::chrono::system_clock::from_time_t(exams[i].when)};
            if (exam_tp > now) {
                next_exam_sec = std::chrono::duration_cast<std::chrono::milliseconds>(exam_tp-now).count();
                currentExam = names[i];
                exam_color = exam_colors[i % exam_colors.size()];
                break;
            }
        }

        ftxui::Element next_exam_el;
        if (next_exam_sec >= 0) {
            auto t = split_milliseconds(next_exam_sec);

            next_exam_el = ftxui::vbox({
                ftxui::hbox({
                ftxui::text("Volgend examen: "),
                ftxui::text(currentExam)
                | ftxui::bold | ftxui::color(exam_color),
                }),
                ftxui::hbox({
                    ftxui::text(std::to_string(t.d) + "d "),
                    ftxui::text(std::to_string(t.h) + "h "),
                    ftxui::text(std::to_string(t.m) + "m "),
                    ftxui::text(std::to_string(t.s) + "s "),
                    ftxui::text(std::to_string(t.ms) + "ms "),
                })
            });
        } else {
            next_exam_el = ftxui::text("Alle examens zijn voorbij :)");
        }

        const double pct = percent * 100.0;

        ftxui::Element progress_text =
            ftxui::hbox({
                ftxui::text("Voortgang: "),
                ftxui::text(format_percent(pct) + "%")
                    | ftxui::bold
                    | ftxui::color(ftxui::Color::Yellow)
            });

        ftxui::Element status;

        if (now < start_tp) {
            const auto to_start_ms {std::chrono::duration_cast<std::chrono::milliseconds>(start_tp - now).count()};
            auto [sd, sh, sm, ss, sms] = split_milliseconds(to_start_ms);
            status = ftxui::hbox({
                ftxui::text("Status: nog niet gestart — start over: ") | ftxui::color(ftxui::Color::GrayLight),
                ftxui::text(
                    std::to_string(sd) + "d " +
                    std::to_string(sh) + "h " +
                    std::to_string(sm) + "m " +
                    std::to_string(ss) + "s " +
                    std::to_string(sms) + "ms")
        | ftxui::color(ftxui::Color::Cyan)
    });
        } else if (now >= end_tp) {
            status = ftxui::text("Status: afgerond")
                   | ftxui::color(ftxui::Color::Green);
        } else {
            status = ftxui::text("Status: bezig")
                   | ftxui::color(ftxui::Color::Yellow);
        }

        return ftxui::vbox({
            ftxui::text("Studie countdown") | ftxui::bold | ftxui::color(ftxui::Color::DarkGoldenrod),
            ftxui::separator(),
            ftxui::hbox({
                ftxui::text("Resterend: "),
                ftxui::text(
                    std::to_string(d) + "d " +
                    std::to_string(h) + "h " +
                    std::to_string(m) + "m " +
                    std::to_string(s) + "s " +
                    std::to_string(ms) + "ms ")
                | ftxui::color(ftxui::Color::Green)
                }),

                ftxui::separator(),

                status,

                progress_text,
                ftxui::gauge(static_cast<float>(percent)),

                ftxui::separator(),
                next_exam_el
            }) | ftxui::border;

    });

    screen.Loop(renderer);

    running = false;
    ticker.join();
}