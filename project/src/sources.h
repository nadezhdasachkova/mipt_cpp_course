#ifndef NANO_EDR_SOURCES_H
#define NANO_EDR_SOURCES_H
#include <memory>
#include <string>

#include "event_source.h"
#include "os_handle.h"

namespace nano_edr {
class FileSource : public IEventSource {
 public:
    explicit FileSource(std::string path);
    void Run(IEventHandler* handler) override;

 private:
    std::string path_;
};

class OsSource : public IEventSource {
 public:
    explicit OsSource(OsHandle handle);
    void Run(IEventHandler* handler) override;
    OsHandle* os() override { return &handle_; }
 private:
    OsHandle handle_;
};
}  // namespace nano_edr
#endif