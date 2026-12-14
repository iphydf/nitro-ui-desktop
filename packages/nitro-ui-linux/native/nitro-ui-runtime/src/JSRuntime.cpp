#include "MappedFileBuffer.hpp"
#include <NitroUIRuntimeLinux/NitroUIDispatcher.hpp>
#include <NitroModules/InstallNitro.hpp>
#include <NitroModules/LinuxUIThread.hpp>
#include <NitroUIErrors/UncaughtErrorReporter.hpp>
#include <NitroUILayout/InstallHermesBindings.hpp>
#include <NitroUIRuntimeLinux/JSRuntime.hpp>
#include <algorithm>
#include <hermes_napi.h>
#include <mutex>

// Release builds compile the framework unit (shermes -emit-c) into the app. Its generated constructor
// (`__attribute__((constructor))`) registers the unit here.
static SHUnit* (*registeredStaticFramework)() = nullptr;
extern "C" void NitroUIRegisterStaticFramework(SHUnit* (*createUnit)(void)) {
  registeredStaticFramework = createUnit;
}

namespace margelo::nitro::runtime {

namespace jsi = facebook::jsi;

static std::unique_ptr<facebook::hermes::HermesRuntime> createHermesRuntime() {
  // Same as upstream, minus `withIntl(true)`: Intl is compiled out (HERMES_ENABLE_INTL=OFF).
  auto config = ::hermes::vm::RuntimeConfig::Builder()
                    .withES6BlockScoping(true)
                    .withES6Proxy(true)
                    .withEnableGenerator(true)
                    .withEnableAsyncGenerators(true)
                    .withMicrotaskQueue(true)
                    .build();
  return facebook::hermes::makeHermesRuntime(config);
}

/**
 As upstream's JSErrorText.hpp: an error's stack already starts with its name and message, so it is the whole text. A
 thrown value that isn't an error has no stack.
 */
static jsi::JSError withStackAsText(jsi::Runtime& runtime, const jsi::JSError& error) {
  const jsi::Value& value = error.value();
  std::string text = error.getMessage();
  if (value.isObject()) {
    jsi::Value stack = value.getObject(runtime).getProperty(runtime, "stack");
    if (stack.isString()) text = stack.getString(runtime).utf8(runtime);
  }
  return jsi::JSError(text, runtime, jsi::Value(runtime, value));
}

JSRuntime::JSRuntime(const std::function<void()>& registerHybridClasses, std::filesystem::path nodeAddonDirectory)
    : _runtime(createHermesRuntime()), _dispatcher(std::make_shared<NitroUIDispatcher>(*_runtime)),
      _pendingStaticFramework(registeredStaticFramework), _nodeAddonDirectory(std::move(nodeAddonDirectory)) {
  try {
    _dispatcher->withJSEntry(*_runtime, [&] {
      nitro::layout::installHermesBindings(*_runtime);
      nitro::install(*_runtime, _dispatcher);
      nitroui::UncaughtErrorReporter::install(*_runtime);
      installNodeApi();
    });
    static std::once_flag registrationFlag;
    std::call_once(registrationFlag, registerHybridClasses);
  } catch (...) {
    _dispatcher->invalidate();
    throw;
  }
}

JSRuntime::~JSRuntime() {
  if (_dispatcher != nullptr) {
    _dispatcher->invalidate();
  }
}

bool JSRuntime::hasStaticFramework() {
  return registeredStaticFramework != nullptr;
}

void JSRuntime::setStaticFramework(SHUnit* (*createUnit)()) {
  _pendingStaticFramework = createUnit;
}

void JSRuntime::installStaticFramework() {
  if (_pendingStaticFramework == nullptr) {
    return;
  }
  if (_staticFrameworkError != nullptr) {
    std::rethrow_exception(_staticFrameworkError);
  }
  try {
    _runtime->evaluateSHUnit(_pendingStaticFramework);
    _pendingStaticFramework = nullptr;
  } catch (...) {
    // A unit can leave partially initialized modules behind if its top-level code throws.
    _staticFrameworkError = std::current_exception();
    throw;
  }
}

std::string JSRuntime::runFile(const std::string& filePath, const std::string& sourceURL) {
  auto buffer = std::make_shared<MappedFileBuffer>(filePath);
  return _dispatcher->withJSEntry(*_runtime, [&] {
    try {
      installStaticFramework();
      jsi::Value result = _runtime->evaluateJavaScript(buffer, sourceURL);
      return result.toString(*_runtime).utf8(*_runtime);
    } catch (const jsi::JSError& error) {
      throw withStackAsText(*_runtime, error);
    }
  });
}

namespace {

