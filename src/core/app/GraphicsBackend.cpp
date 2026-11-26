#include "core/app/GraphicsBackend.hpp"

#include <QLoggingCategory>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QQuickWindow>

#ifdef Q_OS_WIN
#include <d3d11.h>
#endif

#include <array>

namespace {
Q_LOGGING_CATEGORY(lcGraphics, "readary.core.graphics")

using GraphicsApi = readary::core::GraphicsBackend::GraphicsApi;

#ifdef Q_OS_WIN
bool canCreateD3D11Device() {
  constexpr std::array featureLevels{D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
  ID3D11Device *device = nullptr;
  const HRESULT result =
      D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, featureLevels.data(),
                        static_cast<UINT>(featureLevels.size()), D3D11_SDK_VERSION, &device, nullptr, nullptr);
  if (device != nullptr) {
    device->Release();
  }
  return SUCCEEDED(result);
}
#endif

bool canCreateOpenGlContext() {
  QOpenGLContext context;
  if (!context.create()) {
    return false;
  }
  QOffscreenSurface surface;
  surface.setFormat(context.format());
  surface.create();
  if (!surface.isValid()) {
    return false;
  }
  const bool current = context.makeCurrent(&surface);
  context.doneCurrent();
  return current;
}

} // namespace

namespace readary::core {

QList<GraphicsBackend::GraphicsApi> GraphicsBackend::hardwareCandidates() {
#ifdef Q_OS_WIN
  return {GraphicsApi::Direct3D11, GraphicsApi::OpenGL};
#else
  return {GraphicsApi::OpenGL};
#endif
}

GraphicsBackend::GraphicsApi GraphicsBackend::pick(const QList<GraphicsApi> &candidates, const Probe &isUsable) {
  for (const GraphicsApi api : candidates) {
    if (isUsable(api)) {
      return api;
    }
  }
  return GraphicsApi::Software;
}

void GraphicsBackend::select() {
  if (qEnvironmentVariableIsSet("QSG_RHI_BACKEND") || qEnvironmentVariableIsSet("QT_QUICK_BACKEND")) {
    qCInfo(lcGraphics) << "Graphics backend forced by the environment, skipping the probe";
    return;
  }
  const GraphicsApi api = pick(hardwareCandidates(), &GraphicsBackend::isUsable);
  if (api == GraphicsApi::Software) {
    qCWarning(lcGraphics) << "No hardware graphics backend available, falling back to software rendering";
  } else {
    qCInfo(lcGraphics) << "Using hardware-accelerated graphics backend" << api;
  }
  QQuickWindow::setGraphicsApi(api);
}

bool GraphicsBackend::isUsable(GraphicsApi api) {
  switch (api) {
#ifdef Q_OS_WIN
  case GraphicsApi::Direct3D11:
    return canCreateD3D11Device();
#endif
  case GraphicsApi::OpenGL:
    return canCreateOpenGlContext();
  default:
    return false;
  }
}

} // namespace readary::core
