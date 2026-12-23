// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include <QtTest/QtTest>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTextStream>
#include <QGuiApplication>
#include <QProgressBar>
#include <QSet>
#include <QVector>
#include <QVector3D>
#include <cmath>
#include <cstring>

#include "sensors/camera_presets.h"

#include "input/gamepad.h"
#include "input/gamepad_evdev.h"
#include "traffic/player_slots.h"
#include "vehicle/mount/sensor_mount_key.h"
#include "core/studio_app_context.h"
#include "utils/resource_fit.h"
#include "codegen/codegen.h"
#include "codegen/template_engine.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "setup/prereq_probe.h"
#include "sensors/bandwidth_shares.h"
#include <QFileInfo>
#include <QStandardPaths>
#include "setup/carla_branches.h"
#include "setup/patch_apply.h"
#include "utils/carla_app_bundle.h"
#include "vehicle/import/bp_autopicker.h"
#include "vehicle/import/mesh_aabb.h"
#include "vehicle/import/mesh_analysis.h"
#include "vehicle/import/import_mode.h"
#include "vehicle/import/kit_bundler.h"
#include "vehicle/import/merged_spec_builder.h"
#include "vehicle/import/mesh_geometry.h"
#include "vehicle/import/name_sanitizer.h"
#include "vehicle/import/obj_sanitizer.h"
#include "vehicle/import/vehicle_spec.h"
#include "setup/build_progress.h"
#include "setup/setup_wizard_dialog.h"
#include "utils/system_stats.h"
#include "utils/carla_version.h"
#include "testplans/adas_scenarios.h"
#include "testplans/test_plans.h"

namespace {

using namespace carla_studio::input;

bool nearTo(double a, double b, double tol = 0.01) { return std::abs(a - b) <= tol; }

EvdevCaps makeCaps(std::initializer_list<int> keys, std::initializer_list<int> axes, AxisRange stickRange,
                   AxisRange triggerRange, std::initializer_list<int> triggerAxes = {2, 5}) {
  EvdevCaps caps;
  for (int k : keys) caps.keys.set(static_cast<size_t>(k));
  for (int a : axes) {
    caps.abs.set(static_cast<size_t>(a));
    caps.range[static_cast<size_t>(a)] = stickRange;
  }
  for (int a : triggerAxes) {
    if (caps.abs.test(static_cast<size_t>(a))) caps.range[static_cast<size_t>(a)] = triggerRange;
  }
  for (int hat : {0x10, 0x11}) {
    if (caps.abs.test(static_cast<size_t>(hat))) caps.range[static_cast<size_t>(hat)] = {-1, 1};
  }
  return caps;
}

const std::initializer_list<int> kPadKeys = {0x130, 0x131, 0x133, 0x134, 0x136, 0x137, 0x13a,
                                              0x13b, 0x13c, 0x13d, 0x13e};

RawEvdevEvent ev(int type, int code, int value) {
  RawEvdevEvent e;
  e.type = static_cast<std::uint16_t>(type);
  e.code = static_cast<std::uint16_t>(code);
  e.value = value;
  return e;
}

RawEvdevEvent syn() { return ev(0, 0, 0); }

int feedAll(EvdevDecoder &d, std::initializer_list<RawEvdevEvent> events) {
  int commits = 0;
  for (const RawEvdevEvent &e : events) {
    if (d.feed(e)) ++commits;
  }
  return commits;
}

EvdevDecoder makeDecoder(std::uint16_t vid, std::uint16_t pid, const EvdevCaps &caps,
                         const QVector<ProfileOverride> &overrides = {}) {
  return EvdevDecoder(resolveProfile(vid, pid, caps, overrides), caps.range);
}

class FakeBackend final : public GamepadBackend {
public:
  QString name() const override { return QStringLiteral("fake"); }
  std::vector<GamepadSample> poll() override { return samples; }
  std::vector<GamepadSample> samples;
};

}  // namespace

class CarlaStudioAppTest : public QObject {
  Q_OBJECT

private:
  QString sourcePath;

  QString readSource() const {
    QFile file(sourcePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
      return QString();
    }
    QTextStream in(&file);
    return in.readAll();
  }

private slots:
  void initTestCase() {
#ifdef CARLA_STUDIO_SOURCE_PATH
    sourcePath = QStringLiteral(CARLA_STUDIO_SOURCE_PATH);
#else
  sourcePath = QStringLiteral("../../CarlaStudio/src/app/carla_studio.cpp");
#endif

    if (!QFile::exists(sourcePath)) {
      QSKIP("app carla_studio.cpp not found; set CARLA_STUDIO_SOURCE_PATH or run tests from Apps/CarlaStudio.", SkipSingle);
    }
  }

  void startup_status_states_present() {
    const QString source = readSource();
    QVERIFY2(!source.isEmpty(), "Unable to read app carla_studio.cpp");

    QVERIFY2(source.contains("setSimulationStatus(\"Idle\")"), "Missing Idle status state");
    QVERIFY2(source.contains("setSimulationStatus(\"Running\")"), "Missing Running status state");
    QVERIFY2(source.contains("setSimulationStatus(\"Stopped\")"), "Missing Stopped status state");
    QVERIFY2(source.contains("setSimulationStatus(\"Initializing\")"), "Missing Initializing status state");
  }

  void stop_timeout_force_exit_present() {
    const QString source = readSource();
    QVERIFY2(!source.isEmpty(), "Unable to read app carla_studio.cpp");

    QVERIFY2(source.contains("forceStopTimer->start(60000)"), "Missing 60-second force-stop timeout");
  }

  void live_process_table_ui_present() {
    const QString source = readSource();
    QVERIFY2(!source.isEmpty(), "Unable to read app carla_studio.cpp");

    QVERIFY2(source.contains("carla_process_table"), "Missing live process table widget");
    QVERIFY2(source.contains("\"PID\" << \"Name\" << \"CPU\" << \"MEM\" << \"GPU\" << \"NET\""),
             "Live process table header columns changed");
    QVERIFY2(source.contains("trackedCarlaPids"), "Missing tracked PID store");
    QVERIFY2(source.contains("echo $!"), "START path does not capture child PID");
  }

  void sensor_assembly_rotation_range_present() {
    const QString source = readSource();
    QVERIFY2(!source.isEmpty(), "Unable to read app carla_studio.cpp");

    // The three rotation spin boxes of the sensor assembly dialog (rxSpin / rySpin / rz).
    QVERIFY2(source.contains("rxSpin->setRange(0.0, 359.0)"), "rx range is not 0..359");
    QVERIFY2(source.contains("rySpin->setRange(0.0, 359.0)"), "ry range is not 0..359");
    QVERIFY2(source.contains("rz->setRange(0.0, 359.0)"), "rz range is not 0..359");
  }

  void resource_fit_run_cmd_timeout_returns_empty() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString scriptPath = dir.path() + "/sleeper.sh";
    {
      QFile f(scriptPath);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream(&f) << "#!/bin/sh\nsleep 5\n";
    }
    QFile::setPermissions(scriptPath,
        QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
        QFile::ReadUser  | QFile::WriteUser  | QFile::ExeUser);

