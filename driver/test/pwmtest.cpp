#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

extern "C" {
#include "vigil_pwm_uapi.h"
}

namespace {

constexpr const char* kDevice = "/dev/vigil_pwm";

struct Step {
    unsigned frequencyHz;
    unsigned duty;
    unsigned ms;
};

// Writes one sequence; returns 0 or the errno of the refused write().
int send(int fd, unsigned channel, bool repeat, const std::vector<Step>& steps) {
    vigil_pwm_seq seq{};
    seq.channel = static_cast<__u8>(channel);
    seq.count = static_cast<__u8>(steps.size());
    seq.repeat = repeat ? 1 : 0;
    for (std::size_t i = 0; i < steps.size() && i < VIGIL_PWM_MAX_STEPS; ++i) {
        seq.steps[i].frequency_hz = steps[i].frequencyHz;
        seq.steps[i].duty_percent = static_cast<__u8>(steps[i].duty);
        seq.steps[i].duration_ms = steps[i].ms;
    }
    if (write(fd, &seq, sizeof(seq)) != static_cast<ssize_t>(sizeof(seq))) {
        return errno;
    }
    return 0;
}

bool parseChannel(const std::string& name, unsigned& channel) {
    if (name == "speaker") {
        channel = VIGIL_PWM_CH_SPEAKER;
        return true;
    }
    if (name == "led") {
        channel = VIGIL_PWM_CH_REDLED;
        return true;
    }
    return false;
}

bool parseStep(const char* text, Step& step) {
    return std::sscanf(text, "%u:%u:%u", &step.frequencyHz, &step.duty, &step.ms) == 3;
}

void report(const char* what, int err) {
    if (err == 0) {
        std::printf("%-40s ok\n", what);
    } else {
        std::printf("%-40s refused: %s\n", what, std::strerror(err));
    }
}

void pause(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// The tones of pi/include/vigil/outputs/Tones.hpp.
void demo(int fd) {
    const unsigned spk = VIGIL_PWM_CH_SPEAKER;
    const unsigned led = VIGIL_PWM_CH_REDLED;

    report("key beep", send(fd, spk, false, {{2000, 50, 50}}));
    pause(1000);
    report("error beep", send(fd, spk, false, {{400, 50, 120}, {0, 0, 60}, {400, 50, 120}}));
    pause(1500);
    report("entry warning (3 s)", send(fd, spk, true, {{1000, 50, 200}, {0, 0, 800}}));
    pause(3000);
    report("intrusion + LED on (3 s)", send(fd, spk, true, {{1500, 50, 300}, {900, 50, 300}}));
    report("  LED on", send(fd, led, true, {{1000, 100, 1000}}));
    pause(3000);
    report("fire + LED flash (3 s)", send(fd, spk, true, {{2800, 50, 150}, {0, 0, 150}}));
    report("  LED flash", send(fd, led, true, {{1000, 100, 250}, {0, 0, 250}}));
    pause(3000);
    report("beep over fire (the tone stops)", send(fd, spk, false, {{2000, 50, 50}}));
    pause(1000);
    report("stop speaker", send(fd, spk, false, {}));
    report("stop LED", send(fd, led, false, {}));
}

// Each of these must be refused with EINVAL and leave the channel unchanged.
void bad(int fd) {
    const unsigned spk = VIGIL_PWM_CH_SPEAKER;

    report("speaker duty 80 % (expect EINVAL)", send(fd, spk, false, {{2000, 80, 100}}));
    report("frequency 10 Hz (expect EINVAL)", send(fd, spk, false, {{10, 50, 100}}));
    report("frequency 30 kHz (expect EINVAL)", send(fd, spk, false, {{30000, 50, 100}}));
    report("duration 0 ms (expect EINVAL)", send(fd, spk, false, {{2000, 50, 0}}));
    report("channel 5 (expect EINVAL)", send(fd, 5, false, {{2000, 50, 100}}));

    vigil_pwm_seq seq{};
    const int err = write(fd, &seq, sizeof(seq) - 1) < 0 ? errno : 0;
    report("short write (expect EINVAL)", err);
}

int usage() {
    std::fprintf(stderr,
                 "usage: pwmtest <speaker|led> stop\n"
                 "       pwmtest <speaker|led> <once|loop> freq:duty:ms [...] (max %d)\n"
                 "       pwmtest demo | bad\n",
                 VIGIL_PWM_MAX_STEPS);
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        return usage();
    }
    const int fd = open(kDevice, O_WRONLY);
    if (fd < 0) {
        std::perror(kDevice);
        return 1;
    }

    const std::string first = argv[1];
    int status = 0;
    unsigned channel = 0;

    if (first == "demo") {
        demo(fd);
    } else if (first == "bad") {
        bad(fd);
    } else if (parseChannel(first, channel) && argc == 3 && std::string(argv[2]) == "stop") {
        status = send(fd, channel, false, {});
        report("stop", status);
    } else if (parseChannel(first, channel) && argc >= 4 && argc - 3 <= VIGIL_PWM_MAX_STEPS) {
        const std::string mode = argv[2];
        if (mode != "once" && mode != "loop") {
            close(fd);
            return usage();
        }
        std::vector<Step> steps;
        for (int i = 3; i < argc; ++i) {
            Step step{};
            if (!parseStep(argv[i], step)) {
                close(fd);
                return usage();
            }
            steps.push_back(step);
        }
        status = send(fd, channel, mode == "loop", steps);
        report("sequence", status);
    } else {
        close(fd);
        return usage();
    }

    // Closing does not stop the channel (fail-loud release): a loop keeps playing.
    close(fd);
    return status == 0 ? 0 : 1;
}