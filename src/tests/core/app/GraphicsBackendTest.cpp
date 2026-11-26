#include "core/app/GraphicsBackend.hpp"

#include <QTest>

using readary::core::GraphicsBackend;
using GraphicsApi = GraphicsBackend::GraphicsApi;

class GraphicsBackendTest : public QObject {
  Q_OBJECT

private slots:
  void hardwareCandidates_areAllHardwareBackends();
  void pick_prefersTheFirstUsableCandidate();
  void pick_skipsAnUnusableCandidate();
  void pick_stopsProbingAfterTheFirstHit();
  void pick_fallsBackToSoftwareWhenNothingIsUsable();
  void pick_fallsBackToSoftwareWithoutCandidates();
};

void GraphicsBackendTest::hardwareCandidates_areAllHardwareBackends() {
  const QList<GraphicsApi> candidates = GraphicsBackend::hardwareCandidates();

  QVERIFY(!candidates.isEmpty());
  QVERIFY(!candidates.contains(GraphicsApi::Software));
}

void GraphicsBackendTest::pick_prefersTheFirstUsableCandidate() {
  const GraphicsApi api =
      GraphicsBackend::pick({GraphicsApi::Direct3D11, GraphicsApi::OpenGL}, [](GraphicsApi) { return true; });

  QCOMPARE(api, GraphicsApi::Direct3D11);
}

void GraphicsBackendTest::pick_skipsAnUnusableCandidate() {
  const GraphicsApi api = GraphicsBackend::pick({GraphicsApi::Direct3D11, GraphicsApi::OpenGL},
                                                [](GraphicsApi api) { return api == GraphicsApi::OpenGL; });

  QCOMPARE(api, GraphicsApi::OpenGL);
}

void GraphicsBackendTest::pick_stopsProbingAfterTheFirstHit() {
  QList<GraphicsApi> probed;

  GraphicsBackend::pick({GraphicsApi::Direct3D11, GraphicsApi::OpenGL}, [&probed](GraphicsApi api) {
    probed.append(api);
    return true;
  });

  QCOMPARE(probed, QList<GraphicsApi>{GraphicsApi::Direct3D11});
}

void GraphicsBackendTest::pick_fallsBackToSoftwareWhenNothingIsUsable() {
  const GraphicsApi api =
      GraphicsBackend::pick({GraphicsApi::Direct3D11, GraphicsApi::OpenGL}, [](GraphicsApi) { return false; });

  QCOMPARE(api, GraphicsApi::Software);
}

void GraphicsBackendTest::pick_fallsBackToSoftwareWithoutCandidates() {
  const GraphicsApi api = GraphicsBackend::pick({}, [](GraphicsApi) { return true; });

  QCOMPARE(api, GraphicsApi::Software);
}

QTEST_GUILESS_MAIN(GraphicsBackendTest)
#include "GraphicsBackendTest.moc"