    QElapsedTimer t;
    t.start();
    const QString out = carla_studio::utils::detail::run_cmd(
        "/bin/sh", QStringList() << scriptPath, 200);
    const qint64 elapsed = t.elapsed();
    QVERIFY2(out.isEmpty(), "run_cmd should return empty QString on timeout");
    QVERIFY2(elapsed < 5000,
        qPrintable(QString("run_cmd should escalate terminate->kill, elapsed=%1ms").arg(elapsed)));
  }

  void resource_fit_run_cmd_normal_completion() {
    const QString out = carla_studio::utils::detail::run_cmd(
        "/bin/sh", QStringList() << "-c" << "printf hello", 3000);
    QCOMPARE(out, QStringLiteral("hello"));
  }

  void resource_fit_detect_os_pretty_non_empty() {
    const QString os = carla_studio::utils::detail::detect_os_pretty();
    QVERIFY2(!os.isEmpty(), "detect_os_pretty returned empty string on Linux host");
  }

  void resource_fit_detect_cpu_non_zero() {
#if defined(__linux__)
    QString model;
    int logical = 0;
    int physical = 0;
    carla_studio::utils::detail::detect_cpu(&model, &logical, &physical);
    QVERIFY2(logical > 0,  qPrintable(QString("logical=%1").arg(logical)));
    QVERIFY2(physical > 0, qPrintable(QString("physical=%1").arg(physical)));
#else
    QSKIP("CPU detection currently reads Linux procfs");
#endif
  }

  void resource_fit_detect_ram_non_zero() {
#if defined(__linux__)
    std::int64_t total = 0;
    std::int64_t free = 0;
    carla_studio::utils::detail::detect_ram(&total, &free);
    QVERIFY2(total > 0, qPrintable(QString("ram total bytes=%1").arg(total)));
#else
    QSKIP("RAM detection currently reads Linux procfs");
#endif
  }

  // --- CARLA_ROOT may be the macOS .app itself -----------------------------------------------
  void mac_app_bundle_resolves_executable() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    auto touchExe = [](const QString &path) {
      QDir().mkpath(QFileInfo(path).absolutePath());
      QFile f(path);
      QVERIFY(f.open(QIODevice::WriteOnly));
      f.write("#!/bin/sh\n");
      f.close();
      f.setPermissions(QFile::permissions(path) | QFile::ExeUser);
    };
    // Executable named like the bundle.
    const QString named = tmp.path() + "/CarlaUnreal-Mac-Shipping.app";
    touchExe(named + "/Contents/MacOS/CarlaUnreal-Mac-Shipping");
    QCOMPARE(studio::utils::macAppExecutable(named), named + "/Contents/MacOS/CarlaUnreal-Mac-Shipping");
    QCOMPARE(studio::utils::macAppExecutable(named + "/"), named + "/Contents/MacOS/CarlaUnreal-Mac-Shipping");
    // A different name, but the only executable.
    const QString single = tmp.path() + "/Renamed.app";
    touchExe(single + "/Contents/MacOS/Game");
    QCOMPARE(studio::utils::macAppExecutable(single), single + "/Contents/MacOS/Game");
    // Several executables: the Carla* one wins; none of them Carla*: ambiguous, so nothing.
    const QString many = tmp.path() + "/Many.app";
    touchExe(many + "/Contents/MacOS/helper");
    touchExe(many + "/Contents/MacOS/CarlaUnreal");
    QCOMPARE(studio::utils::macAppExecutable(many), many + "/Contents/MacOS/CarlaUnreal");
    const QString ambiguous = tmp.path() + "/Ambiguous.app";
    touchExe(ambiguous + "/Contents/MacOS/a");
    touchExe(ambiguous + "/Contents/MacOS/b");
    QVERIFY(studio::utils::macAppExecutable(ambiguous).isEmpty());
  }

  void mac_app_bundle_rejects_non_bundles() {
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(studio::utils::macAppExecutable(QString()).isEmpty());
    QVERIFY(studio::utils::macAppExecutable(tmp.path()).isEmpty());                    // plain folder
    QVERIFY(studio::utils::macAppExecutable(tmp.path() + "/Missing.app").isEmpty());   // not there
    QVERIFY(QDir().mkpath(tmp.path() + "/Empty.app/Contents/MacOS"));
    QVERIFY(studio::utils::macAppExecutable(tmp.path() + "/Empty.app").isEmpty());     // no executable
  }

  // --- applying Studio's macOS port patches (setup/patch_apply.h) ------------------------------
  static QString readAll(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
  }
  static bool writeAll(const QString &path, const QString &text) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(text.toUtf8());
    return true;
  }
  static QString samplePatch() {
    return QStringLiteral(
        "--- a/src/a.txt\n+++ b/src/a.txt\n@@ -1,3 +1,3 @@\n one\n-two\n+TWO\n three\n"
        "--- /dev/null\n+++ b/src/new.txt\n@@ -0,0 +1,2 @@\n+created\n+by patch\n");
  }

  void patch_apply_is_idempotent_and_exact() {
    if (QStandardPaths::findExecutable("git").isEmpty()) QSKIP("git not installed");
    using namespace studio::setup;
    QTemporaryDir tree;
    QTemporaryDir other;
    QVERIFY(tree.isValid() && other.isValid());
    QVERIFY(writeAll(tree.path() + "/src/a.txt", "one\ntwo\nthree\n"));
    const QString patchFile = other.path() + "/sample.patch";
    QVERIFY(writeAll(patchFile, samplePatch()));
    QString why;

    QCOMPARE(static_cast<int>(applyPatchFile(patchFile, tree.path(), &why)), static_cast<int>(PatchResult::Applied));
    QCOMPARE(readAll(tree.path() + "/src/a.txt"), QStringLiteral("one\nTWO\nthree\n"));
    QCOMPARE(readAll(tree.path() + "/src/new.txt"), QStringLiteral("created\nby patch\n"));   // a new file too

    // Second time: recognised as already there, nothing touched.
    QCOMPARE(static_cast<int>(applyPatchFile(patchFile, tree.path(), &why)), static_cast<int>(PatchResult::AlreadyApplied));
    QCOMPARE(readAll(tree.path() + "/src/a.txt"), QStringLiteral("one\nTWO\nthree\n"));
  }

  void patch_apply_refuses_a_tree_it_does_not_fit() {
    if (QStandardPaths::findExecutable("git").isEmpty()) QSKIP("git not installed");
    using namespace studio::setup;
    QTemporaryDir tree;
    QTemporaryDir other;
    QVERIFY(tree.isValid() && other.isValid());
    const QString original = QStringLiteral("completely\ndifferent\ncontent\n");
    QVERIFY(writeAll(tree.path() + "/src/a.txt", original));
    const QString patchFile = other.path() + "/sample.patch";
    QVERIFY(writeAll(patchFile, samplePatch()));
    QString why;
    QCOMPARE(static_cast<int>(applyPatchFile(patchFile, tree.path(), &why)), static_cast<int>(PatchResult::DoesNotApply));
    QVERIFY(!why.isEmpty());
    QCOMPARE(readAll(tree.path() + "/src/a.txt"), original);                 // left exactly as it was
    QVERIFY(!QFileInfo(tree.path() + "/src/new.txt").exists());              // and no half-applied file
    // Missing inputs are errors, not crashes.
    QCOMPARE(static_cast<int>(applyPatchFile(other.path() + "/nope.patch", tree.path())), static_cast<int>(PatchResult::Error));
    QCOMPARE(static_cast<int>(applyPatchFile(patchFile, tree.path() + "/nope")), static_cast<int>(PatchResult::Error));
  }

  // --- "Build from source" branches per platform ---------------------------------------------
  void carla_branch_policy_per_platform() {
    using namespace studio::setup;
    const QStringList list = supportedCarlaBranches();
    QVERIFY(!list.isEmpty());
    QCOMPARE(defaultCarlaBranch(), list.first());
#if defined(Q_OS_MACOS)
    QCOMPARE(list, QStringList{QStringLiteral("1.0")});   // exactly one branch on a Mac
    QVERIFY(carlaBranchAllowed("1.0"));           // Studio embeds the macOS port for it (src/patches/macos)
    QVERIFY(!carlaBranchAllowed("ue5-dev-mac"));
    QVERIFY(!carlaBranchAllowed("ue5-dev"));
    QVERIFY(!carlaBranchAllowed("master"));
    QVERIFY(!carlaBranchEditable());
#else
    QVERIFY(list.contains("1.0"));
    QVERIFY(list.contains("ue5-dev"));            // what the organisation's CI builds
    QVERIFY(!list.contains("ue5-dev-mac"));
    QVERIFY(!list.contains("master"));            // UE4 lines are not offered
    QVERIFY(carlaBranchAllowed("ue5-dev"));
    QVERIFY(carlaBranchAllowed("some-future-5.9-branch"));   // typed branches are accepted
    QVERIFY(!carlaBranchAllowed("  "));
    QVERIFY(carlaBranchEditable());
#endif
  }

  void bandwidth_severity_thresholds() {
    using namespace studio::sensors;
    auto sev = [](double p) { return static_cast<int>(severityForPercent(p)); };
    const int normal = static_cast<int>(BandwidthSeverity::Normal);
    const int warn   = static_cast<int>(BandwidthSeverity::Warning);
    const int crit   = static_cast<int>(BandwidthSeverity::Critical);
    QCOMPARE(sev(0.0), normal);
    QCOMPARE(sev(69.99), normal);   // below 70 %: normal text
    QCOMPARE(sev(70.0), warn);      // 70..90 %: yellow
    QCOMPARE(sev(89.99), warn);
    QCOMPARE(sev(90.0), warn);
    QCOMPARE(sev(90.01), crit);     // above 90 %: red and flashing
    QCOMPARE(sev(250.0), crit);
  }

  void bandwidth_shares_percentages_and_order() {
    using namespace studio::sensors;
    QList<BandwidthEntry> in = {
      {"Camera Rear", 300.0, true}, {"Camera Front", 600.0, true},
      {"Lidar", 100.0, true}, {"Camera Left", 500.0, false}};   // disabled: no bandwidth counted
    const auto shares = computeBandwidthShares(in, 1000.0);
    QCOMPARE(shares.size(), qsizetype(4));
    QCOMPARE(shares[0].name, QStringLiteral("Camera Front"));
    QCOMPARE(shares[1].name, QStringLiteral("Camera Rear"));
    QCOMPARE(shares[2].name, QStringLiteral("Lidar"));
    QCOMPARE(shares[3].name, QStringLiteral("Camera Left"));   // inactive rows last
    QVERIFY(!shares[3].active);
    QCOMPARE(shares[3].mbps, 0.0);
    QCOMPARE(shares[0].percentOfCapacity, 60.0);
    QCOMPARE(shares[1].percentOfCapacity, 30.0);
    QCOMPARE(shares[0].percentOfTotal, 60.0);   // 600 of the 1000 Mbps the active previews take
    QCOMPARE(shares[2].percentOfTotal, 10.0);
    double sum = 0.0;
    for (const auto &sh : shares) sum += sh.percentOfTotal;
    QVERIFY(qAbs(sum - 100.0) < 1e-9);
    QCOMPARE(totalActiveMbps(in), 1000.0);
  }

  void bandwidth_shares_edge_cases() {
    using namespace studio::sensors;
    QVERIFY(computeBandwidthShares({}, 1000.0).isEmpty());
    const auto zeroCap = computeBandwidthShares({{"A", 50.0, true}}, 0.0);
    QCOMPARE(zeroCap[0].percentOfCapacity, 0.0);      // no capacity: never divides by zero
    QCOMPARE(zeroCap[0].percentOfTotal, 100.0);       // a lone sensor is all of the total
    const auto over = computeBandwidthShares({{"A", 1500.0, true}}, 1000.0);
    QCOMPARE(over[0].percentOfCapacity, 150.0);       // can exceed the capacity
    QCOMPARE(QStringLiteral("%1").arg(formatMbps(662.64)), QStringLiteral("662.6 Mbps"));
    QCOMPARE(formatMbps(1240.0), QStringLiteral("1.24 Gbps"));
  }

  void unreal_version_support_is_5_5_and_up_without_upper_bound() {
    using carla_studio::setup_wizard::UnrealVersion;
    using carla_studio::setup_wizard::unreal_version_supported;
    const auto v = [](int ma, int mi) { UnrealVersion u; u.major = ma; u.minor = mi; return u; };
    QVERIFY(!unreal_version_supported(v(4, 27)));
    QVERIFY(!unreal_version_supported(v(5, 4)));
    QVERIFY(unreal_version_supported(v(5, 5)));
    QVERIFY(unreal_version_supported(v(5, 8)));
    QVERIFY(unreal_version_supported(v(5, 9)));
    QVERIFY(unreal_version_supported(v(5, 12)));
    QVERIFY(unreal_version_supported(v(6, 0)));
  }

  void unreal_version_read_from_build_version_file() {
    using namespace carla_studio::setup_wizard;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir().mkpath(dir.path() + "/Engine/Build"));
    QFile f(dir.path() + "/Engine/Build/Build.version");
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"MajorVersion":5,"MinorVersion":9,"PatchVersion":1,"BranchName":"++UE5+Release-5.9"})");
    f.close();
    const UnrealVersion v = read_unreal_version(dir.path());
    QVERIFY(v.valid());
    QCOMPARE(v.text(), QStringLiteral("5.9.1"));
    QVERIFY(unreal_version_supported(v));
    QVERIFY(!read_unreal_version(dir.path() + "/missing").valid());
  }

  void studio_app_context_workspace_round_trip() {
    carla::studio::core::StudioAppContext ctx;
    QVERIFY(!ctx.HasWorkspaceRoot());
    QVERIFY(ctx.GetWorkspaceRoot().isEmpty());
    ctx.SetWorkspaceRoot(QStringLiteral("/tmp/ws-root"));
    QCOMPARE(ctx.GetWorkspaceRoot(), QStringLiteral("/tmp/ws-root"));
    QVERIFY(ctx.HasWorkspaceRoot());
    ctx.SetWorkspaceRoot(QString());
    QVERIFY(!ctx.HasWorkspaceRoot());
  }

  void studio_app_context_ui_only_round_trip() {
    carla::studio::core::StudioAppContext ctx;
    QCOMPARE(ctx.IsUiOnlyMode(), false);
    ctx.SetUiOnlyMode(true);
    QCOMPARE(ctx.IsUiOnlyMode(), true);
    ctx.SetUiOnlyMode(false);
    QCOMPARE(ctx.IsUiOnlyMode(), false);
  }

  void sensor_mount_key_instance_one_is_bare() {
    using carla::studio::core::sensor_mount_key;
    QCOMPARE(sensor_mount_key("Fisheye", 1), QStringLiteral("Fisheye"));
  }

  void sensor_mount_key_instance_n_appends_hash() {
    using carla::studio::core::sensor_mount_key;
    QCOMPARE(sensor_mount_key("Fisheye", 4), QStringLiteral("Fisheye#4"));
    QCOMPARE(sensor_mount_key("Lidar",   2), QStringLiteral("Lidar#2"));
  }

  void sensor_mount_key_non_positive_clamps_to_bare() {
    using carla::studio::core::sensor_mount_key;
    QCOMPARE(sensor_mount_key("Fisheye",  0), QStringLiteral("Fisheye"));
    QCOMPARE(sensor_mount_key("Fisheye", -1), QStringLiteral("Fisheye"));
  }

  void player_slots_default_names_full_range() {
    using carla::studio::core::default_player_name;
    QCOMPARE(default_player_name(0),  QStringLiteral("EGO"));
    QCOMPARE(default_player_name(1),  QStringLiteral("POV.01"));
    QCOMPARE(default_player_name(2),  QStringLiteral("POV.02"));
    QCOMPARE(default_player_name(3),  QStringLiteral("POV.03"));
    QCOMPARE(default_player_name(4),  QStringLiteral("POV.04"));
    QCOMPARE(default_player_name(5),  QStringLiteral("POV.05"));
    QCOMPARE(default_player_name(6),  QStringLiteral("POV.06"));
    QCOMPARE(default_player_name(7),  QStringLiteral("POV.07"));
    QCOMPARE(default_player_name(8),  QStringLiteral("POV.08"));
    QCOMPARE(default_player_name(9),  QStringLiteral("POV.09"));
    QCOMPARE(default_player_name(10), QStringLiteral("POV.10"));
    QCOMPARE(default_player_name(11), QStringLiteral("V2X.01"));
    QCOMPARE(default_player_name(12), QStringLiteral("V2X.02"));
    QCOMPARE(default_player_name(13), QStringLiteral("V2X.03"));
    QCOMPARE(default_player_name(14), QStringLiteral("V2X.04"));
    QCOMPARE(default_player_name(15), QStringLiteral("V2X.05"));
    QCOMPARE(default_player_name(16), QStringLiteral("V2X.06"));
  }

  void player_slots_out_of_range_returns_empty() {
    using carla::studio::core::default_player_name;
    QVERIFY(default_player_name(-1).isEmpty());
    QVERIFY(default_player_name(17).isEmpty());
    QVERIFY(default_player_name(99).isEmpty());
  }

  void mesh_aabb_feeds_extents() {
    using carla_studio::vehicle_import::MeshAABB;
    MeshAABB bb;
    QVERIFY(!bb.valid);
    bb.feed(1.0f, 2.0f, -3.0f);
    bb.feed(-4.0f, 5.0f,  6.0f);
    QVERIFY(bb.valid);
    QCOMPARE(bb.x_min, -4.0f); QCOMPARE(bb.x_max, 1.0f);
    QCOMPARE(bb.y_min,  2.0f); QCOMPARE(bb.y_max, 5.0f);
    QCOMPARE(bb.z_min, -3.0f); QCOMPARE(bb.z_max, 6.0f);
  }

  void mesh_aabb_meters_blender_obj_scales_to_cm() {
    using carla_studio::vehicle_import::MeshAABB;
    MeshAABB bb;
    bb.feed(0.6f, 0.0f,  0.0f);
    bb.feed(3.0f, 2.1f, -6.9f);
    bb.feed(0.6f, 0.0f, -0.95f);
    bb.detect_conventions("obj");
    QCOMPARE(bb.scale_to_cm, 100.0f);
    QCOMPARE(bb.up_axis,    1);
  }

  void mesh_aabb_already_cm_obj_no_scale() {
    using carla_studio::vehicle_import::MeshAABB;
    MeshAABB bb;
    bb.feed(  0.f,  0.f,  0.f);
    bb.feed(300.f, 200.f, 600.f);
    bb.detect_conventions("obj");
    QCOMPARE(bb.scale_to_cm, 1.0f);
  }

  void mesh_aabb_to_ue_projects_axes() {
    using carla_studio::vehicle_import::MeshAABB;
    MeshAABB bb;
    bb.feed(0.0f, 0.0f, 0.0f);
    bb.feed(2.0f, 1.0f, 5.0f);
    bb.detect_conventions("obj");
    float xLo, xHi, yLo, yHi, zLo, zHi;
    bb.to_ue(xLo, xHi, yLo, yHi, zLo, zHi);
    QVERIFY(xHi - xLo >= yHi - yLo);
    QVERIFY(xHi - xLo >= zHi - zLo);
  }

  void bp_autopicker_chooses_close_match() {
    using carla_studio::vehicle_import::pick_closest_base_vehicle_bp;
    const QString p = pick_closest_base_vehicle_bp(490.0f);
    QVERIFY(p.contains("USDImportTemplates"));
    QVERIFY(p.endsWith("BaseUSDImportVehicle"));
  }

  void bp_autopicker_extreme_inputs_still_resolve() {
    using carla_studio::vehicle_import::pick_closest_base_vehicle_bp;
    QCOMPARE(pick_closest_base_vehicle_bp(0.0f),     pick_closest_base_vehicle_bp(99999.0f));
    QVERIFY(pick_closest_base_vehicle_bp(0.0f).endsWith("BaseUSDImportVehicle"));
  }

  void obj_sanitizer_writes_scaled_copy_and_drops_bad_faces() {
    using carla_studio::vehicle_import::sanitize_obj;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString in = dir.path() + "/in.obj";
    {
      QFile f(in);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      s << "v 1.0 2.0 3.0\nv 4.0 5.0 6.0\nv 7.0 8.0 9.0\n";
      s << "f 1 2 3\nf 1\nvt 0.0 0.0\n";
    }
    const auto rep = sanitize_obj(in, 100.0f);
    QVERIFY(rep.ok);
    QCOMPARE(rep.skipped_face_lines, 1);
    QFile out(rep.output_path);
    QVERIFY(out.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString body = QTextStream(&out).readAll();
    QVERIFY(body.contains("v 100"));
    QVERIFY(body.contains("v 400"));
    QVERIFY(!body.contains("\nf 1\n"));
  }

  void name_sanitizer_known_failures() {
    using carla_studio::vehicle_import::sanitize_vehicle_name;
    QCOMPARE(sanitize_vehicle_name("Brand+Model+Name+2024"),
             QStringLiteral("brand_model_name_2024"));
    QCOMPARE(sanitize_vehicle_name("uploads_files_1234567_Brand+Model+Name+2024"),
             QStringLiteral("uploads_files_1234567_brand_model_name_2024"));
    QCOMPARE(sanitize_vehicle_name("Tesla Model S"),
             QStringLiteral("tesla_model_s"));
    QCOMPARE(sanitize_vehicle_name("vehicle.audi.tt"),
             QStringLiteral("vehicle_audi_tt"));
  }

  void name_sanitizer_edges() {
    using carla_studio::vehicle_import::sanitize_vehicle_name;
    QCOMPARE(sanitize_vehicle_name(""), QString());
    QCOMPARE(sanitize_vehicle_name("   spaces   "), QStringLiteral("spaces"));
    QCOMPARE(sanitize_vehicle_name("--__--"), QString());
    QCOMPARE(sanitize_vehicle_name("MyTruck"), QStringLiteral("mytruck"));
    QCOMPARE(sanitize_vehicle_name("a__b___c"), QStringLiteral("a_b_c"));
    QCOMPARE(sanitize_vehicle_name("___leading"), QStringLiteral("leading"));
    QCOMPARE(sanitize_vehicle_name("trailing___"), QStringLiteral("trailing"));
  }

  void name_sanitizer_leading_digit_prefix() {
    using carla_studio::vehicle_import::sanitize_vehicle_name;
    QCOMPARE(sanitize_vehicle_name("2024_Tesla"), QStringLiteral("v_2024_tesla"));
    QCOMPARE(sanitize_vehicle_name("9life"), QStringLiteral("v_9life"));
  }

  void name_sanitizer_unicode_strip() {
    using carla_studio::vehicle_import::sanitize_vehicle_name;
    QCOMPARE(sanitize_vehicle_name(QString::fromUtf8("\xF0\x9F\x9A\x97" "car")),
             QStringLiteral("car"));
    QCOMPARE(sanitize_vehicle_name(QString::fromUtf8("Citro" "\xC3\xAB" "n_C4")),
             QStringLiteral("citro_n_c4"));
  }

  void name_sanitizer_length_cap() {
    using carla_studio::vehicle_import::sanitize_vehicle_name;
    using carla_studio::vehicle_import::kMaxVehicleNameLength;
    const QString very_long(kMaxVehicleNameLength + 25, QLatin1Char('a'));
    const QString result = sanitize_vehicle_name(very_long);
    QCOMPARE(result.size(), kMaxVehicleNameLength);
    QVERIFY(!result.endsWith(QLatin1Char('_')));
  }

  void name_sanitizer_idempotent() {
    using carla_studio::vehicle_import::sanitize_vehicle_name;
    using carla_studio::vehicle_import::is_canonical_vehicle_name;
    const QStringList samples = {
      "Brand+Model+Name+2024", "Tesla Model S", "2024_Tesla",
      "MyTruck", "vehicle.audi.tt", "  spaces  ",
    };
    for (const QString &s : samples) {
      const QString first  = sanitize_vehicle_name(s);
      const QString second = sanitize_vehicle_name(first);
      QCOMPARE(second, first);
      if (!first.isEmpty()) QVERIFY(is_canonical_vehicle_name(first));
    }
  }

  void name_validator_states() {
    using carla_studio::vehicle_import::VehicleNameValidator;
    VehicleNameValidator v(nullptr);
    QString s; int pos = 0;
    s = "";              QCOMPARE(v.validate(s, pos), QValidator::Intermediate);
    s = "my_truck";      QCOMPARE(v.validate(s, pos), QValidator::Acceptable);
    s = "MyTruck";       QCOMPARE(v.validate(s, pos), QValidator::Intermediate);
    s = "Bad+Name";      QCOMPARE(v.validate(s, pos), QValidator::Intermediate);
    QString fix = "Bad+Name"; v.fixup(fix); QCOMPARE(fix, QStringLiteral("bad_name"));
  }

  void mesh_analysis_four_wheel_sedan() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString p = dir.filePath("sedan.obj");
    {
      QFile f(p);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      s << "v -2.2 -0.8 0.4\nv  2.2 -0.8 0.4\nv  2.2  0.8 0.4\nv -2.2  0.8 0.4\n";
      s << "v -2.2 -0.8 1.4\nv  2.2 -0.8 1.4\nv  2.2  0.8 1.4\nv -2.2  0.8 1.4\n";
      s << "f 1 2 3\nf 1 3 4\nf 5 6 7\nf 5 7 8\n";
      s << "f 1 2 6\nf 1 6 5\nf 2 3 7\nf 2 7 6\n";
      s << "f 3 4 8\nf 3 8 7\nf 4 1 5\nf 4 5 8\n";
      auto wheel = [&](float cx, float cy, float cz, float r, float halfW, int base) {
        QVector<QVector3D> verts;
        for (int i = 0; i < 8; ++i) {
          const float a = static_cast<float>(i) * 6.283185f / 8.0f;
          verts.append(QVector3D(cx + r * std::cos(a), cy - halfW, cz + r * std::sin(a)));
          verts.append(QVector3D(cx + r * std::cos(a), cy + halfW, cz + r * std::sin(a)));
        }
        for (const auto &v : verts) s << "v " << v.x() << " " << v.y() << " " << v.z() << "\n";
        for (int i = 0; i < 8; ++i) {
          const int a = base + 2 * i + 1;
          const int b = base + 2 * ((i + 1) % 8) + 1;
          const int c = a + 1, d = b + 1;
          s << "f " << a << " " << b << " " << c << "\n";
          s << "f " << b << " " << d << " " << c << "\n";
        }
      };
      wheel(-1.6f, -0.85f, 0.35f, 0.35f, 0.13f,  8);
      wheel( 1.6f, -0.85f, 0.35f, 0.35f, 0.13f, 24);
      wheel(-1.6f,  0.85f, 0.35f, 0.35f, 0.13f, 40);
      wheel( 1.6f,  0.85f, 0.35f, 0.35f, 0.13f, 56);
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    QVERIFY(g.valid);
    QVERIFY(g.face_count() > 16);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    QVERIFY(r.ok);
    QVERIFY2(r.has_four_wheels, qPrintable(QString("got %1 wheels").arg(r.wheels.size())));
    QCOMPARE(static_cast<int>(r.wheels.size()), 4);
    for (const WheelCandidate &w : r.wheels) {
      QVERIFY(w.radius > 25.0f && w.radius < 50.0f);
    }
    QCOMPARE(r.size_class, SizeClass::Sedan);
    QVERIFY(!r.small_vehicle_needs_wheel_shape);
  }

  void mesh_analysis_tiny_robot_flags_wheelshape() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString p = dir.filePath("robot.obj");
    {
      QFile f(p);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      s << "v -0.5 -0.3 0.10\nv  0.5 -0.3 0.10\nv  0.5  0.3 0.10\nv -0.5  0.3 0.10\n";
      s << "v -0.5 -0.3 0.30\nv  0.5 -0.3 0.30\nv  0.5  0.3 0.30\nv -0.5  0.3 0.30\n";
      s << "f 1 2 3\nf 1 3 4\nf 5 6 7\nf 5 7 8\n";
      s << "f 1 2 6\nf 1 6 5\nf 2 3 7\nf 2 7 6\n";
      s << "f 3 4 8\nf 3 8 7\nf 4 1 5\nf 4 5 8\n";
      auto sphere = [&](float cx, float cy, float cz, float r, int base) {
        QVector<QVector3D> verts;
        for (int i = 0; i < 8; ++i) {
          const float a = static_cast<float>(i) * 6.283185f / 8.0f;
          verts.append(QVector3D(cx + r * std::cos(a), cy, cz + r * std::sin(a)));
          verts.append(QVector3D(cx + r * std::cos(a), cy + 0.05f, cz + r * std::sin(a)));
        }
        for (const auto &v : verts) s << "v " << v.x() << " " << v.y() << " " << v.z() << "\n";
        for (int i = 0; i < 8; ++i) {
          const int a = base + 2 * i + 1;
          const int b = base + 2 * ((i + 1) % 8) + 1;
          const int c = a + 1, d = b + 1;
          s << "f " << a << " " << b << " " << c << "\n";
          s << "f " << b << " " << d << " " << c << "\n";
        }
      };
      sphere(-0.4f, -0.3f, 0.05f, 0.05f,  8);
      sphere( 0.4f, -0.3f, 0.05f, 0.05f, 24);
      sphere(-0.4f,  0.3f, 0.05f, 0.05f, 40);
      sphere( 0.4f,  0.3f, 0.05f, 0.05f, 56);
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    QVERIFY(g.valid);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    QVERIFY(r.ok);
    QVERIFY(r.has_four_wheels);
    QCOMPARE(r.size_class, SizeClass::TinyRobot);
    QVERIFY(r.small_vehicle_needs_wheel_shape);
  }

  static void writeVehicleObj(QTextStream &s, float halfLenM, float halfWidM,
                              float groundM, float roofM, float wheelR, float wheelHalfW) {
    s << "v " << -halfLenM << " " << -halfWidM << " " << groundM << "\n";
    s << "v "  << halfLenM << " " << -halfWidM << " " << groundM << "\n";
    s << "v "  << halfLenM << " "  << halfWidM << " " << groundM << "\n";
    s << "v " << -halfLenM << " "  << halfWidM << " " << groundM << "\n";
    s << "v " << -halfLenM << " " << -halfWidM << " " << roofM   << "\n";
    s << "v "  << halfLenM << " " << -halfWidM << " " << roofM   << "\n";
    s << "v "  << halfLenM << " "  << halfWidM << " " << roofM   << "\n";
    s << "v " << -halfLenM << " "  << halfWidM << " " << roofM   << "\n";
    s << "f 1 2 3\nf 1 3 4\nf 5 6 7\nf 5 7 8\n";
    s << "f 1 2 6\nf 1 6 5\nf 2 3 7\nf 2 7 6\n";
    s << "f 3 4 8\nf 3 8 7\nf 4 1 5\nf 4 5 8\n";
    auto wheel = [&](float cx, float cy, float cz, int base) {
      for (int i = 0; i < 8; ++i) {
        const float a = static_cast<float>(i) * 6.283185f / 8.0f;
        s << "v " << cx + wheelR * std::cos(a) << " " << cy - wheelHalfW
          << " " << cz + wheelR * std::sin(a) << "\n";
        s << "v " << cx + wheelR * std::cos(a) << " " << cy + wheelHalfW
          << " " << cz + wheelR * std::sin(a) << "\n";
      }
      for (int i = 0; i < 8; ++i) {
        const int a = base + 2 * i + 1;
        const int b = base + 2 * ((i + 1) % 8) + 1;
        const int c = a + 1, d = b + 1;
        s << "f " << a << " " << b << " " << c << "\n";
        s << "f " << b << " " << d << " " << c << "\n";
      }
    };
    const float wheelOffsetX = halfLenM * 0.72f;
    const float wheelOffsetY = halfWidM + wheelHalfW * 0.5f;
    const float wheelCz      = groundM + wheelR;
    wheel(-wheelOffsetX, -wheelOffsetY, wheelCz,  8);
    wheel( wheelOffsetX, -wheelOffsetY, wheelCz, 24);
    wheel(-wheelOffsetX,  wheelOffsetY, wheelCz, 40);
    wheel( wheelOffsetX,  wheelOffsetY, wheelCz, 56);
  }

  void mesh_analysis_size_classes_full_coverage() {
    using namespace carla_studio::vehicle_import;
    struct Case {
      const char *name;
      float halfLenM, halfWidM, groundM, roofM, wheelR, wheelHalfW;
      SizeClass expect;
      bool      expectSmallFlag;
    };
    const Case cases[] = {
      {"compact", 1.5f,  0.65f, 0.30f, 1.30f, 0.28f, 0.10f, SizeClass::Compact, false},
      {"sedan",   2.2f,  0.80f, 0.40f, 1.40f, 0.35f, 0.13f, SizeClass::Sedan,   false},
      {"suv",     2.6f,  0.95f, 0.45f, 1.75f, 0.40f, 0.14f, SizeClass::Suv,     false},
      {"truck",   3.5f,  1.20f, 0.50f, 2.50f, 0.55f, 0.18f, SizeClass::Truck,   false},
      {"bus",     5.0f,  1.30f, 0.55f, 3.00f, 0.52f, 0.17f, SizeClass::Bus,     false},
    };
    for (const Case &c : cases) {
      QTemporaryDir dir;
      QVERIFY(dir.isValid());
      const QString p = dir.filePath(QString("%1.obj").arg(c.name));
      {
        QFile f(p);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream s(&f);
        writeVehicleObj(s, c.halfLenM, c.halfWidM, c.groundM, c.roofM, c.wheelR, c.wheelHalfW);
      }
      const MeshGeometry g = load_mesh_geometry_obj(p);
      QVERIFY2(g.valid, c.name);
      const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
      QVERIFY2(r.ok, c.name);
      QVERIFY2(r.has_four_wheels,
               qPrintable(QString("%1: got %2 wheels").arg(c.name).arg(r.wheels.size())));
      QVERIFY2(r.size_class == c.expect,
               qPrintable(QString("%1: class=%2 expect=%3")
                            .arg(c.name)
                            .arg(size_class_name(r.size_class))
                            .arg(size_class_name(c.expect))));
      QCOMPARE(r.small_vehicle_needs_wheel_shape, c.expectSmallFlag);
    }
  }

  void preset_per_size_class_distinct() {
    using namespace carla_studio::vehicle_import;
    const SizeClass classes[] = { SizeClass::TinyRobot, SizeClass::Compact,
                                  SizeClass::Sedan, SizeClass::Suv,
                                  SizeClass::Truck, SizeClass::Bus };
    QSet<QString> seenTags;
    float prevMass = -1.0f;
    for (SizeClass c : classes) {
      const SizePreset p = preset_for_size_class(c);
      QVERIFY2(p.mass > prevMass, qPrintable(size_class_name(c)));
      QVERIFY2(!p.torque_curve_tag.isEmpty(), qPrintable(size_class_name(c)));
      QVERIFY2(!seenTags.contains(p.torque_curve_tag), qPrintable(p.torque_curve_tag));
      seenTags.insert(p.torque_curve_tag);
      prevMass = p.mass;
    }
  }

  void vehicle_spec_round_trip_json() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString p = dir.filePath("sedan.obj");
    {
      QFile f(p);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      writeVehicleObj(s, 2.2f, 0.80f, 0.40f, 1.40f, 0.35f, 0.13f);
    }
    const MeshGeometry      g = load_mesh_geometry_obj(p);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    const VehicleSpec spec = build_spec_from_analysis(r, "my_truck", p, 100.0f, 2, 0);
    QCOMPARE(spec.name, QStringLiteral("my_truck"));
    QCOMPARE(spec.size_class, SizeClass::Sedan);
    QVERIFY(spec.has_four_wheels);
    QCOMPARE(spec.mass, preset_for_size_class(SizeClass::Sedan).mass);   // the sedan preset (1600 kg)
    const QJsonObject j = spec_to_json(spec);
    QCOMPARE(j.value("vehicle_name").toString(), QStringLiteral("my_truck"));
    QCOMPARE(j.value("size_class").toString(),   QStringLiteral("sedan"));
    QCOMPARE(j.value("has_four_wheels").toBool(), true);
    QVERIFY(j.contains("wheel_fl"));
    QVERIFY(j.contains("chassis_aabb_cm"));
  }

  void import_mode_lite_when_nothing_set() {
    using namespace carla_studio::vehicle_import;
    const ImportModeStatus s = determine_import_mode("", "", false);
    QCOMPARE(s.mode, ImportMode::Lite);
    QVERIFY(!s.has_uproject); QVERIFY(!s.has_engine); QVERIFY(!s.plugin_aligned);
    QVERIFY(!s.forced_lite);
    QVERIFY(s.reason.contains("missing"));
  }
  void import_mode_force_lite_overrides() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString uproj = d.filePath("Carla.uproject");
    { QFile f(uproj); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{}"); }
    const ImportModeStatus s = determine_import_mode(uproj, "/no/such/engine", true);
    QCOMPARE(s.mode, ImportMode::Lite);
    QVERIFY(s.forced_lite);
    QVERIFY(s.reason.contains("forced"));
  }
  void import_mode_lite_when_uproject_only() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString uproj = d.filePath("Carla.uproject");
    { QFile f(uproj); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{}"); }
    const ImportModeStatus s = determine_import_mode(uproj, "", false);
    QCOMPARE(s.mode, ImportMode::Lite);
    QVERIFY(s.has_uproject);
    QVERIFY(!s.has_engine);
  }
  void kit_bundler_writes_full_bundle() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString mesh_path = d.filePath("source.obj");
    {
      QFile f(mesh_path);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      writeVehicleObj(s, 2.2f, 0.80f, 0.40f, 1.40f, 0.35f, 0.13f);
    }
    const MeshGeometry g = load_mesh_geometry_obj(mesh_path);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    VehicleSpec spec = build_spec_from_analysis(r, "test_sedan", mesh_path, 100.0f, 2, 0);
    const QString out_dir = d.filePath("kit_out");
    const KitBundleResult res = write_vehicle_kit(spec, out_dir);
    QVERIFY2(res.ok, qPrintable(res.detail));
    QVERIFY(QFileInfo(out_dir + "/spec.json").isFile());
    QVERIFY(QFileInfo(out_dir + "/README.md").isFile());
    QVERIFY(QFileInfo(out_dir + "/VehicleParameters.entry.json").isFile());
    QVERIFY(QFileInfo(out_dir + "/mesh.obj").isFile());

    QFile sj(out_dir + "/spec.json"); QVERIFY(sj.open(QIODevice::ReadOnly));
    QJsonParseError e; QJsonDocument doc = QJsonDocument::fromJson(sj.readAll(), &e);
    QCOMPARE(e.error, QJsonParseError::NoError);
    QCOMPARE(doc.object().value("vehicle_name").toString(), QStringLiteral("test_sedan"));
    QCOMPARE(doc.object().value("size_class").toString(), QStringLiteral("sedan"));

    QFile rd(out_dir + "/README.md"); QVERIFY(rd.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString readme = QTextStream(&rd).readAll();
    QVERIFY(readme.contains("Vehicle Kit"));
    QVERIFY(readme.contains("test_sedan"));
    QVERIFY(readme.contains("Detected vehicle profile"));
    QVERIFY(readme.contains("Per-wheel measurements"));

    QFile ej(out_dir + "/VehicleParameters.entry.json"); QVERIFY(ej.open(QIODevice::ReadOnly));
    QJsonDocument edoc = QJsonDocument::fromJson(ej.readAll(), &e);
    QCOMPARE(e.error, QJsonParseError::NoError);
    const QJsonArray vehicles = edoc.object().value("Vehicles").toArray();
    QCOMPARE(vehicles.size(), 1);
    QCOMPARE(vehicles.at(0).toObject().value("Model").toString(), QStringLiteral("test_sedan"));
    QVERIFY(vehicles.at(0).toObject().value("Class").toString().endsWith("BP_test_sedan_C"));
  }
  void kit_bundler_handles_small_vehicle_warning() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString mesh_path = d.filePath("robot.obj");
    {
      QFile f(mesh_path);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      writeVehicleObj(s, 0.50f, 0.30f, 0.05f, 0.35f, 0.05f, 0.02f);
    }
    const MeshGeometry g = load_mesh_geometry_obj(mesh_path);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    QVERIFY(r.small_vehicle_needs_wheel_shape);
    VehicleSpec spec = build_spec_from_analysis(r, "tiny_robot", mesh_path, 100.0f, 2, 0);
    const QString out_dir = d.filePath("kit");
    QVERIFY(write_vehicle_kit(spec, out_dir).ok);
    QFile rd(out_dir + "/README.md");
    QVERIFY(rd.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString readme = QTextStream(&rd).readAll();
    QVERIFY(readme.contains("tiny_robot"));
    QVERIFY(readme.contains("Chaos") || readme.contains("WheelShape") || readme.contains("smaller"));
  }

  void merge_combined_mode_when_body_has_wheels_only() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString p = d.filePath("sedan.obj");
    {
      QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      writeVehicleObj(s, 2.2f, 0.80f, 0.40f, 1.40f, 0.35f, 0.13f);
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    const VehicleSpec body = build_spec_from_analysis(r, "s", p, 100.0f, 2, 0);
    const MergeResult mr = merge_body_and_wheels(body, WheelTemplate{}, false);
    QVERIFY2(mr.ok, qPrintable(mr.reason));
    QCOMPARE(mr.mode, IngestionMode::Combined);
    QVERIFY(mr.spec.has_four_wheels);
  }
  void merge_tire_swap_replaces_radii() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString p = d.filePath("sedan.obj");
    {
      QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      writeVehicleObj(s, 2.2f, 0.80f, 0.40f, 1.40f, 0.35f, 0.13f);
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    const VehicleSpec body = build_spec_from_analysis(r, "s", p, 100.0f, 2, 0);
    WheelTemplate tpl; tpl.valid = true; tpl.radius = 42.0f; tpl.width = 22.0f;
    const MergeResult mr = merge_body_and_wheels(body, tpl, true);
    QVERIFY2(mr.ok, qPrintable(mr.reason));
    QCOMPARE(mr.mode, IngestionMode::TireSwap);
    for (const WheelSpec &w : mr.spec.wheels) {
      QCOMPARE(w.radius, 42.0f);
      QCOMPARE(w.width,  22.0f);
    }
    QVERIFY(!mr.spec.small_vehicle_needs_wheel_shape);
  }
  void merge_body_plus_tires_derives_anchors() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString p = d.filePath("body.obj");
    {
      QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      s << "v -2.0 -0.8 0.4\nv  2.0 -0.8 0.4\nv  2.0  0.8 0.4\nv -2.0  0.8 0.4\n";
      s << "v -2.0 -0.8 1.4\nv  2.0 -0.8 1.4\nv  2.0  0.8 1.4\nv -2.0  0.8 1.4\n";
      s << "f 1 2 3\nf 1 3 4\nf 5 6 7\nf 5 7 8\n";
      s << "f 1 2 6\nf 1 6 5\nf 2 3 7\nf 2 7 6\n";
      s << "f 3 4 8\nf 3 8 7\nf 4 1 5\nf 4 5 8\n";
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    const VehicleSpec body = build_spec_from_analysis(r, "chassis", p, 100.0f, 2, 0);
    QVERIFY(!body.has_four_wheels);
    WheelTemplate tpl; tpl.valid = true; tpl.radius = 30.0f; tpl.width = 18.0f;
    const MergeResult mr = merge_body_and_wheels(body, tpl, true);
    QVERIFY2(mr.ok, qPrintable(mr.reason));
    QCOMPARE(mr.mode, IngestionMode::BodyPlusTires);
    QVERIFY(mr.spec.has_four_wheels);
    for (const WheelSpec &w : mr.spec.wheels) {
      QCOMPARE(w.radius, 30.0f);
    }
  }
  void merge_rejects_body_only_without_tires() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir d; QVERIFY(d.isValid());
    const QString p = d.filePath("body.obj");
    {
      QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      s << "v -2.0 -0.8 0.4\nv  2.0 -0.8 0.4\nv  2.0  0.8 0.4\nv -2.0  0.8 0.4\n";
      s << "v -2.0 -0.8 1.4\nv  2.0 -0.8 1.4\nv  2.0  0.8 1.4\nv -2.0  0.8 1.4\n";
      s << "f 1 2 3\nf 1 3 4\nf 5 6 7\nf 5 7 8\n";
      s << "f 1 2 6\nf 1 6 5\nf 2 3 7\nf 2 7 6\n";
      s << "f 3 4 8\nf 3 8 7\nf 4 1 5\nf 4 5 8\n";
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    const VehicleSpec body = build_spec_from_analysis(r, "chassis", p, 100.0f, 2, 0);
    const MergeResult mr = merge_body_and_wheels(body, WheelTemplate{}, false);
    QVERIFY(!mr.ok);
    QVERIFY(mr.reason.contains("would not be drivable"));
  }

  void mesh_analysis_scale_keeps_large_vehicles_large() {
    using namespace carla_studio::vehicle_import;
    QCOMPARE(detect_scale_to_cm_from_extent(4.5f),     100.0f);
    QCOMPARE(detect_scale_to_cm_from_extent(12.0f),    100.0f);   // a 12 m bus in metres
    QCOMPARE(detect_scale_to_cm_from_extent(1200.0f),  1.0f);     // the same in centimetres
    QCOMPARE(detect_scale_to_cm_from_extent(12000.0f), 0.1f);     // and in millimetres
    QCOMPARE(detect_scale_to_cm_from_extent(450.0f),   1.0f);
    QCOMPARE(detect_scale_to_cm_from_extent(4500.0f),  0.1f);
  }

  static QString writeObjFile(const QTemporaryDir &dir, const char *name, const char *text) {
    const QString p = dir.filePath(name);
    QFile f(p);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) f.write(text);
    return p;
  }

  void mesh_geometry_keeps_obj_corner_normals() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    // two faces folded along an edge, each with its own flat normal
    const MeshGeometry g = load_mesh_geometry_obj(writeObjFile(dir, "fold.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvn 0 0 1\nvn 0 1 0\n"
        "f 1//1 2//1 3//1\nf 1//2 4//2 2//2\n"));
    QVERIFY(g.valid);
    QCOMPARE(g.vertex_count(), 4);                    // vertices stay shared
    QVERIFY(g.has_corner_normals());
    QCOMPARE(g.corner_normals[2], 1.0f);              // vertex 1 in the first face: +Z
    QCOMPARE(g.corner_normals[3 * 3 + 1], 1.0f);      // vertex 1 in the second face: +Y

    const MeshGeometry plain = load_mesh_geometry_obj(writeObjFile(dir, "plain.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n"));
    QVERIFY(plain.has_normals());
    QVERIFY(!plain.has_corner_normals());
  }

  void obj_normals_follow_their_vertices() {
    using namespace carla_studio::vehicle_import;
    QCOMPARE(transform_obj_normal_line("vn 1 0 0", {0, 1, 2}, {-1.0, 1.0, 1.0}),
             QString("vn -1.000000 0.000000 0.000000"));
    QCOMPARE(transform_obj_normal_line("v 1 0 0", {1, 0, 2}, {1.0, 1.0, 1.0}), QString("v 1 0 0"));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    // longer in Y than X, so the sanitizer swaps the two axes
    const SanitizeReport rep = sanitize_obj(writeObjFile(dir, "long_y.obj",
        "v 0 0 0\nv 1 0 0\nv 0 3 0\nvn 1 0 0\nf 1//1 2//1 3//1\n"), 0.0f);
    QVERIFY(rep.ok);
    QVERIFY(rep.swap_xy);
    QFile out(rep.output_path);
    QVERIFY(out.open(QIODevice::ReadOnly | QIODevice::Text));
    QVERIFY(out.readAll().contains("vn 0.000000 1.000000 0.000000"));
    out.remove();
  }

  void mesh_analysis_body_only_no_wheels() {
    using namespace carla_studio::vehicle_import;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString p = dir.filePath("body.obj");
    {
      QFile f(p);
      QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
      QTextStream s(&f);
      s << "v -2.0 -0.8 0.4\nv  2.0 -0.8 0.4\nv  2.0  0.8 0.4\nv -2.0  0.8 0.4\n";
      s << "v -2.0 -0.8 1.4\nv  2.0 -0.8 1.4\nv  2.0  0.8 1.4\nv -2.0  0.8 1.4\n";
      s << "f 1 2 3\nf 1 3 4\nf 5 6 7\nf 5 7 8\n";
      s << "f 1 2 6\nf 1 6 5\nf 2 3 7\nf 2 7 6\n";
      s << "f 3 4 8\nf 3 8 7\nf 4 1 5\nf 4 5 8\n";
    }
    const MeshGeometry g = load_mesh_geometry_obj(p);
    QVERIFY(g.valid);
    const MeshAnalysisResult r = analyze_mesh(g, 100.0f);
    QVERIFY(r.ok);
    QVERIFY(!r.has_four_wheels);
  }

  void binary_smoke_startup_offscreen() {
    const QString binaryPath = qEnvironmentVariable("CARLA_STUDIO_BIN", QStringLiteral("./carla-studio"));
    if (!QFile::exists(binaryPath)) {
      QSKIP("carla-studio binary not found; set CARLA_STUDIO_BIN to run smoke test.", SkipSingle);
    }

    QProcess process;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("QT_QPA_PLATFORM", "offscreen");
    process.setProcessEnvironment(env);
    process.start(binaryPath, QStringList());

    QVERIFY2(process.waitForStarted(5000), "carla-studio failed to start");
    QTest::qWait(1200);
    QVERIFY2(process.state() == QProcess::Running, "carla-studio exited unexpectedly during smoke run");

    process.terminate();
    if (!process.waitForFinished(3000)) {
      process.kill();
      process.waitForFinished(3000);
    }
  }
  void camera_presets_catalog_loads_and_resolves() {
    QFile f(QStringLiteral(CARLA_STUDIO_SOURCE_DIR "/sensors/camera_presets.json"));
    QVERIFY2(f.open(QIODevice::ReadOnly), "camera_presets.json missing");
    QString err;
    const auto presets = studio::sensors::parseCatalog(f.readAll(), &err);
    QVERIFY2(err.isEmpty(), qPrintable(err));
    QVERIFY(presets.size() >= 10);
    QSet<QString> ids;
    for (const auto &p : presets) {
      QVERIFY2(!ids.contains(p.id), "duplicate preset id");
      ids.insert(p.id);
      QVERIFY(p.activeWidth > 0 && p.activeHeight > 0);
      QVERIFY(p.shutter == "rolling" || p.shutter == "global");
      const auto a = studio::sensors::toCarlaAttrs(p, 0, 0);
      QVERIFY(a.imageSizeX > 0 && a.imageSizeY > 0);
    }
    QCOMPARE(studio::sensors::builtinProfileNames().size(), 9);
    studio::sensors::CameraPreset wide;
    wide.id = "w"; wide.activeWidth = 1920; wide.activeHeight = 1080;
    studio::sensors::LensOption l; l.hfov = 190.0; wide.lensOptions.append(l);
    QCOMPARE(studio::sensors::toCarlaAttrs(wide, 0, -1).blueprintId,
             QStringLiteral("sensor.camera.rgb_fisheye"));
  }
  void gamepad_vid_pid_lookup() {
    QCOMPARE(knownPadName(0x054c, 0x0ce6), QStringLiteral("Sony DualSense"));
    QCOMPARE(knownPadName(0x054c, 0x0df2), QStringLiteral("Sony DualSense Edge"));
    QVERIFY(findKnownPad(0x054c, 0x05c4) && findKnownPad(0x054c, 0x09cc));
    for (int pid : {0x028e, 0x02d1, 0x02dd, 0x02e0, 0x02ea, 0x02fd, 0x0b00, 0x0b12, 0x0b13}) {
      QVERIFY2(findKnownPad(0x045e, static_cast<std::uint16_t>(pid)), "missing Microsoft pad");
    }
    for (int pid : {0xc21d, 0xc21f, 0xc218, 0xc216, 0xc219, 0xc21e}) {
      QVERIFY2(findKnownPad(0x046d, static_cast<std::uint16_t>(pid)), "missing Logitech pad");
    }
    QVERIFY(findKnownPad(0x057e, 0x2009));
    QVERIFY(findKnownPad(0x2dc8, 0x6001));
    QVERIFY(findKnownPad(0x1234, 0x5678) == nullptr);
    QVERIFY(knownPadName(0x1234, 0x5678).isEmpty());
    QCOMPARE(findKnownPad(0x046d, 0xc216)->layout, PadLayout::LogitechDirectInput);
    QCOMPARE(findKnownPad(0x054c, 0x0ce6)->layout, PadLayout::PlayStation);
  }

  void gamepad_axis_and_trigger_normalisation() {
    QVERIFY(nearTo(normalizeStick(0, 0, 255), -1.0));
    QVERIFY(nearTo(normalizeStick(255, 0, 255), 1.0));
    QVERIFY(nearTo(normalizeStick(128, 0, 255), 0.0, 0.01));
    QVERIFY(nearTo(normalizeStick(-32768, -32768, 32767), -1.0));
    QVERIFY(nearTo(normalizeStick(32767, -32768, 32767), 1.0));
    QVERIFY(nearTo(normalizeStick(0, 0, 65535), -1.0));
    QVERIFY(nearTo(normalizeStick(40000, -32768, 32767), 1.0));  // clamped
    QCOMPARE(normalizeStick(5, 3, 3), 0.0);                       // degenerate range
    QVERIFY(nearTo(normalizeTrigger(255, 0, 255), 1.0));
    QVERIFY(nearTo(normalizeTrigger(1023, 0, 1023), 1.0));
    QVERIFY(nearTo(normalizeTrigger(512, 0, 1023), 0.5, 0.01));
    QVERIFY(nearTo(normalizeTrigger(-5, 0, 255), 0.0));
    QVERIFY(nearTo(normalizeTrigger(127, -128, 127), 1.0));
    QCOMPARE(normalizeTrigger(1, 0, 0), 0.0);
  }

  void gamepad_dead_zone_behaviour() {
    double x = 0.05, y = 0.05;
    applyStickDeadZone(x, y, 0.1);
    QCOMPARE(x, 0.0);
    QCOMPARE(y, 0.0);
    x = 1.0; y = 0.0;
    applyStickDeadZone(x, y, 0.1);
    QVERIFY(nearTo(x, 1.0) && nearTo(y, 0.0));
    x = 0.55; y = 0.0;
    applyStickDeadZone(x, y, 0.1);
    QVERIFY(nearTo(x, 0.5, 0.001));
    x = 1.0; y = 1.0;
    applyStickDeadZone(x, y, 0.1);
    QVERIFY(nearTo(x, 0.7071) && nearTo(y, 0.7071));  // radial clamp
    QCOMPARE(applyTriggerDeadZone(0.01, 0.05), 0.0);
    QVERIFY(nearTo(applyTriggerDeadZone(1.0, 0.05), 1.0));
    QVERIFY(nearTo(applyTriggerDeadZone(0.525, 0.05), 0.5, 0.001));
    GamepadState s;
    s.lx = 0.03; s.ly = -0.02; s.lt = 0.01; s.rt = 0.8; s.rx = -0.9;
    GamepadConfig cfg;
    const GamepadState out = applyDeadZones(s, cfg);
    QCOMPARE(out.lx, 0.0);
    QCOMPARE(out.ly, 0.0);
    QCOMPARE(out.lt, 0.0);
    QVERIFY(out.rt > 0.78 && out.rx < -0.85);
    cfg.stickDeadZone = 0.0;
    QVERIFY(applyDeadZones(s, cfg).lx > 0.0);
  }

  void gamepad_parse_input_event_structs() {
    // 64-bit Linux: 16-byte timeval + type/code/value = 24 bytes.
    QByteArray buf(24 * 2 + 10, '\0');
    auto put = [&](int rec, std::size_t size, std::uint16_t type, std::uint16_t code, std::int32_t value) {
      char *p = buf.data() + static_cast<qsizetype>(size) * rec;
      std::memcpy(p + size - 8, &type, 2);
      std::memcpy(p + size - 6, &code, 2);
      std::memcpy(p + size - 4, &value, 4);
    };
    put(0, 24, 3, 0x11, -1);
    put(1, 24, 1, 0x130, 1);
    std::vector<RawEvdevEvent> out;
    const auto data = reinterpret_cast<const unsigned char *>(buf.constData());
    QCOMPARE(parseInputEvents(data, static_cast<std::size_t>(buf.size()), 24, out), std::size_t(2));
    QCOMPARE(int(out[0].type), 3);
    QCOMPARE(int(out[0].code), 0x11);
    QCOMPARE(int(out[0].value), -1);
    QCOMPARE(int(out[1].type), 1);
    QCOMPARE(int(out[1].code), 0x130);
    QCOMPARE(int(out[1].value), 1);
    // 32-bit layout: 8-byte timeval, 16-byte records.
    QByteArray buf32(16, '\0');
    std::uint16_t t = 3, c = 2;
    std::int32_t v = 1023;
    std::memcpy(buf32.data() + 8, &t, 2);
    std::memcpy(buf32.data() + 10, &c, 2);
    std::memcpy(buf32.data() + 12, &v, 4);
    out.clear();
    QCOMPARE(parseInputEvents(reinterpret_cast<const unsigned char *>(buf32.constData()), 16, 16, out),
             std::size_t(1));
    QCOMPARE(int(out[0].value), 1023);
    out.clear();
    QCOMPARE(parseInputEvents(data, 23, 24, out), std::size_t(0));
    QCOMPARE(parseInputEvents(nullptr, 24, 24, out), std::size_t(0));
  }

  void gamepad_evdev_dualsense_sequence() {
    const EvdevCaps caps = makeCaps(kPadKeys, {0, 1, 2, 3, 4, 5, 0x10, 0x11}, {0, 255}, {0, 255});
    QVERIFY(looksLikeGamepad(caps));
    EvdevDecoder d = makeDecoder(0x054c, 0x0ce6, caps);
    QCOMPARE(feedAll(d, {ev(3, 0, 255), ev(3, 1, 0), ev(3, 2, 255), ev(3, 5, 128),
                         ev(1, 0x130, 1), ev(1, 0x134, 1), ev(1, 0x133, 1), ev(3, 0x11, -1), syn()}), 1);
    const GamepadState &s = d.state();
    QVERIFY(nearTo(s.lx, 1.0) && nearTo(s.ly, -1.0));
    QVERIFY(nearTo(s.lt, 1.0) && nearTo(s.rt, 0.502));
    QVERIFY(s.a && !s.b);
    QVERIFY2(s.x && s.y, "PlayStation square->X and triangle->Y");
    QVERIFY(s.dpadUp && !s.dpadDown);
    // Unchanged frame commits nothing; release clears the button.
    QCOMPARE(feedAll(d, {syn()}), 0);
    QCOMPARE(feedAll(d, {ev(1, 0x130, 0), ev(1, 0x136, 1), ev(3, 0x10, 1), ev(3, 0x11, 0), syn()}), 1);
    QVERIFY(!d.state().a && d.state().l1 && d.state().dpadRight && !d.state().dpadUp);
    // Auto-repeat never toggles a key.
    QCOMPARE(feedAll(d, {ev(1, 0x136, 2), syn()}), 0);
    QVERIFY(d.state().l1);
  }

  void gamepad_evdev_dualsense_swaps_face_buttons_only_for_sony_and_nintendo() {
    const EvdevCaps caps = makeCaps(kPadKeys, {0, 1, 2, 3, 4, 5, 0x10, 0x11}, {0, 255}, {0, 255});
    EvdevDecoder xbox = makeDecoder(0x045e, 0x0b12, caps);
    feedAll(xbox, {ev(1, 0x133, 1), syn()});
    QVERIFY(xbox.state().x && !xbox.state().y);
    EvdevDecoder pro = makeDecoder(0x057e, 0x2009, caps);
    feedAll(pro, {ev(1, 0x133, 1), syn()});
    QVERIFY(pro.state().y && !pro.state().x);
  }

  void gamepad_evdev_xbox_sequence_with_wide_trigger_range() {
    const EvdevCaps caps = makeCaps(kPadKeys, {0, 1, 2, 3, 4, 5, 0x10, 0x11}, {-32768, 32767}, {0, 1023});
    EvdevDecoder d = makeDecoder(0x045e, 0x02ea, caps);
    feedAll(d, {ev(3, 0, -32768), ev(3, 1, 32767), ev(3, 3, 16384), ev(3, 2, 1023), ev(3, 5, 512),
                ev(1, 0x137, 1), ev(1, 0x13d, 1), ev(1, 0x13b, 1), ev(1, 0x13a, 1), ev(1, 0x13c, 1), syn()});
    const GamepadState &s = d.state();
    QVERIFY(nearTo(s.lx, -1.0) && nearTo(s.ly, 1.0) && nearTo(s.rx, 0.5, 0.01));
    QVERIFY(nearTo(s.lt, 1.0) && nearTo(s.rt, 0.5, 0.01));
    QVERIFY(s.r1 && s.l3 && s.start && s.back && s.guide && !s.r3);
    // Resting position: raw 0 in a symmetric range stays neutral.
    feedAll(d, {ev(3, 0, 0), ev(3, 1, 0), ev(3, 2, 0), syn()});
    QVERIFY(nearTo(d.state().lx, 0.0, 0.001) && nearTo(d.state().lt, 0.0));
  }

  void gamepad_evdev_logitech_direct_input_profile() {
    const EvdevCaps caps = makeCaps({0x120, 0x121, 0x122, 0x123, 0x124, 0x125, 0x126, 0x127, 0x128, 0x129, 0x12a, 0x12b},
                                    {0, 1, 2, 5, 0x10, 0x11}, {0, 255}, {0, 255}, {});
    QVERIFY(looksLikeGamepad(caps));
    EvdevDecoder d = makeDecoder(0x046d, 0xc216, caps);
    feedAll(d, {ev(3, 2, 255), ev(3, 5, 0), ev(1, 0x121, 1), ev(1, 0x126, 1), ev(1, 0x129, 1), ev(1, 0x12b, 1), syn()});
    const GamepadState &s = d.state();
    QVERIFY(nearTo(s.rx, 1.0) && nearTo(s.ry, -1.0));
    QVERIFY2(s.a && s.start && s.r3 && nearTo(s.lt, 1.0) && nearTo(s.rt, 0.0), "F310 DInput layout");
  }

  void gamepad_evdev_generic_fallback_profiles() {
    // Unknown pad with standard codes: standard profile.
    const EvdevCaps std = makeCaps(kPadKeys, {0, 1, 2, 3, 4, 5, 0x10, 0x11}, {0, 255}, {0, 255});
    const GamepadProfile p = resolveProfile(0x1234, 0x5678, std);
    QCOMPARE(p.axisLT, 2);
    QCOMPARE(p.axisRX, 3);
    QCOMPARE(p.btnA, 0x130);
    // No ABS_RX/RY but ABS_Z/RZ: right stick moves to Z/RZ, triggers become buttons.
    const EvdevCaps zrz = makeCaps(kPadKeys, {0, 1, 2, 5, 0x10, 0x11}, {0, 255}, {0, 255}, {});
    const GamepadProfile q = resolveProfile(0x1234, 0x5678, zrz);
    QCOMPARE(q.axisRX, 2);
    QCOMPARE(q.axisRY, 5);
    QCOMPARE(q.axisLT, -1);
    EvdevDecoder d(q, zrz.range);
    feedAll(d, {ev(1, 0x138, 1), syn()});
    QVERIFY(nearTo(d.state().lt, 1.0));
    // D-pad as buttons (no hat axes), like hid-nintendo.
    const EvdevCaps nodpad = makeCaps({0x130, 0x131, 0x220, 0x221, 0x222, 0x223}, {0, 1, 3, 4}, {0, 255}, {0, 255});
    EvdevDecoder n = makeDecoder(0x1234, 0x5678, nodpad);
    feedAll(n, {ev(1, 0x222, 1), ev(1, 0x221, 1), syn()});
    QVERIFY(n.state().dpadLeft && n.state().dpadDown && !n.state().dpadUp);
    // Pad without BTN_SOUTH uses joydev-style button indices (old js mapping).
    const EvdevCaps legacy = makeCaps({0x120, 0x121, 0x122, 0x123, 0x124, 0x125, 0x126, 0x127, 0x128, 0x129, 0x12a},
                                      {0, 1, 3, 4}, {0, 255}, {0, 255});
    const GamepadProfile l = resolveProfile(0x1234, 0x5678, legacy);
    QCOMPARE(l.btnA, 0x120);
    QCOMPARE(l.btnR1, 0x125);
    QCOMPARE(l.btnL3, 0x129);
    QCOMPARE(l.btnR3, 0x12a);
  }

  void gamepad_looks_like_gamepad_rejects_other_devices() {
    // IMU node of a DualSense: axes but no buttons.
    QVERIFY(!looksLikeGamepad(makeCaps({}, {0, 1, 2, 3, 4, 5}, {-8192, 8191}, {-8192, 8191})));
    // Touchpad: ABS_X/Y + BTN_TOUCH.
    QVERIFY(!looksLikeGamepad(makeCaps({0x110, 0x14a}, {0, 1}, {0, 1920}, {0, 1920})));
    // Keyboard.
    QVERIFY(!looksLikeGamepad(makeCaps({30, 31, 32}, {}, {0, 0}, {0, 0})));
    // Flight stick with BTN_TRIGGER.
    QVERIFY(looksLikeGamepad(makeCaps({0x120}, {0, 1}, {0, 1023}, {0, 1023})));
  }

  void gamepad_evdev_syn_dropped_requests_resync() {
    const EvdevCaps caps = makeCaps(kPadKeys, {0, 1, 2, 3, 4, 5, 0x10, 0x11}, {0, 255}, {0, 255});
    EvdevDecoder d = makeDecoder(0x054c, 0x0ce6, caps);
    feedAll(d, {ev(1, 0x130, 1), syn()});
    QVERIFY(d.state().a);
    // Events inside a dropped frame are discarded.
    QCOMPARE(feedAll(d, {ev(0, 3, 0), ev(1, 0x130, 0), ev(1, 0x131, 1), syn()}), 0);
    QVERIFY(d.needsResync());
    QVERIFY(d.state().a && !d.state().b);
    d.setKeyState(0x130, false);
    d.setKeyState(0x131, true);
    d.clearResync();
    QVERIFY(d.commit());
    QVERIFY(!d.state().a && d.state().b);
    QCOMPARE(feedAll(d, {ev(1, 0x131, 0), syn()}), 1);
  }

  void gamepad_mapping_override_file_parsing() {
    QVector<ProfileOverride> ov;
    QString err;
    const QByteArray json = R"({"devices":[{"vid":"0x1234","pid":"5678",
      "axes":{"lx":2,"ly":"0x03","lt":-1},
      "buttons":{"a":"0x131","start":300},
      "invert":["ly"]}]})";
    QVERIFY2(parseMappingOverrides(json, &ov, &err), qPrintable(err));
    QCOMPARE(ov.size(), 1);
    QCOMPARE(int(ov[0].vid), 0x1234);
    QCOMPARE(int(ov[0].pid), 0x5678);
    const EvdevCaps caps = makeCaps(kPadKeys, {0, 1, 2, 3, 4, 5, 0x10, 0x11}, {0, 255}, {0, 255});
    const GamepadProfile p = resolveProfile(0x1234, 0x5678, caps, ov);
    QCOMPARE(p.axisLX, 2);
    QCOMPARE(p.axisLY, 3);
    QCOMPARE(p.axisLT, -1);
    QCOMPARE(p.btnA, 0x131);
    QCOMPARE(p.btnStart, 300);
    QVERIFY(p.invertLY && !p.invertLX);
    // A different device is untouched.
    QCOMPARE(resolveProfile(0x1234, 0x9999, caps, ov).axisLX, 0);
    // The override flows through the decoder (inverted left Y).
    EvdevDecoder d = makeDecoder(0x1234, 0x5678, caps, ov);
    feedAll(d, {ev(3, 3, 255), syn()});
    QVERIFY(nearTo(d.state().ly, -1.0));
    // Known pad + override keeps the built-in name.
    QCOMPARE(resolveProfile(0x054c, 0x0ce6, caps).name, QStringLiteral("Sony DualSense"));
  }

  void gamepad_mapping_override_rejects_bad_input() {
    QVector<ProfileOverride> ov;
    QString err;
    QVERIFY(!parseMappingOverrides("not json", &ov, &err));
    QVERIFY(!err.isEmpty());
    QVERIFY(!parseMappingOverrides(R"({"devices":[{"pid":"1"}]})", &ov, &err));
    QVERIFY(!parseMappingOverrides(R"({"devices":[{"vid":"1","pid":"2","axes":{"bogus":1}}]})", &ov, &err));
    QVERIFY(!parseMappingOverrides(R"({"devices":[{"vid":"1","pid":"2","buttons":{"a":"x"}}]})", &ov, &err));
    QVERIFY(!parseMappingOverrides(R"({"devices":[{"vid":"1","pid":"2","invert":["zz"]}]})", &ov, &err));
    QVERIFY(ov.isEmpty());
    QVERIFY(parseMappingOverrides(R"({"devices":[]})", &ov, &err));
  }

  void gamepad_legacy_js_event_mapping() {
    GamepadState s;
    QVERIFY(applyJsEvent(s, JsEventAxis, 0, 32767));
    QVERIFY(applyJsEvent(s, JsEventAxis, 1, -32767));
    QVERIFY(applyJsEvent(s, JsEventAxis, 2, 32767));
    QVERIFY(applyJsEvent(s, JsEventAxis, 5, -32767));
    QVERIFY(nearTo(s.lx, 1.0) && nearTo(s.ly, -1.0) && nearTo(s.lt, 1.0) && nearTo(s.rt, 0.0));
    QVERIFY(applyJsEvent(s, JsEventAxis, 6, -32767));
    QVERIFY(applyJsEvent(s, JsEventAxis, 7, 32767));
    QVERIFY(s.dpadLeft && !s.dpadRight && s.dpadDown && !s.dpadUp);
    QVERIFY(applyJsEvent(s, JsEventButton | JsEventInit, 9, 1));
    QVERIFY(applyJsEvent(s, JsEventButton, 0, 1));
    QVERIFY(s.l3 && s.a);
    QVERIFY(!applyJsEvent(s, JsEventButton, 99, 1));
    QVERIFY(!applyJsEvent(s, 0x7f, 0, 1));
  }

  void gamepad_manager_hotplug_and_dead_zone() {
    auto backend = std::make_unique<FakeBackend>();
    FakeBackend *fake = backend.get();
    GamepadManager mgr(std::move(backend));
    QCOMPARE(mgr.deviceCount(), 0);
    QCOMPARE(mgr.backendName(), QStringLiteral("fake"));
    QSignalSpy devicesSpy(&mgr, &GamepadManager::devicesChanged);
    QSignalSpy stateSpy(&mgr, &GamepadManager::stateChanged);

    GamepadSample a;
    a.info.id = "a";
    a.info.name = "Pad A";
    a.state.lx = 0.03;
    a.state.rt = 0.5;
    fake->samples.push_back(a);
    mgr.pollOnce();
    QCOMPARE(devicesSpy.count(), 1);
    QCOMPARE(mgr.deviceNames(), QStringList{"Pad A"});
    QCOMPARE(mgr.state(0).lx, 0.0);  // inside the default dead zone
    QVERIFY(mgr.state(0).rt > 0.4);
    QCOMPARE(stateSpy.count(), 1);

    mgr.pollOnce();  // no change
    QCOMPARE(devicesSpy.count(), 1);
    QCOMPARE(stateSpy.count(), 1);

    GamepadSample b = a;
    b.info.id = "b";
    b.info.name = "Pad B";
    b.state.a = true;
    fake->samples.push_back(b);
    mgr.pollOnce();
    QCOMPARE(devicesSpy.count(), 2);
    QCOMPARE(mgr.deviceCount(), 2);
    QVERIFY(mgr.state(1).a && !mgr.state(0).a);
    QVERIFY(mgr.state(7).rt == 0.0);  // out of range index

    GamepadConfig cfg;
    cfg.stickDeadZone = 0.0;
    mgr.setConfig(cfg);
    mgr.pollOnce();
    QVERIFY(mgr.state(0).lx > 0.0);

    fake->samples.clear();
    mgr.pollOnce();
    QCOMPARE(mgr.deviceCount(), 0);
    QCOMPARE(devicesSpy.count(), 3);
  }

  void system_stats_parsers() {
    namespace st = carla_studio_stats;
    qint64 ppid = 0;
    double ticks = 0;
    QVERIFY(st::parseProcStat("1234 (my (odd) name) S 77 1 1 0 -1 4194304 100 0 0 0 150 50 0 0 20 0 1 0 1 1 1", ppid, ticks));
    QCOMPARE(ppid, qint64(77));
    QCOMPARE(ticks, 200.0);                                    // utime + stime
    QVERIFY(!st::parseProcStat("garbage", ppid, ticks));
    const auto pmon = st::parseNvidiaPmon("# gpu pid type sm mem enc dec command\n    0 4242 C 37 12 - - CarlaUnreal\n    0 99 G - - - - Xorg\n");
    QCOMPARE(pmon.value(4242), 37.0);
    QVERIFY(!pmon.contains(99));
    const QString ioreg =
      "    | |   |   |     \"AppUsage\" = ({\"API\"=\"Metal\",\"accumulatedGPUTime\"=2000000000},{\"API\"=\"Metal\",\"accumulatedGPUTime\"=500000000})\n"
      "    | |   |   |     \"IOUserClientCreator\" = \"pid 431, WindowServer\"\n"
      "    | |   |   |     \"IOUserClientCreator\" = \"pid 5, idle\"\n"
      "  | |   \"model\" = \"Apple M5 Max\"\n";
    const auto gpu = st::parseIoregGpuSeconds(ioreg);
    QCOMPARE(gpu.value(431), 2.5);
    QVERIFY(!gpu.contains(5));
    QCOMPARE(st::parseIfconfigMediaMbps("en0: flags=8863<UP>\n\tmedia: autoselect (1000baseT <full-duplex>)\n"), qint64(1000));
    QCOMPARE(st::parseIfconfigMediaMbps("\tmedia: autoselect (10Gbase-T <full-duplex>)\n"), qint64(10000));
    QCOMPARE(st::parseIfconfigMediaMbps("\tmedia: autoselect (2500Base-T <full-duplex>)\n"), qint64(2500));
    QCOMPARE(st::parseIfconfigMediaMbps("\tmedia: autoselect\n\tstatus: active\n"), qint64(-1));   // Wi-Fi: no speed
    QCOMPARE(st::parseIfconfigMediaMbps("lo0: flags=8049<UP,LOOPBACK>\n"), qint64(-1));
  }

  void system_stats_process_tree_and_net() {
    namespace st = carla_studio_stats;
    auto row = [](qint64 pid, qint64 ppid, const char *name) {
      st::PsRow r; r.pid = pid; r.ppid = ppid; r.name = QString::fromLatin1(name); return r;
    };
    // 10 started 11 and 13; 11 started 12; 20 is unrelated; 30 is its own parent (launchd-like).
    const QList<st::PsRow> rows{row(10, 1, "studio"), row(11, 10, "CarlaUnreal"), row(12, 11, "ShaderCompile"),
                                row(13, 10, "python3"), row(20, 1, "other"), row(30, 30, "self")};
    const auto tree = st::processTreeBelow(10, rows);
    QCOMPARE(tree.size(), 3);
    QCOMPARE(tree[0].first.pid, qint64(11)); QCOMPARE(tree[0].second, 1);
    QCOMPARE(tree[1].first.pid, qint64(12)); QCOMPARE(tree[1].second, 2);   // depth first
    QCOMPARE(tree[2].first.pid, qint64(13)); QCOMPARE(tree[2].second, 1);
    QVERIFY(st::processTreeBelow(20, rows).isEmpty());
    QVERIFY(st::processTreeBelow(30, rows).isEmpty());                   // no loop on a self-parent

    const auto net = st::parseNettopBytes(",bytes_in,bytes_out,\nlaunchd.1,0,0,\nCarlaUnreal-Mac.Shipping.4242,1000,500,\n");
    QCOMPARE(net.value(4242).in, 1000.0);                               // the pid follows the last dot
    QCOMPARE(net.value(4242).out, 500.0);
    QCOMPARE(net.value(1).in + net.value(1).out, 0.0);
    QVERIFY(!net.contains(0));

    st::ProcessTable table;
    table.sample();
    QTest::qWait(300);
    const QList<st::PsRow> all = table.sample();
    const qint64 self = QCoreApplication::applicationPid();
    const auto me = std::find_if(all.begin(), all.end(), [&](const st::PsRow &r) { return r.pid == self; });
    QVERIFY(me != all.end());
    QVERIFY(!me->name.isEmpty());
    QVERIFY(me->rssKib > 0);

    st::ThreadTable threads;
    const QList<st::ThreadRow> mine = threads.sample(self);
    QVERIFY(!mine.isEmpty());                                             // at least the main thread
    QVERIFY(std::all_of(mine.begin(), mine.end(), [](const st::ThreadRow &t) { return t.tid != 0; }));
  }

  void carla_release_ignores_a_source_build_suffix() {
    using studio::utils::sameCarlaRelease;
    QVERIFY(sameCarlaRelease("1.0-169e5b6c7", "1.0"));      // client built from source, release simulator
    QVERIFY(sameCarlaRelease(" 1.0 ", "1.0"));
    QVERIFY(!sameCarlaRelease("0.9.16", "1.0"));
    QVERIFY(!sameCarlaRelease("", "1.0"));
  }

  void system_stats_localhost_is_the_loopback_interface() {
#ifndef Q_OS_WIN
    const carla_studio_stats::LinkSample s = carla_studio_stats::sampleLink(QStringLiteral("localhost"));
    QVERIFY(s.valid);
    QVERIFY(s.loopback);
    QVERIFY(s.iface.startsWith(QLatin1String("lo")));
    QVERIFY(s.mtu > 0);
    QCOMPARE(s.speedMbps, qint64(-1));                         // loopback has no link speed
    QVERIFY(carla_studio_stats::loopbackMbps() > 100.0);       // measured, cached: far above any NIC
#else
    QSKIP("POSIX interfaces only");
#endif
  }

  void system_stats_counts_only_the_chosen_process_tree() {
    namespace st = carla_studio_stats;
    // 10 -> 11 -> 12 is one tree, 20 is unrelated, 30 is gone from the table.
    const QHash<qint64, qint64> parentOf{{10, 1}, {11, 10}, {12, 11}, {20, 1}};
    QList<qint64> got = st::descendantsOf({10, 30}, parentOf);
    std::sort(got.begin(), got.end());
    QCOMPARE(got, (QList<qint64>{10, 11, 12}));
    QVERIFY(st::descendantsOf({}, parentOf).isEmpty());
  }

  void system_sampler_measures_a_busy_child_not_the_machine() {
    // A child that burns one core must show about one core; this test process stays near idle.
    QProcess busy;
    busy.start("/bin/sh", {"-c", "while :; do :; done"});
    QVERIFY(busy.waitForStarted(3000));
    carla_studio_stats::ProcessSampler sampler;
    (void)sampler.sample({busy.processId()});
    QTest::qWait(1500);
    const auto mine = sampler.sample({busy.processId()});
    busy.kill();                                               // the test's own tree includes its children
    busy.waitForFinished(3000);
    carla_studio_stats::ProcessSampler other;
    (void)other.sample({QCoreApplication::applicationPid()});
    QTest::qWait(1000);
    const auto self = other.sample({QCoreApplication::applicationPid()});
#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    QVERIFY(mine.valid && mine.processes >= 1);
    QVERIFY2(mine.cores > 0.6 && mine.cores < 1.6, qPrintable(QString::number(mine.cores)));
    QVERIFY2(self.cores < 0.6, qPrintable(QString::number(self.cores)));        // not the whole machine
    QVERIFY(mine.memGb > 0 && mine.memGb < 1.0);                                // a shell, not the machine's RAM
#endif
    QVERIFY(mine.gpuPct <= 100);
  }

  void build_progress_reads_ninja_and_unreal_lines() {
    namespace sw = carla_studio::setup_wizard;
    const auto ue = sw::parseBuildProgress("[2158/2839] Compile [Apple] hoa_rotator_node.cc");
    QVERIFY(ue.valid() && ue.unreal);
    QCOMPARE(ue.done, 2158);
    QCOMPARE(ue.total, 2839);
    const auto link = sw::parseBuildProgress("[2382/2839] Link [Apple] libUnrealEditor-TurnkeySupport.dylib");
    QVERIFY(link.valid() && link.unreal);
    const auto ninja = sw::parseBuildProgress("[165/309] Building CXX object LibCarla/CMakeFiles/carla-client.dir/source/carla/StringUtil.cpp.o");
    QVERIFY(ninja.valid() && !ninja.unreal);
    QVERIFY(!sw::parseBuildProgress("[setup] Building target carla-client ...").valid());
    QVERIFY(!sw::parseBuildProgress("Total time in Unreal Build Accelerator local executor: 1150.60 seconds").valid());
    QVERIFY(!sw::parseBuildProgress("[9/5] impossible").valid());                      // done past total
    QCOMPARE(sw::formatDuration(3900), QString("1h 05m"));
    QCOMPARE(sw::formatDuration(420), QString("7m"));
    QCOMPARE(sw::formatDuration(40), QString("40s"));
  }

  void setup_wizard_build_monitor_shows_progress_and_load() {
    if (QGuiApplication::platformName() == QLatin1String("minimal")) QSKIP("needs a display or the offscreen platform");
    carla_studio::setup_wizard::SetupWizardDialog dlg([](const QString &) {}, 1);
    dlg.show();
    QTest::qWait(2400);                                    // the load bars refresh once a second while it is visible
    QProgressBar *progress = nullptr;
    bool cpu = false, mem = false;
    for (QProgressBar *b : dlg.findChildren<QProgressBar *>()) {
      if (b->maximum() == 1000) progress = b;
      if (b->format() == "CPU: no build running") cpu = true;       // idle: nothing of the build to measure,
      if (b->format() == "Memory: no build running") mem = true;    // and never the whole machine's load
    }
    QVERIFY2(progress, "no progress bar");
    QCOMPARE(progress->format(), QString("Idle"));
    QVERIFY2(cpu && mem, "the load bars should say no build is running");
    // Lines from a real build: Unreal's counter drives the bar, and ninja's outer one does not take it over.
    QVERIFY(QMetaObject::invokeMethod(&dlg, "on_build_line", Q_ARG(QString, "[2158/2839] Compile [Apple] hoa_rotator_node.cc")));
    QCOMPARE(progress->format(), QString("2158 / 2839   (76.0%)"));
    QCOMPARE(progress->value(), 760);
    QVERIFY(QMetaObject::invokeMethod(&dlg, "on_build_line", Q_ARG(QString, "[7/10] cd /x/Build/Unreal && cmake -E env Build.sh")));
    QCOMPARE(progress->format(), QString("2158 / 2839   (76.0%)"));
    QVERIFY(QMetaObject::invokeMethod(&dlg, "on_build_line", Q_ARG(QString, "Result: Succeeded")));   // ordinary lines change nothing
    QCOMPARE(progress->value(), 760);
  }
  void testplans_original_protocols_preserved_and_regions_appended() {
    const QStringList euro = {
      "AEB Car-to-Car Rear (CCR)",
      "AEB Car-to-Car Front Turn-Across-Path (FTAP)",
      "AEB Vulnerable Road User (VRU) - Pedestrian",
      "AEB VRU - Cyclist",
      "AEB VRU - Powered Two-Wheeler",
      "Lane Support Systems (LSS) - LKA / LDW / ELK",
      "Speed Assist Systems (SAS)",
      "Driver State Monitoring (DSM)",
    };
    const QStringList nhtsa = {
      "FMVSS-126 - Electronic Stability Control",
      "FMVSS-127 - Automatic Emergency Braking",
      "FMVSS-208 - Occupant Crash Protection",
      "FMVSS-214 - Side Impact Protection",
      "NCAP - Frontal Crash",
      "NCAP - Side Crash (MDB / Pole)",
      "NCAP - Rollover Resistance",
      "AEB - Pedestrian (NCAP 2024+)",
    };
    const auto &regions = studio::testplans::regions();
    QVERIFY(regions.size() > 2);
    QCOMPARE(regions.at(0).id, QStringLiteral("euro-ncap"));
    QCOMPARE(regions.at(1).id, QStringLiteral("nhtsa"));
    QCOMPARE(studio::testplans::protocolNames("euro-ncap").mid(0, euro.size()), euro);
    QCOMPARE(studio::testplans::protocolNames("nhtsa").mid(0, nhtsa.size()), nhtsa);
    QSet<QString> ids;
    for (const auto &r : regions) {
      QVERIFY2(!ids.contains(r.id), "duplicate region id");
      ids.insert(r.id);
      QVERIFY2(!r.protocols.isEmpty(), "region without protocols");
      QVERIFY(r.sourceUrl.startsWith("https://"));
    }
  }

  void adas_every_protocol_is_classified() {
    namespace adas = studio::testplans::adas;
    int demos = 0, excluded = 0;
    for (const auto &region : studio::testplans::regions()) {
      for (const auto &p : region.protocols) {
        const adas::Demo d = adas::demoFor(region.id, p.name);
        QVERIFY2(d.runnable() || !d.reason.isEmpty() || false, qPrintable(region.id + " | " + p.name));
        QVERIFY2(d.reason != "Not classified yet.", qPrintable("unclassified: " + region.id + " | " + p.name));
        if (d.runnable()) ++demos; else ++excluded;
      }
    }
    QVERIFY(demos > 20);
    QVERIFY(excluded > 10);
  }

  void adas_scenarios_are_well_formed_and_referenced_ids_exist() {
    namespace adas = studio::testplans::adas;
    QSet<QString> ids;
    for (const adas::Scenario &s : adas::scenarios()) {
      QVERIFY2(!ids.contains(s.id), qPrintable("duplicate " + s.id));
      ids.insert(s.id);
      QVERIFY(s.egoKph > 0 && s.durationS > 0);
      QVERIFY2(s.route || s.script != adas::EgoScript::None || !s.actors.isEmpty(), qPrintable(s.id));
      QVERIFY2(s.route || s.straightM > 0, qPrintable(s.id));
      QVERIFY2(s.script == adas::EgoScript::None || s.actors.size() <= 1, qPrintable(s.id));
      for (const adas::ActorSpec &a : s.actors)
        if (a.motion == adas::Motion::CrossAtTtc) QVERIFY2(a.crossToM != a.lateralM, qPrintable(s.id));
    }
    for (const auto &region : studio::testplans::regions())
      for (const auto &p : region.protocols)
        for (const QString &id : adas::demoFor(region.id, p.name).scenarioIds)
          QVERIFY2(adas::scenario(id) != nullptr, qPrintable(region.id + " | " + p.name + " -> " + id));
    // Every scenario is reached from at least one protocol.
    QSet<QString> used;
    for (const auto &region : studio::testplans::regions())
      for (const auto &p : region.protocols)
        for (const QString &id : adas::demoFor(region.id, p.name).scenarioIds) used.insert(id);
    for (const adas::Scenario &s : adas::scenarios()) QVERIFY2(used.contains(s.id), qPrintable("unused " + s.id));
  }

  void adas_variants_are_complete_unique_and_honest() {
    namespace adas = studio::testplans::adas;
    QSet<QString> ids;
    int published = 0;
    for (const auto &region : studio::testplans::regions()) {
      for (const auto &p : region.protocols) {
        const adas::Demo d = adas::demoFor(region.id, p.name);
        const QList<adas::Variant> vs = adas::variantsFor(region.id, p.name);
        if (!d.runnable()) { QVERIFY(vs.isEmpty()); continue; }
        QVERIFY2(vs.size() >= d.scenarioIds.size(), qPrintable(region.id + " | " + p.name));
        for (const adas::Variant &v : vs) {
          QVERIFY2(!ids.contains(v.id), qPrintable("duplicate variant " + v.id));
          ids.insert(v.id);
          QVERIFY2(adas::scenario(v.scenarioId) != nullptr, qPrintable(v.id));
          QVERIFY2(!v.source.isEmpty(), qPrintable("no source for " + v.id));
          QVERIFY2(adas::variantById(v.id) != nullptr, qPrintable(v.id));
          if (v.published) ++published;
        }
      }
    }
    QVERIFY(ids.size() > 60);
    QVERIFY(published > 5);
  }

  void adas_apply_variant_overrides_only_what_it_names() {
    namespace adas = studio::testplans::adas;
    const adas::Scenario *base = adas::scenario("ccr-braking");
    QVERIFY(base);
    adas::Variant v;
    v.scenarioId = "ccr-braking"; v.egoKph = 60; v.gapM = 25; v.param = 4;
    const adas::Scenario s = adas::applyVariant(*base, v);
    QCOMPARE(s.egoKph, 60.0);
    QCOMPARE(s.actors.first().aheadM, 25.0);
    QCOMPARE(s.actors.first().param, 4.0);
    QCOMPARE(s.actors.first().speedKph, base->actors.first().speedKph);   // not named, so kept
    QVERIFY(s.straightM >= 25.0 + 150.0);
    adas::Variant none;
    QCOMPARE(adas::applyVariant(*base, none).egoKph, base->egoKph);
    QCOMPARE(adas::variantsFor("euro-ncap", "AEB Car-to-Car Rear (CCR)").size(), 4);
  }

  void adas_crash_tests_have_no_demo_and_adas_entries_do() {
    namespace adas = studio::testplans::adas;
    QVERIFY(!adas::demoFor("nhtsa", "NCAP - Frontal Crash").runnable());
    QVERIFY(!adas::demoFor("iihs", "Small Overlap Frontal").runnable());
    QVERIFY(adas::demoFor("euro-ncap", "AEB Car-to-Car Rear (CCR)").runnable());
    QVERIFY(adas::demoFor("unece", "R152 - Advanced Emergency Braking System (AEBS), M1/N1").runnable());
    QVERIFY(adas::demoFor("no-such-region", "x").reason == "Not classified yet.");
  }

  // ---- code generation ------------------------------------------------------------------------

  void codegen_template_engine_renders_values_sections_and_lists() {
    using studio::codegen::renderTemplate;
    const QVariantMap ctx{
      {"name", "rig"}, {"on", true}, {"off", false}, {"empty", QVariantList{}},
      {"items", QVariantList{QVariantMap{{"v", "a"}}, QVariantMap{{"v", "b"}}, QVariantMap{{"v", "c"}}}},
    };
    QCOMPARE(renderTemplate("x {{name}} y", ctx), QString("x rig y"));
    QCOMPARE(renderTemplate("{{#on}}yes{{/on}}{{#off}}no{{/off}}{{^off}}!{{/off}}", ctx), QString("yes!"));
    QCOMPARE(renderTemplate("[{{#items}}{{v}}{{^@last}},{{/@last}}{{/items}}]", ctx), QString("[a,b,c]"));
    QCOMPARE(renderTemplate("{{#items}}{{@index}}{{name}}{{/items}}", ctx), QString("0rig1rig2rig"));   // outer lookup
    QCOMPARE(renderTemplate("{{^empty}}none{{/empty}}{{missing}}", ctx), QString("none"));
    QCOMPARE(renderTemplate("{{! a comment }}ok", ctx), QString("ok"));
    // A section tag alone on its line leaves no blank line behind.
    QCOMPARE(renderTemplate("a\n  {{#items}}\n- {{v}}\n  {{/items}}\nb\n", ctx), QString("a\n- a\n- b\n- c\nb\n"));
    QString error;
    QVERIFY(renderTemplate("{{#items}} never closed", ctx, &error).isEmpty());
    QVERIFY(!error.isEmpty());
  }

  static QString sampleDbc() {
    return QStringLiteral(
      "VERSION \"\"\n"
      "BO_ 291 VehicleSpeed: 8 ECU\n"
      " SG_ Speed : 0|16@1+ (0.01,0) [0|655.35] \"km/h\" Vector__XXX\n"
      " SG_ Accel : 16|12@1- (0.01,0) [-20.48|20.47] \"m/s2\" Vector__XXX\n"
      "BO_ 2147484453 SteeringBE: 8 EPS\n"
      " SG_ Angle : 7|16@0- (0.1,0) [-3276.8|3276.7] \"deg\" Vector__XXX\n"
      " SG_ Counter : 23|4@0+ (1,0) [0|15] \"\" Vector__XXX\n"
      "CM_ SG_ 291 Speed \"comments are ignored\";\n");
  }

  void codegen_dbc_reader_reads_messages_and_signals() {
    using namespace studio::codegen;
    Dbc dbc;
    QString error;
    QVERIFY2(parseDbc(sampleDbc(), &dbc, &error), qPrintable(error));
    QCOMPARE(dbc.messages.size(), 2);
    QCOMPARE(dbc.messages[0].id, 291u);
    QVERIFY(!dbc.messages[0].extended);
    QCOMPARE(dbc.messages[1].id, 0x325u);                       // 2147484453 carries the extended-frame flag
    QVERIFY(dbc.messages[1].extended);
    const DbcSignal &accel = dbc.messages[0].sigs[1];
    QCOMPARE(accel.start, 16);
    QCOMPARE(accel.length, 12);
    QVERIFY(accel.intel && accel.isSigned);
    QCOMPARE(accel.unit, QString("m/s2"));
    QVERIFY(!dbc.messages[1].sigs[0].intel);
    // A signal that runs past the end of its message is refused.
    QVERIFY(!parseDbc("BO_ 1 M: 1 X\n SG_ S : 4|8@1+ (1,0) [0|0] \"\" X\n", &dbc, &error));
  }

  void codegen_dbc_codec_compiles_and_packs_exact_bytes() {
    using namespace studio::codegen;
    Dbc dbc;
    QString error;
    QVERIFY(parseDbc(sampleDbc(), &dbc, &error));
    const auto files = generate("dbc_codec", dbcContext(dbc, "vehicle", "sample.dbc"), QString(), &error);
    QVERIFY2(!files.isEmpty(), qPrintable(error));
    QTemporaryDir dir;
    QStringList written;
    QVERIFY2(writeFiles(files, dir.path(), &written, &error), qPrintable(error));
    QVERIFY(QFileInfo::exists(dir.filePath("vehicle_codec.h")));
    QVERIFY(QFileInfo::exists(dir.filePath("vehicle_codec.c")));
    QVERIFY(QFileInfo::exists(dir.filePath("vehicle_example.c")));

    QString compiler;
    for (const char *c : {"cc", "clang", "gcc"})
      if (compiler.isEmpty()) compiler = QStandardPaths::findExecutable(QString::fromLatin1(c));
    if (compiler.isEmpty()) QSKIP("no C compiler on PATH to build the generated codec");

    // Intel 16-bit 48.12 km/h at 0.01 -> 4812 = 0x12CC, low byte first; Intel 12-bit signed -1.0 at
    // 0.01 -> -100 = 0xF9C; Motorola 16-bit signed -1.0 at 0.1 -> 0xFFF6, high byte first;
    // Motorola 4-bit 5 from start bit 23 -> the top nibble of byte 2.
    QFile harness(dir.filePath("harness.c"));
    QVERIFY(harness.open(QIODevice::WriteOnly));
    harness.write(
      "#include \"vehicle_codec.h\"\n"
      "static int near(double a, double b) { double d = a - b; if (d < 0) d = -d; return d < 1e-6; }\n"
      "int main(void) {\n"
      "  uint8_t d[8];\n"
      "  vehicle_vehiclespeed_t s = {0}, sr;\n"
      "  vehicle_steeringbe_t a = {0}, ar;\n"
      "  s.speed = 48.12; s.accel = -1.0;\n"
      "  if (vehicle_vehiclespeed_pack(d, 8, &s) != 0) return 10;\n"
      "  if (d[0] != 0xCC || d[1] != 0x12 || d[2] != 0x9C || d[3] != 0x0F) return 11;\n"
      "  if (vehicle_vehiclespeed_unpack(d, 8, &sr) != 0 || !near(sr.speed, 48.12) || !near(sr.accel, -1.0)) return 12;\n"
      "  a.angle = -1.0; a.counter = 5;\n"
      "  if (vehicle_steeringbe_pack(d, 8, &a) != 0) return 13;\n"
      "  if (d[0] != 0xFF || d[1] != 0xF6 || d[2] != 0x50) return 14;\n"
      "  if (vehicle_steeringbe_unpack(d, 8, &ar) != 0 || !near(ar.angle, -1.0) || !near(ar.counter, 5.0)) return 15;\n"
      "  if (vehicle_vehiclespeed_pack(d, 4, &s) != -1) return 16;\n"
      "  return VEHICLE_STEERINGBE_ID == 0x325u && VEHICLE_STEERINGBE_EXTENDED == 1 ? 0 : 17;\n"
      "}\n");
    harness.close();
    for (const QStringList &program : {QStringList{"harness.c", "vehicle_codec.c"},
                                       QStringList{"vehicle_example.c", "vehicle_codec.c"}}) {
      QProcess cc;
      cc.setWorkingDirectory(dir.path());
      cc.start(compiler, QStringList{"-std=c99", "-Wall", "-Wextra", "-Werror", "-o", "prog"} + program);
      QVERIFY(cc.waitForFinished(60000));
      QVERIFY2(cc.exitCode() == 0, cc.readAllStandardError().constData());
      QProcess run;
      run.start(dir.filePath("prog"), QStringList{});
      QVERIFY(run.waitForFinished(30000));
      QCOMPARE(run.exitCode(), 0);
    }
  }

  void codegen_sensor_rig_writes_python_cpp_and_ros_files() {
    using namespace studio::codegen;
    Rig rig;
    RigSensor cam{"camera_front_1", "RGB", "sensor.camera.rgb", 1.9, 0.0, 1.35, 0.0, -2.0, 0.0,
                  {{"image_size_x", "800"}, {"fov", "90"}}};
    RigSensor left{"fisheye_left_3", "Fisheye", "sensor.camera.rgb", 0.35, -1.18, 1.36, 0.0, 0.0, -90.0,
                   {{"fov", "120"}}};
    rig.sensors = {cam, left};
    QString error;
    Rig back;
    QVERIFY2(rigFromJson(rigToJson(rig), &back, &error), qPrintable(error));
    QCOMPARE(back.sensors.size(), 2);
    QCOMPARE(back.sensors[1].yaw, -90.0);

    const auto files = generate("sensor_rig", rigContext(rig), QString(), &error);
    QVERIFY2(!files.isEmpty(), qPrintable(error));
    QTemporaryDir dir;
    QVERIFY(writeFiles(files, dir.path(), nullptr, &error));
    QFile py(dir.filePath("spawn_sensors.py"));
    QVERIFY(py.open(QIODevice::ReadOnly));
    const QString pyText = QString::fromUtf8(py.readAll());
    QVERIFY(pyText.contains("\"blueprint\": \"sensor.camera.rgb\""));
    QVERIFY(pyText.contains("\"image_size_x\": \"800\""));
    QVERIFY(pyText.contains("\"location\": (0.35, -1.18, 1.36)"));
    QFile cpp(dir.filePath("spawn_sensors.cpp"));
    QVERIFY(cpp.open(QIODevice::ReadOnly));
    QVERIFY(QString::fromUtf8(cpp.readAll()).contains("cg::Rotation( 0.0f, -90.0f, 0.0f )"));

    // objects.json is valid JSON, in ROS axes (y and yaw change sign).
    QFile ros(dir.filePath("objects.json"));
    QVERIFY(ros.open(QIODevice::ReadOnly));
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(ros.readAll(), &perr);
    QVERIFY2(perr.error == QJsonParseError::NoError, qPrintable(perr.errorString()));
    const QJsonArray sensors = doc.object().value("objects").toArray().at(0).toObject().value("sensors").toArray();
    QCOMPARE(sensors.size(), 2);
    QCOMPARE(sensors.at(1).toObject().value("spawn_point").toObject().value("y").toDouble(), 1.18);
    QCOMPARE(sensors.at(1).toObject().value("spawn_point").toObject().value("yaw").toDouble(), 90.0);

    const QString python = QStandardPaths::findExecutable("python3");
    if (!python.isEmpty()) {
      QProcess check;
      check.start(python, {"-m", "py_compile", dir.filePath("spawn_sensors.py")});
      QVERIFY(check.waitForFinished(30000));
      QVERIFY2(check.exitCode() == 0, check.readAllStandardError().constData());
    }
  }

  void codegen_user_templates_replace_and_extend_the_built_in_ones() {
    using namespace studio::codegen;
    QTemporaryDir dir;
    QStringList written;
    QString error;
    QVERIFY(exportTemplates(dir.path(), &written, &error));
    QVERIFY(QFileInfo::exists(dir.filePath("sensor_rig/spawn_sensors.py")));
    QVERIFY(QFileInfo::exists(dir.filePath("dbc_codec/{{base}}_codec.h")));
    // An edited template wins, an added one is rendered too, and exporting again keeps the edit.
    QFile edited(dir.filePath("sensor_rig/spawn_sensors.py"));
    QVERIFY(edited.open(QIODevice::WriteOnly | QIODevice::Truncate));
    edited.write("# my rig: {{sensor_count}} sensors\n");
    edited.close();
    QFile added(dir.filePath("sensor_rig/ids.txt"));
    QVERIFY(added.open(QIODevice::WriteOnly));
    added.write("{{#sensors}}{{id}}\n{{/sensors}}");
    added.close();
    QStringList again;
    QVERIFY(exportTemplates(dir.path(), &again, &error));
    QVERIFY(!again.contains(dir.filePath("sensor_rig/spawn_sensors.py")));
    Rig rig;
    rig.sensors = {RigSensor{"a", "RGB", "sensor.camera.rgb", 0, 0, 0, 0, 0, 0, {}}};
    const auto files = generate("sensor_rig", rigContext(rig), dir.path(), &error);
    QMap<QString, QString> byName;
    for (const auto &f : files) byName.insert(f.path, f.content);
    QCOMPARE(byName.value("spawn_sensors.py"), QString("# my rig: 1 sensors\n"));
    QCOMPARE(byName.value("ids.txt"), QString("a\n"));
    QVERIFY(byName.contains("objects.json"));   // not edited: the built-in template
  }
};

QTEST_MAIN(CarlaStudioAppTest)
#include "carla_studio_app_test.moc"
