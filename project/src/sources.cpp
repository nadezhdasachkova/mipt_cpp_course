#include "sources.h"

#include <fstream>
#include <print>
#include <stdexcept>
#include <utility>

#include "os.h"
#include "os_handle.h"
#include "parse.h"
namespace nano_edr {
FileSource::FileSource(std::string path) : path_(std::move(path)) {}
void FileSource::Run(IEventHandler* handler) {
    if (!handler) {
        throw std::invalid_argument("handler is null");
    }
    std::ifstream log(path_);
    if (!log) {
        throw std::runtime_error("не удалось открыть журнал: " + path_);
    }
    std::string line;
    while (std::getline(log, line)) {
        if (IsBlankOrComment(line)) {
            handler->OnSkipped();
            continue;
        }
        EventParts parts;
        if (!ParseEventParts(line, &parts)) {
            handler->OnBroken();
            continue;
        }
        try {
            Event event(std::move(parts));
            handler->HandleEvent(event);
        } catch (const std::exception&) {
            handler->OnBroken();
        }
    }
}
OsSource::OsSource(OsHandle handle) : handle_(std::move(handle)) {}
static void Trampoline(const os_event* ev, void* ctx) noexcept {
    auto* handler = static_cast<IEventHandler*>(ctx);
    try {
        EventParts parts;
        parts.ts = std::to_string(ev->ts);
        parts.type = ev->type ? ev->type : "";
        if (ev->pid != 0) {
            parts.pid = std::to_string(ev->pid);
        }
        for (std::size_t i = 0; i < ev->field_count; ++i) {
            const os_kv& kv = ev->fields[i];
            parts.fields.push_back(Field{kv.key ? kv.key : "", kv.value ? kv.value : ""});
        }
        Event event(std::move(parts));
        handler->HandleEvent(event);
    } catch (...) {
        handler->OnBroken();
    }
}
void OsSource::Run(IEventHandler* handler) {
    if (!handler) {
        throw std::invalid_argument("handler is null");
    }
    auto sub = handle_.Subscribe(Trampoline, handler);
    if (!sub) {
        throw std::runtime_error(sub.error().Message());
    }

    auto start = handle_.Start();
    if (!start) {
        throw std::runtime_error(start.error().Message());
    }

    while (true) {
        auto wait = handle_.Wait(100);
        if (!wait) {
            throw std::runtime_error(wait.error().Message());
        }
        if (*wait == WaitOutcome::kTimeout) {
            handler->OnTick();
        } else if (*wait == WaitOutcome::kFinished) {
            break;
        }
    }
}
}  // namespace nano_edr