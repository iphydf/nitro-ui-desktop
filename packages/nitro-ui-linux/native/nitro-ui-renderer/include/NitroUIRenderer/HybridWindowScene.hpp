#pragma once

#include <NitroUIRenderer/HybridWindowSceneStub.hpp>
#include <memory>
#include <string>
#include <vector>

namespace margelo::nitro::renderer {

class HybridWindowScene final : public HybridWindowSceneStub {
public:
  HybridWindowScene() = default;

  std::vector<std::shared_ptr<HybridWindowSpec>> getWindows() override {
    std::vector<std::shared_ptr<HybridWindowSpec>> result;
    for (auto& weak : _windows) {
      if (auto window = weak.lock()) {
        result.push_back(window);
      }
    }
    return result;
  }

  std::vector<std::string> getInitialURLs() override {
    return {};
  }

  ListenerSubscription addOnOpenURLListener(const Callback<void(const std::string&)>&) override {
    return ListenerSubscription(Callback<void()>::make([] {}));
  }

  SceneActivationState getActivationState() override {
    return SceneActivationState::FOREGROUND_ACTIVE;
  }

  ListenerSubscription addOnActivationStateChangedListener(const Callback<void(SceneActivationState)>&) override {
    return ListenerSubscription(Callback<void()>::make([] {}));
  }

  void addWindow(const std::shared_ptr<HybridWindowSpec>& window) {
    _windows.push_back(window);
  }

private:
  std::vector<std::weak_ptr<HybridWindowSpec>> _windows;
};

} // namespace margelo::nitro::renderer
