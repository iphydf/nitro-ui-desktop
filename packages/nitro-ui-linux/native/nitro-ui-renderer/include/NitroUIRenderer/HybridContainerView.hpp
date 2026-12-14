#pragma once

#include <NitroUIRenderer/HybridContainerViewStub.hpp>
#include <NitroUIRenderer/QtView.hpp>

namespace margelo::nitro::renderer {

class HybridContainerView : public HybridContainerViewStub, public QtView {
public:
  HybridContainerView() : QtView(Kind::Container) {}

  const char* typeName() const override {
    return "ContainerView";
  }
};

} // namespace margelo::nitro::renderer
