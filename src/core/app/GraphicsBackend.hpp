#ifndef READARY_CORE_GRAPHICSBACKEND_HPP
#define READARY_CORE_GRAPHICSBACKEND_HPP

#include <QList>
#include <QSGRendererInterface>

#include <functional>

namespace readary::core {

class GraphicsBackend {
public:
  using GraphicsApi = QSGRendererInterface::GraphicsApi;
  using Probe = std::function<bool(GraphicsApi)>;

  static QList<GraphicsApi> hardwareCandidates();
  static GraphicsApi pick(const QList<GraphicsApi> &candidates, const Probe &isUsable);

  static void select();

private:
  static bool isUsable(GraphicsApi api);
};

} // namespace readary::core

#endif // READARY_CORE_GRAPHICSBACKEND_HPP
