#include <NitroModules/LinuxUIThread.hpp>
#include <NitroModules/ThreadUtils.hpp>
#include <NitroModules/detail/UIThreadDispatcher.hpp>
#include <pthread.h>
#include <string>
#include <sys/syscall.h>
#include <unistd.h>

namespace margelo::nitro {

std::string ThreadUtils::getThreadName() {
  char name[16] = {};
  if (pthread_getname_np(pthread_self(), name, sizeof(name)) == 0 && name[0] != '\0') {
    return name;
  }
  if (isUIThread()) {
    return "Main Thread";
  }
  return "Thread #" + std::to_string(syscall(SYS_gettid));
}

void ThreadUtils::setThreadName(const std::string& name) {
  // Linux keeps at most 15 bytes of a thread's name.
  pthread_setname_np(pthread_self(), name.substr(0, 15).c_str());
}

bool ThreadUtils::isUIThread() {
  return qt::onUIThread();
}

std::shared_ptr<Dispatcher> ThreadUtils::createUIThreadDispatcher() {
  return std::make_shared<detail::UIThreadDispatcher>();
}

} // namespace margelo::nitro