  /** Where an addon's thread-safe functions post their calls: the UI thread, where JS runs. */
  void postTask(void*, void* data, void (*callback)(void*)) {
    qt::enqueueOnUIThread([data, callback] { callback(data); });
  }

  /** Throw the pending Node-API exception. Without one, throw an error about `what`. */
  [[noreturn]] void throwNapiError(napi_env env, const std::string& what) {
    const napi_extended_error_info* info = nullptr;
    napi_get_last_error_info(env, &info);
    throw std::runtime_error(what + ": " + (info != nullptr && info->error_message != nullptr ? info->error_message : "Node-API call failed"));
  }

} // namespace

void JSRuntime::installNodeApi() {
  _napiHost = std::make_unique<hermes_napi_host>();
  _napiHost->post_task = postTask;
  auto* hermes = jsi::castInterface<facebook::hermes::IHermes>(_runtime.get());
  _napiEnv = hermes_napi_create_env(hermes->getVMRuntimeUnsafe(), _napiHost.get());
  napi_env env = _napiEnv;

  // Cache the exports by specifier. A second require of the same addon returns the same object, like in Node.
  constexpr const char* cacheName = "__nitroNodeAddons";
  _runtime->global().setProperty(*_runtime, cacheName, jsi::Object(*_runtime));
  auto require = jsi::Function::createFromHostFunction(
      *_runtime, jsi::PropNameID::forAscii(*_runtime, "requireNodeAddon"), 1,
      [env, directory = _nodeAddonDirectory, cacheName](jsi::Runtime& runtime, const jsi::Value&, const jsi::Value* arguments,
                                                      size_t count) -> jsi::Value {
        if (count != 1 || !arguments[0].isString()) {
          throw jsi::JSError(runtime, "requireNodeAddon(specifier) takes an addon's path in its package");
        }
        const std::string specifier = arguments[0].asString(runtime).utf8(runtime);
        const std::filesystem::path relative(specifier);
        const bool inside = !relative.empty() && relative.is_relative() &&
                            std::none_of(relative.begin(), relative.end(), [](const auto& part) { return part == ".." || part == "."; });
        if (!inside || relative.extension() != ".node") {
          throw jsi::JSError(runtime, "requireNodeAddon: \"" + specifier + "\" is not a .node file's path in a package");
        }
        jsi::Object cache = runtime.global().getPropertyAsObject(runtime, cacheName);
        const auto key = jsi::PropNameID::forUtf8(runtime, specifier);
        jsi::Value cached = cache.getProperty(runtime, key);
        if (!cached.isUndefined()) {
          return cached;
        }
        const std::string path = (directory / relative).string();
        // The exports are a Node-API value: hand them to JSI through the cache, the one place both see.
        napi_handle_scope scope;
        napi_open_handle_scope(env, &scope);
        napi_value exports;
        napi_value global;
        napi_value napiCache;
        if (hermes_napi_load_module(env, path.c_str(), &exports) != napi_ok || napi_get_global(env, &global) != napi_ok ||
            napi_get_named_property(env, global, cacheName, &napiCache) != napi_ok ||
            napi_set_named_property(env, napiCache, specifier.c_str(), exports) != napi_ok) {
          napi_close_handle_scope(env, scope);
          throwNapiError(env, "Cannot load the Node-API addon " + path);
        }
        napi_close_handle_scope(env, scope);
        return cache.getProperty(runtime, key);
      });
  _runtime->global().setProperty(*_runtime, "requireNodeAddon", require);
}

} // namespace margelo::nitro::runtime
