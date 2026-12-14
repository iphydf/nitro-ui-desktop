#pragma once

#include <exception>
#include <filesystem>
#include <functional>
#include <hermes/hermes.h>
#include <jsi/jsi.h>
#include <memory>
#include <string>

struct SHUnit;
struct hermes_napi_host;
typedef struct napi_env__* napi_env;

namespace margelo::nitro::runtime {

class NitroUIDispatcher;

/**
 Linux counterpart of `nitro-ui-runtime/Sources/NitroUIRuntimeCxx/JSRuntime.cpp`. Plain C++ (no Swift Result wrapping):
 errors propagate as exceptions. Create, use and destroy it on the UI thread registered with
 `nitro::qt::registerUIThread`.

 Besides Nitro, it gives JS Node-API: `requireNodeAddon(specifier)` loads a Node-API addon (a `.node` file) into
 this runtime and returns its exports, as Node's `require` does. The specifier is the addon's path in its package, such
 as `js-toxcore-c/build/Release/toxcore.node`, and the file is that path in the app's addon directory.
 */
class JSRuntime {
public:
  /**
   `registerHybridClasses` runs once per process, like the `std::call_once` block upstream. `nodeAddonDirectory` holds
   the app's Node-API addons.
   */
  JSRuntime(const std::function<void()>& registerHybridClasses, std::filesystem::path nodeAddonDirectory);
  JSRuntime(const JSRuntime&) = delete;
  JSRuntime& operator=(const JSRuntime&) = delete;
  ~JSRuntime();

  /** Evaluates a JS source or Hermes bytecode file and returns the completion value as a string. */
  std::string runFile(const std::string& filePath, const std::string& sourceURL);

  /** Registers the release framework unit (`sh_export_nitro_framework`), evaluated before the first file. */
  void setStaticFramework(SHUnit* (*createUnit)());

  /** Whether a release framework unit registered itself (then the bundle is main.hbc). */
  static bool hasStaticFramework();

  facebook::hermes::HermesRuntime& runtime() {
    return *_runtime;
  }
  const std::shared_ptr<NitroUIDispatcher>& dispatcher() const {
    return _dispatcher;
  }

private:
  void installStaticFramework();
  void installNodeApi();

  // Node-API: the host callbacks must outlive the env, which the Hermes runtime owns and frees, so they come first
  // (members are destroyed in reverse order).
  std::unique_ptr<hermes_napi_host> _napiHost;
  std::unique_ptr<facebook::hermes::HermesRuntime> _runtime;
  std::shared_ptr<NitroUIDispatcher> _dispatcher;
  SHUnit* (*_pendingStaticFramework)() = nullptr;
  std::exception_ptr _staticFrameworkError;
  napi_env _napiEnv = nullptr;
  std::filesystem::path _nodeAddonDirectory;
};

} // namespace margelo::nitro::runtime
