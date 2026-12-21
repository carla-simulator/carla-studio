// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include <QApplication>
#include <QSurfaceFormat>
#include <QColor>
#include <QThread>
#include <QDockWidget>
#include <QIcon>
#include <QLibrary>
#include <QMainWindow>
#include <QEventLoop>
#include <QStackedWidget>
#include <QVariantAnimation>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QListWidget>
#include <QTextEdit>
#include <QCheckBox>
#include <QGroupBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QProgressBar>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QRadioButton>
#include <QFormLayout>
#include <QTimer>
#include <QProcess>
#include <QToolButton>
#include <QMenu>
#include <QAction>
#include <QMenuBar>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QScreen>
#include <QShortcut>
#include <QPointer>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QFrame>
#include <QMap>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QActionGroup>
#include <QFileDialog>
#include <QMessageBox>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTextBrowser>
#include <QRegularExpression>
#include <QMimeData>
#include <QDrag>
#include <QTextStream>
#include <QStandardItemModel>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QSettings>
#include "integrations/auth/github_auth.h"
#include <chrono>
#include <thread>
#include <atomic>
#include <QPalette>
#include <QPointer>
#include <QStyleFactory>
#include <QStyleHints>
#include <QImage>
#include <QPixmap>
#include <QMetaObject>
#include <QEvent>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QFontDatabase>
#include <QTextCursor>
#include <QTime>
#include <QDateTime>
#include <QStorageInfo>
#include <QDesktopServices>
#include <QUrl>
#include <QXmlStreamReader>
#include <QUrlQuery>
#include <QSysInfo>
#include <QMouseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QClipboard>
#include <QProcessEnvironment>
#include <QTcpSocket>
#include <QToolButton>
#include <QStyledItemDelegate>
#include <QButtonGroup>
#include <QRegion>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QGraphicsLineItem>
#include <QGraphicsEllipseItem>
#include <QSlider>
#include <vector>
#include <algorithm>
#include <numeric>
#include <random>
#include <array>
#include <cmath>
#include <iostream>
#include <streambuf>
#include <string>
#include <functional>
#include <tuple>
#include <cstdlib>
#include <QStandardPaths>
#include <QColorDialog>
#include <QtMath>
#include <cstdio>
#include <typeinfo>
#include <exception>
#include <csignal>
#include <cerrno>
#include <cstring>
#ifndef Q_OS_WIN
#include <pthread.h>
#include <execinfo.h>
#include <fcntl.h>
#include <poll.h>
#include <netdb.h>
#endif
#include <QElapsedTimer>
#include <QStyleHints>
#include <atomic>

// ── SparklineWidget ──────────────────────────────────────────────────────────
// Lightweight read-only history chart. No Q_OBJECT — pure paintEvent override.
// Runs a callback whenever the watched widget is resized (to keep a child pinned to a corner).
class ResizeFollower : public QObject {
public:
    ResizeFollower(std::function<void()> onResize, QObject *parent)
        : QObject(parent), m_onResize(std::move(onResize)) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        switch (event->type()) {
        case QEvent::Resize: case QEvent::Move: case QEvent::Show: case QEvent::Hide:
        case QEvent::WindowStateChange:
            m_onResize();
            break;
        default:
            break;
        }
        return QObject::eventFilter(watched, event);
    }

private:
    std::function<void()> m_onResize;
};

static QRgb bilinearRgb(const QImage &img, double u, double v) {
  const int w = img.width();
  const int h = img.height();
  if (w <= 1 || h <= 1) return qRgb(0, 0, 0);
  if (u < 0.0 || v < 0.0 || u >= double(w - 1) || v >= double(h - 1))
    return qRgb(0, 0, 0);

  const int x0 = int(std::floor(u));
  const int y0 = int(std::floor(v));
  const int x1 = x0 + 1;
  const int y1 = y0 + 1;
  const double ax = u - x0;
  const double ay = v - y0;

  const QRgb p00 = img.pixel(x0, y0);
  const QRgb p10 = img.pixel(x1, y0);
  const QRgb p01 = img.pixel(x0, y1);
  const QRgb p11 = img.pixel(x1, y1);

  auto lerp = [](double a, double b, double t) { return a + (b - a) * t; };
  const double r0 = lerp(qRed(p00),   qRed(p10),   ax);
  const double r1 = lerp(qRed(p01),   qRed(p11),   ax);
  const double g0 = lerp(qGreen(p00), qGreen(p10), ax);
  const double g1 = lerp(qGreen(p01), qGreen(p11), ax);
  const double b0 = lerp(qBlue(p00),  qBlue(p10),  ax);
  const double b1 = lerp(qBlue(p01),  qBlue(p11),  ax);

  const int r = int(std::clamp(lerp(r0, r1, ay), 0.0, 255.0));
  const int g = int(std::clamp(lerp(g0, g1, ay), 0.0, 255.0));
  const int b = int(std::clamp(lerp(b0, b1, ay), 0.0, 255.0));
  return qRgb(r, g, b);
}

// The fisheye look every preview of a fisheye sensor uses (tiles and Assembly's Quick preview):
// a Kannala-Brandt remap of a rectilinear frame taken at sourceFovDeg.
[[maybe_unused]] static QImage applyKannalaBrandt(const QImage &src, double sourceFovDeg) {
  const int w = src.width();
  const int h = src.height();
  if (w <= 2 || h <= 2) return src;

  QImage out(w, h, QImage::Format_RGB888);
  out.fill(QColor(0, 0, 0));

  const double cx = (w - 1) * 0.5;
  const double cy = (h - 1) * 0.5;
  const double rad = std::min(cx, cy) * 0.98;

  // Kannala-Brandt odd polynomial coefficients (k1..k4).
  // Tuned to produce visually plausible automotive fisheye behavior.
  const double k1 = 0.12;
  const double k2 = 0.03;
  const double k3 = 0.005;
  const double k4 = 0.0005;

  const double srcFov = std::clamp(sourceFovDeg, 60.0, 170.0) * M_PI / 180.0;
  const double thetaMax = srcFov * 0.5;
  const auto kbPoly = [&](double th) {
    const double th2 = th * th;
    const double th3 = th * th2;
    const double th5 = th3 * th2;
    const double th7 = th5 * th2;
    const double th9 = th7 * th2;
    return th + k1 * th3 + k2 * th5 + k3 * th7 + k4 * th9;
  };
  const auto kbDeriv = [&](double th) {
    const double th2 = th * th;
    const double th4 = th2 * th2;
    const double th6 = th4 * th2;
    const double th8 = th6 * th2;
    return 1.0 + 3.0 * k1 * th2 + 5.0 * k2 * th4 + 7.0 * k3 * th6 + 9.0 * k4 * th8;
  };

  const double rMax = kbPoly(thetaMax);
  const double srcTanMax = std::tan(thetaMax);
  const double eps = 1e-9;

  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const double nx = (x - cx) / rad;
      const double ny = (y - cy) / rad;
      const double rdNorm = std::sqrt(nx * nx + ny * ny);
      if (rdNorm > 1.0) continue;

      const double targetR = rdNorm * rMax;
      double theta = rdNorm * thetaMax;
      // Newton solve: kbPoly(theta) = targetR.
      for (int i = 0; i < 6; ++i) {
        const double f = kbPoly(theta) - targetR;
        const double d = std::max(kbDeriv(theta), eps);
        theta -= f / d;
        theta = std::clamp(theta, 0.0, thetaMax);
      }

      const double phi = std::atan2(ny, nx);
      const double tanTheta = std::tan(theta);
      const double uxNorm = (tanTheta / std::max(srcTanMax, eps)) * std::cos(phi);
      const double uyNorm = (tanTheta / std::max(srcTanMax, eps)) * std::sin(phi);

      const double u = cx + uxNorm * cx;
      const double v = cy + uyNorm * cy;
      out.setPixel(x, y, bilinearRgb(src, u, v));
    }
  }
  return out;
}

// A 12-sensor ultrasonic park-assist ring as production cars carry it: six in each bumper (two
// side-facing at the corners, two angled, two straight), in the Vehicle Center frame (x forward,
// y right, metres; yaw in degrees, 0 = forward, 90 = right).
// Sensor Characteristics: the CARLA blueprint attributes each Sense sensor exposes, with CARLA's
// defaults. Assembly shows one field per attribute, saves the values per sensor, and its Quick preview
// spawns the sensor with them.
struct SensorAttrSpec {
  const char *name;
  char type;        // 'i' integer, 'd' decimal, 'b' on/off
  double def, min, max;
  int decimals;
  const char *tip;
};

static QList<SensorAttrSpec> sensorAttributeSpecs(const QString &sensor) {
  const QList<SensorAttrSpec> image = {
    {"image_size_x", 'i', 800, 64, 8192, 0, "Image width in pixels."},
    {"image_size_y", 'i', 600, 64, 8192, 0, "Image height in pixels."},
    {"fov", 'd', 90, 1, 179, 1, "Horizontal field of view in degrees."},
    {"sensor_tick", 'd', 0, 0, 10, 3, "Seconds between captures; 0 captures every simulation frame."},
  };
  const QList<SensorAttrSpec> lens = {
    {"lens_k", 'd', -1.0, -100, 100, 3, "Lens radial distortion, second order."},
    {"lens_kcube", 'd', 0.0, -100, 100, 3, "Lens radial distortion, fourth order."},
    {"lens_x_size", 'd', 0.08, 0, 1, 3, "Lens size along x."},
    {"lens_y_size", 'd', 0.08, 0, 1, 3, "Lens size along y."},
    {"lens_circle_falloff", 'd', 5.0, 0, 10, 2, "Vignette fall-off."},
    {"lens_circle_multiplier", 'd', 0.0, 0, 10, 2, "Vignette strength."},
  };
  const QList<SensorAttrSpec> exposure = {
    {"shutter_speed", 'd', 200, 1, 10000, 1, "1 / seconds; higher freezes motion."},
    {"iso", 'd', 100, 1, 25600, 0, "Sensor sensitivity."},
    {"fstop", 'd', 1.4, 0.5, 32, 2, "Aperture; lower lets in more light and blurs depth."},
    {"gamma", 'd', 2.2, 0.5, 5, 2, "Target gamma."},
    {"exposure_compensation", 'd', 0.0, -10, 10, 2, "Exposure bias in stops."},
    {"motion_blur_intensity", 'd', 0.45, 0, 1, 2, "Motion blur strength."},
    {"bloom_intensity", 'd', 0.675, 0, 10, 3, "Bloom strength."},
    {"lens_flare_intensity", 'd', 0.1, 0, 10, 2, "Lens flare strength."},
    {"chromatic_aberration_intensity", 'd', 0.0, 0, 5, 2, "Colour fringing strength."},
    {"chromatic_aberration_offset", 'd', 0.0, 0, 1, 2, "Colour fringing offset from the centre."},
  };
  const QList<SensorAttrSpec> radar = {
    {"horizontal_fov", 'd', 30, 1, 180, 1, "Horizontal field of view in degrees."},
    {"vertical_fov", 'd', 30, 1, 180, 1, "Vertical field of view in degrees."},
    {"range", 'd', 100, 1, 1000, 1, "Maximum distance in metres."},
    {"points_per_second", 'i', 1500, 1, 1000000, 0, "Detections per second over the whole field of view."},
    {"sensor_tick", 'd', 0, 0, 10, 3, "Seconds between measurements; 0 is every frame."},
  };
  const QList<SensorAttrSpec> lidarCore = {
    {"channels", 'i', 32, 1, 256, 0, "Number of lasers (rows)."},
    {"range", 'd', 10, 1, 1000, 1, "Maximum distance in metres."},
    {"points_per_second", 'i', 56000, 1, 5000000, 0, "Points per second over all lasers."},
    {"rotation_frequency", 'd', 10, 0.1, 200, 1, "Turns per second."},
    {"upper_fov", 'd', 10, -90, 90, 1, "Angle of the highest laser, degrees."},
    {"lower_fov", 'd', -30, -90, 90, 1, "Angle of the lowest laser, degrees."},
    {"horizontal_fov", 'd', 360, 0, 360, 1, "Horizontal coverage in degrees."},
    {"sensor_tick", 'd', 0, 0, 10, 3, "Seconds between measurements; 0 is every frame."},
  };
  const QList<SensorAttrSpec> lidarIntensity = {
    {"atmosphere_attenuation_rate", 'd', 0.004, 0, 1, 4, "Intensity lost per metre."},
    {"dropoff_general_rate", 'd', 0.45, 0, 1, 2, "Share of points dropped at random."},
    {"dropoff_intensity_limit", 'd', 0.8, 0, 1, 2, "Intensity above which no point is dropped."},
    {"dropoff_zero_intensity", 'd', 0.4, 0, 1, 2, "Chance of dropping a point with zero intensity."},
    {"noise_stddev", 'd', 0.0, 0, 10, 3, "Range noise (standard deviation, metres)."},
  };
  auto join = [](std::initializer_list<QList<SensorAttrSpec>> parts) {
    QList<SensorAttrSpec> out;
    for (const auto &p : parts) out += p;
    return out;
  };
  if (sensor == "RGB" || sensor == "Camera Cabin" || sensor == "RT Lens") return join({image, exposure, lens});
  if (sensor == "Fisheye") {
    QList<SensorAttrSpec> f = join({image, exposure, lens});
    for (auto &a : f) if (QLatin1String(a.name) == QLatin1String("fov")) a.def = 120;
    return f;
  }
  if (sensor == "Depth" || sensor == "Semantic Seg" || sensor == "Instance Seg") return join({image, lens});
  if (sensor == "Optical Flow") return image;
  if (sensor == "DVS") return join({image, {
    {"positive_threshold", 'd', 0.3, 0, 10, 3, "Brightness rise that fires a positive event."},
    {"negative_threshold", 'd', 0.3, 0, 10, 3, "Brightness fall that fires a negative event."},
    {"sigma_positive_threshold", 'd', 0.0, 0, 10, 3, "Noise on the positive threshold."},
    {"sigma_negative_threshold", 'd', 0.0, 0, 10, 3, "Noise on the negative threshold."},
    {"refractory_period_ns", 'i', 0, 0, 100000000, 0, "Dead time of a pixel after an event, ns."},
    {"use_log", 'b', 1, 0, 1, 0, "Work on log intensity."},
    {"log_eps", 'd', 0.001, 0, 1, 4, "Offset added before the log."},
  }});
  if (sensor == "Front" || sensor == "Rear") return radar;
  if (sensor == "Long-Range") {
    QList<SensorAttrSpec> r = radar;
    for (auto &a : r) {
      if (QLatin1String(a.name) == QLatin1String("range")) a.def = 250;
      if (QLatin1String(a.name) == QLatin1String("horizontal_fov")) a.def = 18;
      if (QLatin1String(a.name) == QLatin1String("vertical_fov")) a.def = 10;
      if (QLatin1String(a.name) == QLatin1String("points_per_second")) a.def = 2500;
    }
    return r;
  }
  if (sensor == "Ray Cast" || sensor == "HSS Lidar") return join({lidarCore, lidarIntensity});
  if (sensor == "Roof 360") {
    QList<SensorAttrSpec> r = join({lidarCore, lidarIntensity});
    for (auto &a : r) {
      if (QLatin1String(a.name) == QLatin1String("channels")) a.def = 64;
      if (QLatin1String(a.name) == QLatin1String("range")) a.def = 120;
      if (QLatin1String(a.name) == QLatin1String("points_per_second")) a.def = 1300000;
      if (QLatin1String(a.name) == QLatin1String("upper_fov")) a.def = 2;
      if (QLatin1String(a.name) == QLatin1String("lower_fov")) a.def = -24.8;
    }
    return r;
  }
  if (sensor == "Semantic") return lidarCore;
  if (sensor == "GNSS") return {
    {"noise_lat_stddev", 'd', 0, 0, 100, 6, "Latitude noise (standard deviation, degrees)."},
    {"noise_lon_stddev", 'd', 0, 0, 100, 6, "Longitude noise (standard deviation, degrees)."},
    {"noise_alt_stddev", 'd', 0, 0, 100, 3, "Altitude noise (standard deviation, metres)."},
    {"noise_lat_bias", 'd', 0, -100, 100, 6, "Constant latitude offset, degrees."},
    {"noise_lon_bias", 'd', 0, -100, 100, 6, "Constant longitude offset, degrees."},
    {"noise_alt_bias", 'd', 0, -100, 100, 3, "Constant altitude offset, metres."},
    {"noise_seed", 'i', 0, 0, 1000000, 0, "Seed for the noise."},
    {"sensor_tick", 'd', 0, 0, 10, 3, "Seconds between measurements; 0 is every frame."},
  };
  if (sensor == "IMU") return {
    {"noise_accel_stddev_x", 'd', 0, 0, 100, 4, "Accelerometer noise along x, m/s²."},
    {"noise_accel_stddev_y", 'd', 0, 0, 100, 4, "Accelerometer noise along y, m/s²."},
    {"noise_accel_stddev_z", 'd', 0, 0, 100, 4, "Accelerometer noise along z, m/s²."},
    {"noise_gyro_stddev_x", 'd', 0, 0, 100, 4, "Gyroscope noise about x, rad/s."},
    {"noise_gyro_stddev_y", 'd', 0, 0, 100, 4, "Gyroscope noise about y, rad/s."},
    {"noise_gyro_stddev_z", 'd', 0, 0, 100, 4, "Gyroscope noise about z, rad/s."},
    {"noise_gyro_bias_x", 'd', 0, -100, 100, 4, "Gyroscope offset about x, rad/s."},
    {"noise_gyro_bias_y", 'd', 0, -100, 100, 4, "Gyroscope offset about y, rad/s."},
    {"noise_gyro_bias_z", 'd', 0, -100, 100, 4, "Gyroscope offset about z, rad/s."},
    {"noise_seed", 'i', 0, 0, 1000000, 0, "Seed for the noise."},
    {"sensor_tick", 'd', 0, 0, 10, 3, "Seconds between measurements; 0 is every frame."},
  };
  if (sensor == "Obstacle") return {
    {"distance", 'd', 5.0, 0.1, 100, 2, "How far ahead it looks, metres."},
    {"hit_radius", 'd', 0.5, 0.01, 10, 2, "Radius of the probe, metres."},
    {"only_dynamics", 'b', 0, 0, 1, 0, "Report moving actors only."},
    {"debug_linetrace", 'b', 0, 0, 1, 0, "Draw the probe in the simulator."},
    {"sensor_tick", 'd', 0, 0, 10, 3, "Seconds between checks; 0 is every frame."},
  };
  if (sensor == "Sonar") return {
    {"distance", 'd', 4.5, 0.1, 20, 2, "Ultrasonic range, metres (park sensors reach about 4.5 m)."},
    {"hit_radius", 'd', 0.25, 0.01, 5, 2, "Width of the beam, metres."},
    {"only_dynamics", 'b', 0, 0, 1, 0, "Report moving actors only."},
    {"debug_linetrace", 'b', 0, 0, 1, 0, "Draw the beam in the simulator."},
    {"sensor_tick", 'd', 0.1, 0, 10, 3, "Seconds between pings."},
  };
  return {};   // Collision and Lane Invasion take no attributes
}

// The Sense sensor a preview tile belongs to (its Sensor Characteristics apply to the tile); empty for
// the ego views, which are not sensors of the rig.
[[maybe_unused]] static QString senseSensorForTile(const QString &tile) {
  if (tile.startsWith(QLatin1String("Camera ")) && tile != QLatin1String("Camera Cabin")) return QStringLiteral("RGB");
  if (tile.startsWith(QLatin1String("Fisheye"))) return QStringLiteral("Fisheye");
  if (tile.startsWith(QLatin1String("Sonar")) || tile == QLatin1String("Ultrasonic Ring")) return QStringLiteral("Sonar");
  if (tile == QLatin1String("Radar Rear")) return QStringLiteral("Rear");
  if (tile.startsWith(QLatin1String("Radar "))) return QStringLiteral("Front");
  if (tile.startsWith(QLatin1String("Ego "))) return {};
  return tile;   // RGB, Depth, Front, Long-Range, Ray Cast, GNSS, ... share their Sense name
}

// An angle in degrees as the 0-360 rotation fields show it: -90 is 270, not 0.
static double wrapDeg360(double deg) { const double w = std::fmod(deg, 360.0); return w < 0.0 ? w + 360.0 : w; }

struct UltrasonicSpot { const char *name; double x, y, yaw; };
static const UltrasonicSpot kUltrasonic12[12] = {
  {"Front side left",    2.20, -0.86,  -80.0}, {"Front corner left",  2.40, -0.58, -40.0},
  {"Front centre left",  2.48, -0.20,   -6.0}, {"Front centre right", 2.48,  0.20,   6.0},
  {"Front corner right", 2.40,  0.58,   40.0}, {"Front side right",   2.20,  0.86,  80.0},
  {"Rear side left",    -2.20, -0.86, -100.0}, {"Rear corner left",  -2.40, -0.58, -140.0},
  {"Rear centre left",  -2.48, -0.20, -174.0}, {"Rear centre right", -2.48,  0.20,  174.0},
  {"Rear corner right", -2.40,  0.58,  140.0}, {"Rear side right",   -2.20,  0.86,  100.0},
};
[[maybe_unused]] static constexpr double kUltrasonicRangeM = 4.5;


// Runs a callback instead of closing a window: a detached preview tile goes back to the grid.
class CloseInterceptor : public QObject {
public:
    CloseInterceptor(std::function<void()> onClose, QObject *parent)
        : QObject(parent), m_onClose(std::move(onClose)) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() != QEvent::Close || !watched->isWidgetType()
            || !static_cast<QWidget *>(watched)->isWindow())
            return QObject::eventFilter(watched, event);
        event->ignore();
        m_onClose();
        return true;
    }

private:
    std::function<void()> m_onClose;
};

class SparklineWidget : public QWidget {
public:
    explicit SparklineWidget(int maxSamples = 90, QWidget *parent = nullptr)
        : QWidget(parent), m_max(maxSamples) {
        setMinimumHeight(38);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setAttribute(Qt::WA_TranslucentBackground);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QStringLiteral("Click to show the graph"));
    }

    // Off until clicked: an off graph records nothing and shows a faint line; a click turns it on
    // (it starts from that moment) or off again.
    bool graphOn() const { return m_on; }

    void addSample(double pct) {
        if (!m_on) return;
        m_data.append(std::clamp(pct, 0.0, 800.0));
        if (m_data.size() > m_max) m_data.removeFirst();
        update();
    }

    void setColor(const QColor &c) { m_color = c; update(); }
    double last() const { return m_data.isEmpty() ? 0.0 : m_data.last(); }

protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton) return QWidget::mousePressEvent(e);
        m_on = !m_on;
        m_data.clear();
        setToolTip(m_on ? QStringLiteral("Click to hide the graph") : QStringLiteral("Click to show the graph"));
        update();
    }

    void paintEvent(QPaintEvent *) override {
        const int n = static_cast<int>(m_data.size());
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const double W = width();
        const double H = height();

        if (!m_on) {
            p.setPen(QPen(QColor(128, 128, 128, 90), 1, Qt::DashLine));
            p.drawLine(QPointF(0, H * 0.75), QPointF(W, H * 0.75));
            return;
        }
        if (n < 2) {
            p.setPen(QPen(m_color.darker(160), 1, Qt::DashLine));
            p.drawLine(QPointF(0, H * 0.75), QPointF(W, H * 0.75));
            return;
        }

        const double maxVal = std::max(100.0,
            *std::max_element(m_data.begin(), m_data.end()));

        QPolygonF poly;
        poly.reserve(n);
        for (int i = 0; i < n; ++i) {
            poly << QPointF(i * W / (n - 1),
                            H - (m_data[i] / maxVal) * H * 0.88 - H * 0.06);
        }

        // Filled gradient area
        QPolygonF fill = poly;
        fill.prepend(QPointF(0, H));
        fill.append(QPointF(W, H));
        QLinearGradient grad(0, 0, 0, H);
        QColor top = m_color; top.setAlpha(70);
        QColor bot = m_color; bot.setAlpha(5);
        grad.setColorAt(0, top);
        grad.setColorAt(1, bot);
        p.setBrush(grad);
        p.setPen(Qt::NoPen);
        p.drawPolygon(fill);

        // Stroke
        QPen pen(m_color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setBrush(Qt::NoBrush);
        p.setPen(pen);
        p.drawPolyline(poly);

        // Terminal dot
        p.setBrush(m_color);
        p.setPen(QPen(Qt::white, 1));
        p.drawEllipse(poly.last(), 3, 3);
    }

private:
    QVector<double> m_data;
    bool m_on = false;
    QColor          m_color{0x21, 0x96, 0xF3};
    int             m_max;
};
// ─────────────────────────────────────────────────────────────────────────────

class DraggablePreviewTile : public QGroupBox {
public:
  explicit DraggablePreviewTile(const QString &title, QWidget *parent = nullptr)
    : QGroupBox(title, parent), m_share(new QLabel(this)) {
    // This preview's share of the link, at the right end of the title line, opposite the name.
    m_share->setStyleSheet("QLabel { font-size: 10px; color: palette(mid); background: palette(window); padding: 0 3px; }");
    m_share->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_share->hide();
    setAcceptDrops(true);
    setCursor(Qt::OpenHandCursor);
  }

  void setTileName(const QString &name) { m_tileName = name; }
  void setShareText(const QString &text) {
    m_share->setText(text);
    m_share->setVisible(!text.isEmpty());
    placeShare();
  }
  QString tileName() const { return m_tileName; }

  void startTileDrag() {
    if (m_tileName.isEmpty()) return;
    auto *mime = new QMimeData();
    mime->setData("application/x-carla-preview-tile", m_tileName.toUtf8());
    auto *drag = new QDrag(this);
    drag->setMimeData(mime);
    drag->exec(Qt::MoveAction);
  }

  std::function<void(const QString &, const QString &)> onTileDropped;

protected:
  void mousePressEvent(QMouseEvent *event) override {
    if (event && event->button() == Qt::LeftButton) {
      m_dragStartPos = event->pos();
      setCursor(Qt::ClosedHandCursor);
    }
    QGroupBox::mousePressEvent(event);
  }

  void mouseReleaseEvent(QMouseEvent *event) override {
    setCursor(Qt::OpenHandCursor);
    QGroupBox::mouseReleaseEvent(event);
  }

  void mouseMoveEvent(QMouseEvent *event) override {
    if (!event || !(event->buttons() & Qt::LeftButton)) {
      QGroupBox::mouseMoveEvent(event);
      return;
    }
    if ((event->pos() - m_dragStartPos).manhattanLength() < QApplication::startDragDistance()) {
      QGroupBox::mouseMoveEvent(event);
      return;
    }
    startTileDrag();
    QGroupBox::mouseMoveEvent(event);
  }

  void dragEnterEvent(QDragEnterEvent *event) override {
    if (!event) return;
    if (event->mimeData() && event->mimeData()->hasFormat("application/x-carla-preview-tile")) {
      event->acceptProposedAction();
    }
  }

  void dragMoveEvent(QDragMoveEvent *event) override {
    if (!event) return;
    if (event->mimeData() && event->mimeData()->hasFormat("application/x-carla-preview-tile")) {
      event->acceptProposedAction();
    }
  }

  void dropEvent(QDropEvent *event) override {
    if (!event || !event->mimeData() ||
      !event->mimeData()->hasFormat("application/x-carla-preview-tile")) {
      return;
    }
    const QString src = QString::fromUtf8(event->mimeData()->data("application/x-carla-preview-tile"));
    if (!src.isEmpty() && !m_tileName.isEmpty() && src != m_tileName && onTileDropped) {
      onTileDropped(src, m_tileName);
    }
    event->acceptProposedAction();
  }

protected:
  void resizeEvent(QResizeEvent *event) override {
    QGroupBox::resizeEvent(event);
    placeShare();
  }

private:
  void placeShare() {
    if (!m_share->isVisible()) return;
    m_share->adjustSize();
    const int h = fontMetrics().height();
    m_share->setGeometry(width() - m_share->width() - 8, 0, m_share->width(), h);
    m_share->raise();
  }

  QLabel *m_share;
  QString m_tileName;
  QPoint m_dragStartPos;
};

#if defined(Q_OS_LINUX) || defined(__linux__)
#include <execinfo.h>
#include <fcntl.h>
#include <csignal>
#include <ctime>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

#if defined(__APPLE__)
#include <ctime>
#include <execinfo.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#include "utils/platform_proc.h"
#include "input/gamepad.h"

#ifdef CARLA_STUDIO_WITH_LIBCARLA
#include <carla/Version.h>
#include <carla/client/Client.h>
#include <carla/client/World.h>
#include <carla/client/BlueprintLibrary.h>
#include <carla/client/ActorList.h>
#include <carla/client/Sensor.h>
#include <carla/client/Vehicle.h>
#include <carla/client/Walker.h>
#include <carla/client/WalkerAIController.h>
#include <carla/client/Map.h>
#include <carla/sensor/data/Image.h>
#include <carla/sensor/data/LidarMeasurement.h>
#include <carla/sensor/data/SemanticLidarMeasurement.h>
#include <carla/sensor/data/RadarMeasurement.h>
#include <carla/sensor/data/GnssMeasurement.h>
#include <carla/sensor/data/IMUMeasurement.h>
#include <carla/sensor/data/DVSEventArray.h>
#include <carla/sensor/data/CollisionEvent.h>
#include <carla/sensor/data/LaneInvasionEvent.h>
#include <carla/sensor/data/ObstacleDetectionEvent.h>
#include <carla/client/DebugHelper.h>
#include <carla/geom/Transform.h>
#include <carla/geom/Location.h>
#include <carla/geom/Rotation.h>
#include <carla/geom/BoundingBox.h>
#include <carla/sensor/data/Color.h>
#include <carla/rpc/VehicleControl.h>
#include <carla/client/TimeoutException.h>
#include <carla/client/Waypoint.h>
#include <carla/rpc/WeatherParameters.h>
#include <carla/rpc/OpendriveGenerationParameters.h>
// The navigation agents (L1-L5 self-drive) arrived in CARLA PR #9707 on ue5-dev. A client library built
// from a branch without them (e.g. ue5-dev-mac) still lets Studio start, attach, preview and measure
// sensors: only the self-drive levels are switched off, and the UI says why.
// CARLA_STUDIO_FORCE_NO_NAV_AGENTS builds the no-agents variant on purpose (used to test it).
#if !defined(CARLA_STUDIO_FORCE_NO_NAV_AGENTS) && __has_include(<carla/agents/navigation/BehaviorAgent.h>)
#include <carla/agents/navigation/BehaviorAgent.h>
#define CARLA_STUDIO_HAS_NAV_AGENTS 1
#endif
#endif

#ifdef CARLA_STUDIO_WITH_QT3D
#include "vehicle/calibration/calibration_scene.h"
#include <QListWidget>
#endif

#include "traffic/player_slots.h"
#include "utils/system_stats.h"
#include "sensors/camera_presets.h"
#include "sensors/bandwidth_bar.h"
#include <QInputDialog>
#include "testplans/adas_runner.h"
#include "testplans/adas_scenarios.h"
#include "testplans/test_plans.h"
#include "vehicle/mount/sensor_mount_key.h"
#include "utils/resource_fit.h"
#include "utils/carla_app_bundle.h"
#include "integrations/hf/hugging_face.h"
#include "setup/setup_wizard_dialog.h"
#include "vehicle/import/vehicle_preview_window.h"
#include "vehicle/import/vehicle_import_container.h"
#include "core/cli_entry_points.h"
#include "utils/carla_version.h"
#include "codegen/codegen.h"

int runVehicleImportCli(int argc, char **argv);

#ifdef CARLA_STUDIO_WITH_LIBCARLA
namespace cc = carla::client;
namespace cg = carla::geom;
namespace csd = carla::sensor::data;
#endif
#ifdef CARLA_STUDIO_WITH_LIBCARLA
// How a sensor's data becomes a picture, shared by Assembly's Quick preview and the preview tiles so
// both show the same thing.
enum class PictureKind { Rgb, Fisheye, Depth, Semantic, Flow, Dvs, Lidar, SemanticLidar, Radar, RadarLong,
                         Sonar, Gnss, Imu, Event };

struct QuickPreviewSpec {
  std::string blueprint;
  PictureKind kind = PictureKind::Rgb;
  bool camera = false;   // takes image_size_x / _y and fov
};

// The blueprint and picture for a sensor as Sense names it (its instances share it).
static QuickPreviewSpec quickPreviewSpecFor(const QString &sensor) {
  if (sensor == "Fisheye")         return {"sensor.camera.rgb", PictureKind::Fisheye, true};
  if (sensor == "Depth")           return {"sensor.camera.depth", PictureKind::Depth, true};
  if (sensor == "Semantic Seg")    return {"sensor.camera.semantic_segmentation", PictureKind::Semantic, true};
  if (sensor == "Instance Seg")    return {"sensor.camera.instance_segmentation", PictureKind::Rgb, true};
  if (sensor == "Optical Flow")    return {"sensor.camera.optical_flow", PictureKind::Flow, true};
  if (sensor == "DVS")             return {"sensor.camera.dvs", PictureKind::Dvs, true};
  if (sensor == "RT Lens")         return {"sensor.camera.rt_lens", PictureKind::Rgb, true};
  if (sensor == "Ray Cast" || sensor == "Roof 360") return {"sensor.lidar.ray_cast", PictureKind::Lidar, false};
  if (sensor == "HSS Lidar")       return {"sensor.lidar.hss_lidar", PictureKind::Lidar, false};
  if (sensor == "Semantic")        return {"sensor.lidar.ray_cast_semantic", PictureKind::SemanticLidar, false};
  if (sensor == "Long-Range")      return {"sensor.other.radar", PictureKind::RadarLong, false};
  if (sensor == "Front" || sensor == "Rear") return {"sensor.other.radar", PictureKind::Radar, false};
  if (sensor == "Sonar")           return {"sensor.other.obstacle", PictureKind::Sonar, false};
  if (sensor == "GNSS")            return {"sensor.other.gnss", PictureKind::Gnss, false};
  if (sensor == "IMU")             return {"sensor.other.imu", PictureKind::Imu, false};
  if (sensor == "Collision")       return {"sensor.other.collision", PictureKind::Event, false};
  if (sensor == "Lane Invasion")   return {"sensor.other.lane_invasion", PictureKind::Event, false};
  if (sensor == "Obstacle")        return {"sensor.other.obstacle", PictureKind::Event, false};
  return {"sensor.camera.rgb", PictureKind::Rgb, true};   // RGB, Camera Front / Rear / Left / Right / Cabin
}

static QImage textPicture(const QStringList &lines) {
  QImage img(360, 200, QImage::Format_RGB888);
  img.fill(QColor(14, 16, 22));
  QPainter p(&img);
  QFont f("Menlo"); f.setStyleHint(QFont::Monospace); f.setPointSizeF(10.0); p.setFont(f);
  p.setPen(QColor(120, 230, 120));
  int y = 26;
  for (const QString &l : lines) { p.drawText(QPointF(12, y), l); y += 20; }
  return img;
}

static QImage radarPicture(const csd::RadarMeasurement &meas, double rangeM, double hfovDeg) {
  // From above: the sensor at the bottom centre, its field of view as a wedge, range rings, and each
  // detection as a dot coloured by its radial speed (red closing, blue opening, green standing still).

  const double halfFov = hfovDeg * 0.5 * M_PI / 180.0;
  const int W = 360, H = 300;
  QImage frame(W, H, QImage::Format_RGB888);
  frame.fill(QColor(14, 16, 22));
  QPainter p(&frame);
  p.setRenderHint(QPainter::Antialiasing);
  const QPointF origin(W / 2.0, H - 14.0);
  const double pxPerM = (H - 30.0) / rangeM;
  QPainterPath wedge;
  wedge.moveTo(origin);
  wedge.arcTo(QRectF(origin.x() - rangeM * pxPerM, origin.y() - rangeM * pxPerM, 2 * rangeM * pxPerM, 2 * rangeM * pxPerM),
              90.0 - halfFov * 180.0 / M_PI, 2.0 * halfFov * 180.0 / M_PI);
  wedge.closeSubpath();
  p.fillPath(wedge, QColor(40, 70, 50, 90));
  p.setPen(QPen(QColor(70, 90, 80), 1));
  QFont small = p.font(); small.setPointSizeF(8.0); p.setFont(small);
  for (int ring = 1; ring <= 4; ++ring) {
    const double r = rangeM * ring / 4.0 * pxPerM;
    p.drawArc(QRectF(origin.x() - r, origin.y() - r, 2 * r, 2 * r), 30 * 16, 120 * 16);
    p.drawText(QPointF(origin.x() + 3, origin.y() - r + 11), QString("%1 m").arg(rangeM * ring / 4.0, 0, 'f', 0));
  }
  p.drawPath(wedge);
  double nearest = std::numeric_limits<double>::infinity();
  p.setPen(Qt::NoPen);
  for (const auto &det : meas) {
    const double flat = det.depth * std::cos(det.altitude);
    const double fwd = flat * std::cos(det.azimuth);
    const double lat = flat * std::sin(det.azimuth);
    nearest = std::min<double>(nearest, det.depth);
    p.setBrush(det.velocity < -0.5 ? QColor(255, 90, 80) : det.velocity > 0.5 ? QColor(90, 150, 255) : QColor(110, 230, 110));
    p.drawEllipse(QPointF(origin.x() + lat * pxPerM, origin.y() - fwd * pxPerM), 2.6, 2.6);
  }
  p.setPen(QColor(220, 220, 220));
  p.setBrush(QColor(230, 230, 230));
  p.drawPolygon(QPolygonF({origin + QPointF(-5, 6), origin + QPointF(5, 6), origin + QPointF(0, -4)}));
  p.drawText(QPointF(8, 16), std::isfinite(nearest)
    ? QString("%1 targets · nearest %2 m").arg(meas.size()).arg(nearest, 0, 'f', 1) : QString("no targets"));
  return frame;
}

// One ultrasonic sensor from above: its beam as a cone, filled to the obstacle it reports (red under
// 0.6 m, orange under 1.5 m, yellow under 3 m, green beyond); distM < 0 is clear.
static QImage sonarPicture(double distM, double rangeM) {
  const int W = 360, H = 260;
  QImage img(W, H, QImage::Format_RGB888);
  img.fill(QColor(14, 16, 22));
  QPainter p(&img);
  p.setRenderHint(QPainter::Antialiasing);
  const QPointF o(W / 2.0, H - 16.0);
  const double s = (H - 40.0) / rangeM;
  const QRectF full(o.x() - rangeM * s, o.y() - rangeM * s, 2 * rangeM * s, 2 * rangeM * s);
  p.setPen(QPen(QColor(70, 90, 80), 1));
  p.setBrush(QColor(40, 60, 50, 90));
  p.drawPie(full, 60 * 16, 60 * 16);
  QFont small = p.font(); small.setPointSizeF(8.0); p.setFont(small);
  for (int ring = 1; ring <= 3; ++ring) {
    const double r = rangeM * ring / 3.0 * s;
    p.drawArc(QRectF(o.x() - r, o.y() - r, 2 * r, 2 * r), 60 * 16, 60 * 16);
    p.drawText(QPointF(o.x() + r * 0.5 + 4, o.y() - r * 0.87), QString("%1 m").arg(rangeM * ring / 3.0, 0, 'f', 1));
  }
  if (distM >= 0) {
    const QColor c = distM < 0.6 ? QColor(240, 70, 60) : distM < 1.5 ? QColor(250, 150, 40)
                   : distM < 3.0 ? QColor(240, 220, 60) : QColor(90, 210, 100);
    const double r = std::max(4.0, distM * s);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(c.red(), c.green(), c.blue(), 180));
    p.drawPie(QRectF(o.x() - r, o.y() - r, 2 * r, 2 * r), 60 * 16, 60 * 16);
  }
  p.setPen(QColor(220, 220, 220));
  p.drawText(QPointF(8, 16), distM >= 0 ? QString("obstacle at %1 m").arg(distM, 0, 'f', 2)
                                        : QString("clear (%1 m)").arg(rangeM, 0, 'f', 1));
  return img;
}

// One sensor message as a picture. Event sensors (sonar, collision, ...) report only when something
// happens, so `lastEvent` keeps their last reading for the picture between messages.
// rangeM / hfovDeg: the sensor's configured range and field of view (lidar, radar, sonar); 0 = default.
static QImage sensorPicture(PictureKind kind, const carla::SharedPtr<carla::sensor::SensorData> &data,
                            double rangeM = 0.0, double hfovDeg = 0.0) {
  auto rgbOf = [](const csd::Image &image) {
    const int w = int(image.GetWidth()), h = int(image.GetHeight());
    QImage frame(w, h, QImage::Format_RGB888);
    for (int y = 0; y < h; ++y) {
      uchar *L = frame.scanLine(y);
      for (int x = 0; x < w; ++x) { const auto &px = image[size_t(y * w + x)]; L[x*3] = px.r; L[x*3+1] = px.g; L[x*3+2] = px.b; }
    }
    return frame;
  };
  switch (kind) {
    case PictureKind::Rgb:
    case PictureKind::Fisheye: {
      auto image = std::static_pointer_cast<csd::Image>(data);
      if (!image || image->GetWidth() == 0) return {};
      QImage frame = rgbOf(*image);
      return kind == PictureKind::Fisheye ? applyKannalaBrandt(frame, 120.0) : frame;
    }
    case PictureKind::Depth: {
      auto image = std::static_pointer_cast<csd::Image>(data);
      if (!image || image->GetWidth() == 0) return {};
      const int w = int(image->GetWidth()), h = int(image->GetHeight());
      QImage frame(w, h, QImage::Format_RGB888);
      for (int y = 0; y < h; ++y) {
        uchar *L = frame.scanLine(y);
        for (int x = 0; x < w; ++x) {
          const auto &px = (*image)[size_t(y * w + x)];
          const double norm = (px.r + px.g * 256.0 + px.b * 65536.0) / (256.0 * 256.0 * 256.0 - 1.0);
          const uchar g = uchar(std::min(255.0, std::pow(norm, 0.35) * 255.0));
          L[x*3] = g; L[x*3+1] = g; L[x*3+2] = g;
        }
      }
      return frame;
    }
    case PictureKind::Semantic: {
      auto image = std::static_pointer_cast<csd::Image>(data);
      if (!image || image->GetWidth() == 0) return {};
      const int w = int(image->GetWidth()), h = int(image->GetHeight());
      QImage frame(w, h, QImage::Format_RGB888);
      for (int y = 0; y < h; ++y) {
        uchar *L = frame.scanLine(y);
        for (int x = 0; x < w; ++x) {
          const uint32_t hc = uint32_t((*image)[size_t(y * w + x)].r) * 2654435761u;
          L[x*3] = uchar((hc >> 16) & 0xFF); L[x*3+1] = uchar((hc >> 8) & 0xFF); L[x*3+2] = uchar(hc & 0xFF);
        }
      }
      return frame;
    }
    case PictureKind::Flow: {
      auto flow = std::static_pointer_cast<csd::OpticalFlowImage>(data);
      if (!flow || flow->GetWidth() == 0) return {};
      const int w = int(flow->GetWidth()), h = int(flow->GetHeight());
      double maxMag = 1e-6;
      for (size_t i = 0; i < flow->size(); ++i) maxMag = std::max(maxMag, std::hypot(double((*flow)[i].x), double((*flow)[i].y)));
      QImage frame(w, h, QImage::Format_RGB888);
      for (int y = 0; y < h; ++y) {
        uchar *L = frame.scanLine(y);
        for (int x = 0; x < w; ++x) {
          const auto &px = (*flow)[size_t(y * w + x)];
          const QColor c = QColor::fromHsvF(float((std::atan2(double(px.y), double(px.x)) + M_PI) / (2.0 * M_PI)),
                                            float(std::min(1.0, std::hypot(double(px.x), double(px.y)) / maxMag)), 1.0f);
          L[x*3] = uchar(c.red()); L[x*3+1] = uchar(c.green()); L[x*3+2] = uchar(c.blue());
        }
      }
      return frame;
    }
    case PictureKind::Dvs: {
      auto events = std::static_pointer_cast<csd::DVSEventArray>(data);
      if (!events || events->GetWidth() == 0) return {};
      QImage frame(int(events->GetWidth()), int(events->GetHeight()), QImage::Format_RGB888);
      frame.fill(Qt::black);
      for (const auto &e : *events)
        if (int(e.x) < frame.width() && int(e.y) < frame.height())
          frame.setPixel(int(e.x), int(e.y), e.pol ? qRgb(240, 240, 240) : qRgb(220, 60, 60));
      return frame;
    }
    case PictureKind::Lidar:
    case PictureKind::SemanticLidar: {
      const int W = 360, H = 360;
      const double range = rangeM > 0.0 ? rangeM : 50.0;
      QImage frame(W, H, QImage::Format_RGB888);
      frame.fill(QColor(18, 18, 24));
      auto plot = [&](double px, double py, QRgb c) {
        const int u = int(W / 2 + (px / range) * (W / 2)), v = int(H / 2 - (py / range) * (H / 2));
        if (u >= 0 && u < W && v >= 0 && v < H) frame.setPixel(u, v, c);
      };
      if (kind == PictureKind::SemanticLidar) {
        auto m = std::static_pointer_cast<csd::SemanticLidarMeasurement>(data);
        if (!m) return {};
        for (const auto &pt : *m) {
          const uint32_t hc = uint32_t(pt.object_tag) * 2654435761u;
          plot(pt.point.x, pt.point.y, qRgb(int((hc >> 16) & 0xFF) | 0x40, int((hc >> 8) & 0xFF) | 0x40, int(hc & 0xFF) | 0x40));
        }
      } else {
        auto m = std::static_pointer_cast<csd::LidarMeasurement>(data);
        if (!m) return {};
        for (const auto &pt : *m) plot(pt.point.x, pt.point.y, qRgb(0x6E, 0xE6, 0x6E));
      }
      return frame;
    }
    case PictureKind::Radar:
    case PictureKind::RadarLong: {
      auto meas = std::static_pointer_cast<csd::RadarMeasurement>(data);
      if (!meas) return {};
      const bool lr = kind == PictureKind::RadarLong;
      return radarPicture(*meas, rangeM > 0.0 ? rangeM : (lr ? 150.0 : 80.0), hfovDeg > 0.0 ? hfovDeg : (lr ? 18.0 : 35.0));
    }
    case PictureKind::Gnss: {
      auto m = std::static_pointer_cast<csd::GnssMeasurement>(data);
      if (!m) return {};
      return textPicture({"GNSS", QString("lat  %1").arg(m->GetLatitude(), 0, 'f', 6),
                          QString("lon  %1").arg(m->GetLongitude(), 0, 'f', 6), QString("alt  %1 m").arg(m->GetAltitude(), 0, 'f', 2)});
    }
    case PictureKind::Imu: {
      auto m = std::static_pointer_cast<csd::IMUMeasurement>(data);
      if (!m) return {};
      const auto a = m->GetAccelerometer();
      const auto g = m->GetGyroscope();
      return textPicture({"IMU", QString("accel  %1 %2 %3 m/s²").arg(a.x, 0, 'f', 2).arg(a.y, 0, 'f', 2).arg(a.z, 0, 'f', 2),
                          QString("gyro   %1 %2 %3 rad/s").arg(g.x, 0, 'f', 2).arg(g.y, 0, 'f', 2).arg(g.z, 0, 'f', 2),
                          QString("compass %1°").arg(double(m->GetCompass()) * 180.0 / M_PI, 0, 'f', 1)});
    }
    case PictureKind::Sonar: {
      auto e = std::static_pointer_cast<csd::ObstacleDetectionEvent>(data);
      if (!e) return {};
      return sonarPicture(e->GetDistance(), rangeM > 0.0 ? rangeM : 4.5);
    }
    case PictureKind::Event:
      return textPicture({"Event", QTime::currentTime().toString("HH:mm:ss.zzz")});
  }
  return {};
}
#endif

namespace {
volatile std::sig_atomic_t g_shutdownSignalRequested = 0;

void HandleStudioTerminationSignal(int) {
  g_shutdownSignalRequested = 1;
}

enum class StudioTheme { QtDefault, SystemAuto, SystemLight, SystemDark, GlassLight, GlassDark, Nord };

struct ThemeDef {
  StudioTheme id;
  const char *key;
  const char *label;
  bool isDark;
  const char *qss;
};

// Plain POSIX connect with a timeout: "is something listening on host:port?". Used by capture,
// where a Qt socket gave false positives; works the same on macOS, Linux and in containers.
static bool tcpPortOpen(const QString &host, int port, int timeoutMs) {
#ifdef Q_OS_WIN
  QTcpSocket socket;
  socket.connectToHost(host, static_cast<quint16>(port));
  return socket.waitForConnected(timeoutMs);
#else
  struct addrinfo hints{}; hints.ai_socktype = SOCK_STREAM;
  struct addrinfo *res = nullptr;
  if (getaddrinfo(host.toUtf8().constData(), QByteArray::number(port).constData(), &hints, &res) != 0 || !res)
    return false;
  bool open = false;
  for (struct addrinfo *ai = res; ai && !open; ai = ai->ai_next) {
    const int fd = ::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
    if (fd < 0) continue;
    ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    int rc = ::connect(fd, ai->ai_addr, ai->ai_addrlen);
    if (rc == 0) {
      open = true;
    } else if (errno == EINPROGRESS) {
      struct pollfd pfd{fd, POLLOUT, 0};
      if (::poll(&pfd, 1, timeoutMs) == 1) {
        int err = 0; socklen_t len = sizeof err;
        open = ::getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0;
      }
    }
    ::close(fd);
  }
  freeaddrinfo(res);
  return open;
#endif
}

static const char *const kLightQssStr = R"QSS(
  QWidget {
    background-color: #F5F6F8;
    color: #1E2330;
    font-family: "Segoe UI", "SF Pro Text", "Noto Sans", system-ui, sans-serif;
    font-size: 10pt;
  }
  QMainWindow::separator { background: #E1E5EC; width: 1px; height: 1px; }
  QMenuBar { background: #FFFFFF; border-bottom: 1px solid #E1E5EC; }
  QMenuBar::item { padding: 4px 10px; background: transparent; color: #374053; }
  QMenuBar::item:selected { background: #EDF0F4; border-radius: 4px; }
  QMenu { background: #FFFFFF; border: 1px solid #E1E5EC; border-radius: 6px; padding: 4px; }
  QMenu::item { padding: 4px 18px; border-radius: 3px; }
  QMenu::item:selected { background: #EDF0F4; }
  QGroupBox { background: #FFFFFF; border: 1px solid #E1E5EC; border-radius: 6px; margin-top: 12px; padding: 10px 8px 6px 8px; font-weight: 600; }
  QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px; padding: 0 6px; color: #374053; background: transparent; }
  QGroupBox:disabled { background: #F2F3F6; }
  QGroupBox:disabled::title { color: #99A2B3; }
  QTabWidget::pane { border: 1px solid #E1E5EC; border-radius: 6px; background: #FFFFFF; top: -1px; }
  QTabBar::tab { background: #EDF0F4; border: 1px solid #E1E5EC; border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; padding: 5px 14px; margin-right: 2px; color: #374053; min-width: 60px; }
  QTabBar::tab:selected { background: #FFFFFF; color: #1E2330; font-weight: 600; }
  QTabBar::tab:!selected:hover { background: #E4E8ED; }
  QTabBar::tab:disabled { color: #99A2B3; }
  QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit { background: #FFFFFF; border: 1px solid #CAD2DD; border-radius: 4px; padding: 3px 6px; selection-background-color: #2196F3; selection-color: #FFFFFF; }
  QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: #2196F3; }
  QComboBox::drop-down { width: 18px; border: none; }
  QPushButton { background: #FFFFFF; border: 1px solid #CAD2DD; border-radius: 4px; padding: 5px 12px; color: #1E2330; }
  QPushButton:hover   { background: #F0F2F5; border-color: #B8C2D1; }
  QPushButton:pressed { background: #E6E9EE; }
  QPushButton:disabled { color: #99A2B3; background: #F2F3F6; border-color: #DDE2E9; }
  QCheckBox, QRadioButton { spacing: 5px; padding: 1px 0; }
  QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
  QCheckBox::indicator { border: 1.5px solid #8794A8; border-radius: 3px; background: #FFFFFF; }
  QCheckBox::indicator:hover    { border-color: #2196F3; }
  QCheckBox::indicator:checked  { background: #2196F3; border-color: #1976D2; }
  QCheckBox::indicator:disabled { border-color: #CFD6E0; background: #F2F3F6; }
  QRadioButton::indicator { border: 1.5px solid #8794A8; border-radius: 8px; background: #FFFFFF; }
  QRadioButton::indicator:hover   { border-color: #2196F3; }
  QRadioButton::indicator:checked { background: qradialgradient(cx:0.5,cy:0.5,radius:0.5,fx:0.5,fy:0.5, stop:0 #2196F3, stop:0.55 #2196F3, stop:0.6 #FFFFFF, stop:1 #FFFFFF); border-color: #1976D2; }
  QRadioButton::indicator:disabled { border-color: #CFD6E0; background: #F2F3F6; }
  QTableWidget { background: #FFFFFF; alternate-background-color: #FAFBFC; border: 1px solid #E1E5EC; border-radius: 4px; gridline-color: #EDF0F4; }
  QTableWidget::item { padding: 3px 4px; }
  QTableWidget::item:selected { background: #E3F2FD; color: #1E2330; }
  QHeaderView::section { background: #EDF0F4; padding: 5px 8px; border: none; border-right: 1px solid #E1E5EC; border-bottom: 1px solid #E1E5EC; font-weight: 600; color: #374053; }
  QHeaderView::section:last { border-right: none; }
  QProgressBar { border: 1px solid #CAD2DD; border-radius: 4px; background: #F2F4F7; text-align: center; color: #1E2330; padding: 0; }
  QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #4FC3F7, stop:1 #2196F3); border-radius: 3px; }
  QProgressBar:disabled { color: #99A2B3; background: #F2F3F6; border-color: #DDE2E9; }
  QProgressBar:disabled::chunk { background: #DDE2E9; }
  QListWidget { background: #FFFFFF; border: 1px solid #E1E5EC; border-radius: 4px; padding: 2px; }
  QListWidget::item { padding: 3px 6px; border-radius: 3px; }
  QListWidget::item:selected { background: #E3F2FD; color: #1E2330; }
  QDockWidget::title { background: #EDF0F4; padding: 4px 8px; border: 1px solid #E1E5EC; border-radius: 4px; text-align: left; font-weight: 600; color: #374053; }
  QScrollBar:vertical { background: #F2F4F7; width: 10px; border: none; }
  QScrollBar::handle:vertical { background: #C8D0DC; border-radius: 4px; min-height: 24px; }
  QScrollBar::handle:vertical:hover { background: #B0BAC9; }
  QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
  QScrollBar:horizontal { background: #F2F4F7; height: 10px; border: none; }
  QScrollBar::handle:horizontal { background: #C8D0DC; border-radius: 4px; min-width: 24px; }
  QScrollBar::handle:horizontal:hover { background: #B0BAC9; }
  QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
)QSS";

static const char *const kDarkQssStr = R"QSS(
  QWidget { background-color: #23262E; color: #E6E9EE; font-family: "Segoe UI","SF Pro Text","Noto Sans",system-ui,sans-serif; font-size: 10pt; }
  QMainWindow::separator { background: #3A3F4B; width: 1px; height: 1px; }
  QMenuBar { background: #2B2F38; border-bottom: 1px solid #3A3F4B; }
  QMenuBar::item { padding: 4px 10px; background: transparent; color: #CFD6E0; }
  QMenuBar::item:selected { background: #30343E; border-radius: 4px; }
  QMenu { background: #2B2F38; border: 1px solid #3A3F4B; border-radius: 6px; padding: 4px; color: #E6E9EE; }
  QMenu::item { padding: 4px 18px; border-radius: 3px; }
  QMenu::item:selected { background: #37404E; }
  QGroupBox { background: #2B2F38; border: 1px solid #3A3F4B; border-radius: 6px; margin-top: 12px; padding: 10px 8px 6px 8px; font-weight: 600; color: #E6E9EE; }
  QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px; padding: 0 6px; color: #9BA3B5; background: transparent; }
  QGroupBox:disabled { background: #262A32; }
  QGroupBox:disabled::title { color: #5C6576; }
  QTabWidget::pane { border: 1px solid #3A3F4B; border-radius: 6px; background: #2B2F38; top: -1px; }
  QTabBar::tab { background: #262A32; border: 1px solid #3A3F4B; border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; padding: 5px 14px; margin-right: 2px; color: #9BA3B5; min-width: 60px; }
  QTabBar::tab:selected { background: #2B2F38; color: #E6E9EE; font-weight: 600; }
  QTabBar::tab:!selected:hover { background: #2F3440; }
  QTabBar::tab:disabled { color: #5C6576; }
  QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit { background: #1F222A; border: 1px solid #3A3F4B; border-radius: 4px; padding: 3px 6px; color: #E6E9EE; selection-background-color: #2196F3; selection-color: #FFFFFF; }
  QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: #2196F3; }
  QComboBox::drop-down { width: 18px; border: none; }
  QPushButton { background: #2F3440; border: 1px solid #3A3F4B; border-radius: 4px; padding: 5px 12px; color: #E6E9EE; }
  QPushButton:hover   { background: #37404E; border-color: #4A526A; }
  QPushButton:pressed { background: #262A32; }
  QPushButton:disabled { color: #5C6576; background: #262A32; border-color: #2F3440; }
  QCheckBox, QRadioButton { spacing: 5px; padding: 1px 0; color: #E6E9EE; }
  QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
  QCheckBox::indicator { border: 1.5px solid #6B7487; border-radius: 3px; background: #1F222A; }
  QCheckBox::indicator:hover    { border-color: #2196F3; }
  QCheckBox::indicator:checked  { background: #2196F3; border-color: #64B5F6; }
  QCheckBox::indicator:disabled { border-color: #3A3F4B; background: #262A32; }
  QRadioButton::indicator { border: 1.5px solid #6B7487; border-radius: 8px; background: #1F222A; }
  QRadioButton::indicator:hover   { border-color: #2196F3; }
  QRadioButton::indicator:checked { background: qradialgradient(cx:0.5,cy:0.5,radius:0.5,fx:0.5,fy:0.5, stop:0 #64B5F6, stop:0.55 #2196F3, stop:0.6 #1F222A, stop:1 #1F222A); border-color: #64B5F6; }
  QRadioButton::indicator:disabled { border-color: #3A3F4B; background: #262A32; }
  QTableWidget { background: #2B2F38; alternate-background-color: #2F3440; border: 1px solid #3A3F4B; border-radius: 4px; gridline-color: #34394A; color: #E6E9EE; }
  QTableWidget::item { padding: 3px 4px; }
  QTableWidget::item:selected { background: #2F4A66; color: #FFFFFF; }
  QHeaderView::section { background: #262A32; padding: 5px 8px; border: none; border-right: 1px solid #3A3F4B; border-bottom: 1px solid #3A3F4B; font-weight: 600; color: #CFD6E0; }
  QHeaderView::section:last { border-right: none; }
  QProgressBar { border: 1px solid #3A3F4B; border-radius: 4px; background: #1F222A; text-align: center; color: #E6E9EE; padding: 0; }
  QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #4FC3F7, stop:1 #2196F3); border-radius: 3px; }
  QProgressBar:disabled { color: #5C6576; background: #262A32; border-color: #2F3440; }
  QProgressBar:disabled::chunk { background: #3A3F4B; }
  QListWidget { background: #2B2F38; border: 1px solid #3A3F4B; border-radius: 4px; padding: 2px; color: #E6E9EE; }
  QListWidget::item { padding: 3px 6px; border-radius: 3px; }
  QListWidget::item:selected { background: #2F4A66; color: #FFFFFF; }
  QDockWidget::title { background: #262A32; padding: 4px 8px; border: 1px solid #3A3F4B; border-radius: 4px; text-align: left; font-weight: 600; color: #CFD6E0; }
  QScrollBar:vertical { background: #262A32; width: 10px; border: none; }
  QScrollBar::handle:vertical { background: #4A526A; border-radius: 4px; min-height: 24px; }
  QScrollBar::handle:vertical:hover { background: #5C6576; }
  QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
  QScrollBar:horizontal { background: #262A32; height: 10px; border: none; }
  QScrollBar::handle:horizontal { background: #4A526A; border-radius: 4px; min-width: 24px; }
  QScrollBar::handle:horizontal:hover { background: #5C6576; }
  QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
)QSS";

static const char *const kGlassLightQssStr = R"QSS(
  QMainWindow {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
      stop:0 #EAF4FF, stop:0.35 #F5F1FE, stop:0.7 #FEEEF6, stop:1 #FFF6E6);
  }
  QWidget {
    background: transparent;
    color: #1C2233;
    font-family: "SF Pro Text", "Segoe UI", "Noto Sans", system-ui, sans-serif;
    font-size: 10pt;
  }
  QMenuBar { background: rgba(255,255,255,0.55); border-bottom: 1px solid rgba(255,255,255,0.7); }
  QMenuBar::item { padding: 5px 12px; background: transparent; color: #2C3347; }
  QMenuBar::item:selected { background: rgba(255,255,255,0.8); border-radius: 6px; }
  QMenu { background: rgba(255,255,255,0.92); border: 1px solid rgba(255,255,255,0.8); border-radius: 10px; padding: 6px; }
  QMenu::item { padding: 5px 20px; border-radius: 5px; color: #1C2233; }
  QMenu::item:selected { background: rgba(33,150,243,0.2); color: #1C2233; }
  QGroupBox {
    background: rgba(255,255,255,0.55);
    border: 1px solid rgba(255,255,255,0.8);
    border-radius: 14px;
    margin-top: 14px;
    padding: 12px 10px 8px 10px;
    font-weight: 600;
  }
  QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 14px; padding: 0 6px; color: #3A4360; background: transparent; }
  QGroupBox:disabled { background: rgba(230,230,230,0.45); }
  QGroupBox:disabled::title { color: rgba(28,34,51,0.4); }
  QTabWidget::pane { border: 1px solid rgba(255,255,255,0.8); border-radius: 12px; background: rgba(255,255,255,0.45); top: -1px; }
  QTabBar::tab {
    background: rgba(255,255,255,0.35);
    border: 1px solid rgba(255,255,255,0.55);
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    padding: 6px 16px;
    margin-right: 3px;
    color: #3A4360;
  }
  QTabBar::tab:selected { background: rgba(255,255,255,0.85); color: #1C2233; font-weight: 600; }
  QTabBar::tab:!selected:hover { background: rgba(255,255,255,0.55); }
  QTabBar::tab:disabled { color: rgba(28,34,51,0.35); }
  QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
    background: rgba(255,255,255,0.7);
    border: 1px solid rgba(28,34,51,0.18);
    border-radius: 8px;
    padding: 4px 8px;
    selection-background-color: #2196F3; selection-color: #FFFFFF;
  }
  QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus {
    border: 1.5px solid #2196F3; background: rgba(255,255,255,0.9);
  }
  QComboBox::drop-down { width: 20px; border: none; }
  QPushButton {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 rgba(255,255,255,0.95), stop:1 rgba(255,255,255,0.6));
    border: 1px solid rgba(28,34,51,0.18);
    border-radius: 9px;
    padding: 6px 14px;
    color: #1C2233;
  }
  QPushButton:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FFFFFF, stop:1 rgba(255,255,255,0.85)); }
  QPushButton:pressed { background: rgba(255,255,255,0.5); }
  QPushButton:disabled { color: rgba(28,34,51,0.35); background: rgba(255,255,255,0.3); border-color: rgba(28,34,51,0.12); }
  QCheckBox, QRadioButton { spacing: 6px; padding: 1px 0; }
  QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
  QCheckBox::indicator { border: 1.5px solid rgba(28,34,51,0.35); border-radius: 4px; background: rgba(255,255,255,0.9); }
  QCheckBox::indicator:hover { border-color: #2196F3; }
  QCheckBox::indicator:checked {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #42A5F5, stop:1 #1E88E5);
    border-color: #1976D2;
  }
  QRadioButton::indicator { border: 1.5px solid rgba(28,34,51,0.35); border-radius: 8px; background: rgba(255,255,255,0.9); }
  QRadioButton::indicator:hover { border-color: #2196F3; }
  QRadioButton::indicator:checked {
    background: qradialgradient(cx:0.5,cy:0.5,radius:0.5,fx:0.5,fy:0.5,
      stop:0 #1E88E5, stop:0.55 #1E88E5, stop:0.6 rgba(255,255,255,0.9), stop:1 rgba(255,255,255,0.9));
    border-color: #1976D2;
  }
  QTableWidget {
    background: rgba(255,255,255,0.55);
    alternate-background-color: rgba(255,255,255,0.35);
    border: 1px solid rgba(255,255,255,0.7);
    border-radius: 10px;
    gridline-color: rgba(28,34,51,0.08);
  }
  QTableWidget::item { padding: 4px 6px; }
  QTableWidget::item:selected { background: rgba(33,150,243,0.18); color: #1C2233; }
  QHeaderView::section {
    background: rgba(255,255,255,0.4);
    padding: 6px 10px;
    border: none;
    border-bottom: 1px solid rgba(255,255,255,0.6);
    font-weight: 600;
    color: #3A4360;
  }
  QProgressBar {
    border: 1px solid rgba(28,34,51,0.15);
    border-radius: 8px;
    background: rgba(255,255,255,0.5);
    text-align: center;
    color: #1C2233;
    padding: 0;
  }
  QProgressBar::chunk {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #4FC3F7, stop:0.5 #2196F3, stop:1 #7E57C2);
    border-radius: 6px;
  }
  QProgressBar:disabled { color: rgba(28,34,51,0.4); background: rgba(255,255,255,0.3); }
  QProgressBar:disabled::chunk { background: rgba(28,34,51,0.12); }
  QListWidget { background: rgba(255,255,255,0.55); border: 1px solid rgba(255,255,255,0.7); border-radius: 10px; padding: 2px; }
  QListWidget::item { padding: 4px 8px; border-radius: 6px; }
  QListWidget::item:selected { background: rgba(33,150,243,0.2); color: #1C2233; }
  QDockWidget::title { background: rgba(255,255,255,0.6); padding: 6px 10px; border: 1px solid rgba(255,255,255,0.7); border-radius: 8px; text-align: left; font-weight: 600; color: #3A4360; }
  QScrollBar:vertical { background: transparent; width: 10px; border: none; }
  QScrollBar::handle:vertical { background: rgba(28,34,51,0.22); border-radius: 5px; min-height: 24px; }
  QScrollBar::handle:vertical:hover { background: rgba(28,34,51,0.35); }
  QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
  QScrollBar:horizontal { background: transparent; height: 10px; border: none; }
  QScrollBar::handle:horizontal { background: rgba(28,34,51,0.22); border-radius: 5px; min-width: 24px; }
  QScrollBar::handle:horizontal:hover { background: rgba(28,34,51,0.35); }
  QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
)QSS";

static const char *const kGlassDarkQssStr = R"QSS(
  QMainWindow {
    background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
      stop:0 #0F1629, stop:0.35 #1B1240, stop:0.7 #241433, stop:1 #0E2230);
  }
  QWidget {
    background: transparent;
    color: #E8ECF5;
    font-family: "SF Pro Text","Segoe UI","Noto Sans",system-ui,sans-serif;
    font-size: 10pt;
  }
  QMenuBar { background: rgba(255,255,255,0.04); border-bottom: 1px solid rgba(255,255,255,0.08); }
  QMenuBar::item { padding: 5px 12px; background: transparent; color: #C7CEDE; }
  QMenuBar::item:selected { background: rgba(255,255,255,0.08); border-radius: 6px; }
  QMenu { background: rgba(32,36,54,0.94); border: 1px solid rgba(255,255,255,0.1); border-radius: 10px; padding: 6px; color: #E8ECF5; }
  QMenu::item { padding: 5px 20px; border-radius: 5px; }
  QMenu::item:selected { background: rgba(100,181,246,0.22); }
  QGroupBox {
    background: rgba(255,255,255,0.05);
    border: 1px solid rgba(255,255,255,0.10);
    border-radius: 14px;
    margin-top: 14px;
    padding: 12px 10px 8px 10px;
    font-weight: 600;
    color: #E8ECF5;
  }
  QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 14px; padding: 0 6px; color: #A7B0C5; background: transparent; }
  QGroupBox:disabled { background: rgba(255,255,255,0.02); }
  QGroupBox:disabled::title { color: rgba(232,236,245,0.35); }
  QTabWidget::pane { border: 1px solid rgba(255,255,255,0.1); border-radius: 12px; background: rgba(255,255,255,0.04); top: -1px; }
  QTabBar::tab { background: rgba(255,255,255,0.04); border: 1px solid rgba(255,255,255,0.08); border-bottom: none; border-top-left-radius: 8px; border-top-right-radius: 8px; padding: 6px 16px; margin-right: 3px; color: #A7B0C5; }
  QTabBar::tab:selected { background: rgba(255,255,255,0.12); color: #E8ECF5; font-weight: 600; }
  QTabBar::tab:!selected:hover { background: rgba(255,255,255,0.08); }
  QTabBar::tab:disabled { color: rgba(232,236,245,0.3); }
  QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
    background: rgba(255,255,255,0.06);
    border: 1px solid rgba(255,255,255,0.12);
    border-radius: 8px;
    padding: 4px 8px;
    color: #E8ECF5;
    selection-background-color: #2196F3; selection-color: #FFFFFF;
  }
  QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus {
    border: 1.5px solid #64B5F6; background: rgba(255,255,255,0.1);
  }
  QPushButton {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 rgba(255,255,255,0.14), stop:1 rgba(255,255,255,0.06));
    border: 1px solid rgba(255,255,255,0.14);
    border-radius: 9px;
    padding: 6px 14px;
    color: #E8ECF5;
  }
  QPushButton:hover { background: rgba(255,255,255,0.16); }
  QPushButton:pressed { background: rgba(255,255,255,0.04); }
  QPushButton:disabled { color: rgba(232,236,245,0.3); background: rgba(255,255,255,0.03); border-color: rgba(255,255,255,0.06); }
  QCheckBox, QRadioButton { spacing: 6px; padding: 1px 0; color: #E8ECF5; }
  QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
  QCheckBox::indicator { border: 1.5px solid rgba(255,255,255,0.3); border-radius: 4px; background: rgba(255,255,255,0.06); }
  QCheckBox::indicator:hover { border-color: #64B5F6; }
  QCheckBox::indicator:checked { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #64B5F6, stop:1 #2196F3); border-color: #64B5F6; }
  QRadioButton::indicator { border: 1.5px solid rgba(255,255,255,0.3); border-radius: 8px; background: rgba(255,255,255,0.06); }
  QRadioButton::indicator:hover { border-color: #64B5F6; }
  QRadioButton::indicator:checked { background: qradialgradient(cx:0.5,cy:0.5,radius:0.5,fx:0.5,fy:0.5, stop:0 #64B5F6, stop:0.55 #2196F3, stop:0.6 rgba(255,255,255,0.06), stop:1 rgba(255,255,255,0.06)); border-color: #64B5F6; }
  QTableWidget {
    background: rgba(255,255,255,0.04);
    alternate-background-color: rgba(255,255,255,0.06);
    border: 1px solid rgba(255,255,255,0.1);
    border-radius: 10px;
    gridline-color: rgba(255,255,255,0.06);
    color: #E8ECF5;
  }
  QTableWidget::item { padding: 4px 6px; }
  QTableWidget::item:selected { background: rgba(100,181,246,0.22); color: #FFFFFF; }
  QHeaderView::section { background: rgba(255,255,255,0.06); padding: 6px 10px; border: none; border-bottom: 1px solid rgba(255,255,255,0.1); font-weight: 600; color: #C7CEDE; }
  QProgressBar { border: 1px solid rgba(255,255,255,0.12); border-radius: 8px; background: rgba(255,255,255,0.04); text-align: center; color: #E8ECF5; }
  QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #64B5F6, stop:0.5 #2196F3, stop:1 #AB47BC); border-radius: 6px; }
  QProgressBar:disabled { color: rgba(232,236,245,0.3); background: rgba(255,255,255,0.02); }
  QProgressBar:disabled::chunk { background: rgba(255,255,255,0.1); }
  QListWidget { background: rgba(255,255,255,0.05); border: 1px solid rgba(255,255,255,0.1); border-radius: 10px; padding: 2px; color: #E8ECF5; }
  QListWidget::item { padding: 4px 8px; border-radius: 6px; }
  QListWidget::item:selected { background: rgba(100,181,246,0.25); color: #FFFFFF; }
  QDockWidget::title { background: rgba(255,255,255,0.06); padding: 6px 10px; border: 1px solid rgba(255,255,255,0.1); border-radius: 8px; text-align: left; font-weight: 600; color: #C7CEDE; }
  QScrollBar:vertical { background: transparent; width: 10px; border: none; }
  QScrollBar::handle:vertical { background: rgba(255,255,255,0.2); border-radius: 5px; min-height: 24px; }
  QScrollBar::handle:vertical:hover { background: rgba(255,255,255,0.3); }
  QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
  QScrollBar:horizontal { background: transparent; height: 10px; border: none; }
  QScrollBar::handle:horizontal { background: rgba(255,255,255,0.2); border-radius: 5px; min-width: 24px; }
  QScrollBar::handle:horizontal:hover { background: rgba(255,255,255,0.3); }
  QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
)QSS";

static const char *const kNordQssStr = R"QSS(
  QWidget { background-color: #2E3440; color: #ECEFF4; font-family: "Segoe UI","SF Pro Text","Noto Sans",system-ui,sans-serif; font-size: 10pt; }
  QMenuBar { background: #2E3440; border-bottom: 1px solid #3B4252; }
  QMenuBar::item { padding: 4px 10px; color: #D8DEE9; }
  QMenuBar::item:selected { background: #434C5E; border-radius: 4px; }
  QMenu { background: #3B4252; border: 1px solid #4C566A; border-radius: 6px; padding: 4px; color: #ECEFF4; }
  QMenu::item { padding: 4px 18px; border-radius: 3px; }
  QMenu::item:selected { background: #4C566A; }
  QGroupBox { background: #3B4252; border: 1px solid #4C566A; border-radius: 6px; margin-top: 12px; padding: 10px 8px 6px 8px; font-weight: 600; color: #ECEFF4; }
  QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px; padding: 0 6px; color: #88C0D0; }
  QGroupBox:disabled { background: #333845; }
  QGroupBox:disabled::title { color: #616E88; }
  QTabWidget::pane { border: 1px solid #4C566A; border-radius: 6px; background: #3B4252; top: -1px; }
  QTabBar::tab { background: #2E3440; border: 1px solid #4C566A; border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; padding: 5px 14px; margin-right: 2px; color: #D8DEE9; min-width: 60px; }
  QTabBar::tab:selected { background: #3B4252; color: #ECEFF4; font-weight: 600; }
  QTabBar::tab:!selected:hover { background: #434C5E; }
  QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit { background: #2E3440; border: 1px solid #4C566A; border-radius: 4px; padding: 3px 6px; color: #ECEFF4; selection-background-color: #88C0D0; selection-color: #2E3440; }
  QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: #88C0D0; }
  QComboBox::drop-down { width: 18px; border: none; }
  QPushButton { background: #434C5E; border: 1px solid #4C566A; border-radius: 4px; padding: 5px 12px; color: #ECEFF4; }
  QPushButton:hover { background: #4C566A; border-color: #5E81AC; }
  QPushButton:pressed { background: #3B4252; }
  QPushButton:disabled { color: #616E88; background: #333845; border-color: #3B4252; }
  QCheckBox, QRadioButton { spacing: 5px; padding: 1px 0; color: #ECEFF4; }
  QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
  QCheckBox::indicator { border: 1.5px solid #81A1C1; border-radius: 3px; background: #2E3440; }
  QCheckBox::indicator:hover { border-color: #88C0D0; }
  QCheckBox::indicator:checked { background: #88C0D0; border-color: #8FBCBB; }
  QCheckBox::indicator:disabled { border-color: #4C566A; background: #333845; }
  QRadioButton::indicator { border: 1.5px solid #81A1C1; border-radius: 8px; background: #2E3440; }
  QRadioButton::indicator:hover { border-color: #88C0D0; }
  QRadioButton::indicator:checked { background: qradialgradient(cx:0.5,cy:0.5,radius:0.5,fx:0.5,fy:0.5, stop:0 #88C0D0, stop:0.55 #88C0D0, stop:0.6 #2E3440, stop:1 #2E3440); border-color: #8FBCBB; }
  QTableWidget { background: #3B4252; alternate-background-color: #434C5E; border: 1px solid #4C566A; border-radius: 4px; gridline-color: #434C5E; color: #ECEFF4; }
  QTableWidget::item { padding: 3px 4px; }
  QTableWidget::item:selected { background: #5E81AC; color: #ECEFF4; }
  QHeaderView::section { background: #2E3440; padding: 5px 8px; border: none; border-right: 1px solid #4C566A; border-bottom: 1px solid #4C566A; font-weight: 600; color: #88C0D0; }
  QHeaderView::section:last { border-right: none; }
  QProgressBar { border: 1px solid #4C566A; border-radius: 4px; background: #2E3440; text-align: center; color: #ECEFF4; }
  QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #8FBCBB, stop:1 #88C0D0); border-radius: 3px; }
  QProgressBar:disabled { color: #616E88; background: #333845; border-color: #3B4252; }
  QProgressBar:disabled::chunk { background: #4C566A; }
  QListWidget { background: #3B4252; border: 1px solid #4C566A; border-radius: 4px; padding: 2px; color: #ECEFF4; }
  QListWidget::item { padding: 3px 6px; border-radius: 3px; }
  QListWidget::item:selected { background: #5E81AC; color: #ECEFF4; }
  QDockWidget::title { background: #2E3440; padding: 4px 8px; border: 1px solid #4C566A; border-radius: 4px; text-align: left; font-weight: 600; color: #88C0D0; }
  QScrollBar:vertical { background: #2E3440; width: 10px; border: none; }
  QScrollBar::handle:vertical { background: #4C566A; border-radius: 4px; min-height: 24px; }
  QScrollBar::handle:vertical:hover { background: #5E81AC; }
  QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
  QScrollBar:horizontal { background: #2E3440; height: 10px; border: none; }
  QScrollBar::handle:horizontal { background: #4C566A; border-radius: 4px; min-width: 24px; }
  QScrollBar::handle:horizontal:hover { background: #5E81AC; }
  QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
)QSS";

static const std::array<ThemeDef, 7> kThemeCatalog = {{
  {StudioTheme::QtDefault,   "qt-default",  "Qt Default",    false, ""},
  {StudioTheme::SystemAuto,  "system",      "System (auto)", false, kLightQssStr},
  {StudioTheme::SystemLight, "light",       "Light",        false, kLightQssStr},
  {StudioTheme::SystemDark,  "dark",        "Dark",         true,  kDarkQssStr},
  {StudioTheme::GlassLight,  "glass-light", "Glass · Day",  false, kGlassLightQssStr},
  {StudioTheme::GlassDark,   "glass-dark",  "Glass · Night", true, kGlassDarkQssStr},
  {StudioTheme::Nord,        "nord",        "Nord",         true,  kNordQssStr},
}};

static const ThemeDef &themeById(StudioTheme id) {
  for (const auto &t : kThemeCatalog) if (t.id == id) return t;
  return kThemeCatalog[0];
}

static const ThemeDef &themeByKey(const QString &key) {
  for (const auto &t : kThemeCatalog)
    if (key.compare(QLatin1String(t.key), Qt::CaseInsensitive) == 0) return t;
  return kThemeCatalog[0];
}

static bool osPrefersDark() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  const auto scheme = QGuiApplication::styleHints()->colorScheme();
  if (scheme == Qt::ColorScheme::Dark)  return true;
  if (scheme == Qt::ColorScheme::Light) return false;
#endif
  return QApplication::palette().color(QPalette::Window).lightness() < 128;
}

static bool g_lastAppliedIsDark = false;
static bool lastAppliedIsDark() { return g_lastAppliedIsDark; }

static void applyStudioTheme(QApplication &app, StudioTheme id) {
  StudioTheme effective = id;
  if (effective == StudioTheme::SystemAuto) {
    effective = osPrefersDark() ? StudioTheme::SystemDark : StudioTheme::SystemLight;
  }
  const ThemeDef &def = themeById(effective);
  g_lastAppliedIsDark = def.isDark;

  QPalette p;
  if (def.isDark) {
    p.setColor(QPalette::Window,          QColor("#23262E"));
    p.setColor(QPalette::WindowText,      QColor("#E6E9EE"));
    p.setColor(QPalette::Base,            QColor("#2B2F38"));
    p.setColor(QPalette::AlternateBase,   QColor("#30343E"));
    p.setColor(QPalette::ToolTipBase,     QColor("#2B2F38"));
    p.setColor(QPalette::ToolTipText,     QColor("#E6E9EE"));
    p.setColor(QPalette::Text,            QColor("#E6E9EE"));
    p.setColor(QPalette::Button,          QColor("#2B2F38"));
    p.setColor(QPalette::ButtonText,      QColor("#E6E9EE"));
    p.setColor(QPalette::BrightText,      QColor("#FF7043"));
    p.setColor(QPalette::Highlight,       QColor("#2196F3"));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text,       QColor("#70778A"));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#70778A"));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#70778A"));
  } else {
    p.setColor(QPalette::Window,          QColor(250, 250, 250));
    p.setColor(QPalette::WindowText,      QColor(32, 32, 32));
    p.setColor(QPalette::Base,            QColor(255, 255, 255));
    p.setColor(QPalette::AlternateBase,   QColor(245, 245, 245));
    p.setColor(QPalette::ToolTipBase,     QColor(255, 255, 255));
    p.setColor(QPalette::ToolTipText,     QColor(32, 32, 32));
    p.setColor(QPalette::Text,            QColor(32, 32, 32));
    p.setColor(QPalette::Button,          QColor(248, 248, 248));
    p.setColor(QPalette::ButtonText,      QColor(32, 32, 32));
    p.setColor(QPalette::BrightText,      Qt::red);
    p.setColor(QPalette::Highlight,       QColor(33, 150, 243));
    p.setColor(QPalette::HighlightedText, Qt::white);
  }
  app.setPalette(p);
  app.setStyleSheet(QLatin1String(def.qss));
}

static StudioTheme detectInitialTheme() {
  QSettings s;
  const QString key = s.value(QStringLiteral("view/theme")).toString();
  if (!key.isEmpty()) return themeByKey(key).id;
  return StudioTheme::QtDefault;
}

class PaletteChangeWatcher : public QObject {
 public:
  using Cb = std::function<void()>;
  PaletteChangeWatcher(Cb cb, QObject *parent = nullptr)
    : QObject(parent), cb_(std::move(cb)) {}
 protected:
  bool eventFilter(QObject *obj, QEvent *ev) override {
    if (ev->type() == QEvent::ApplicationPaletteChange && cb_) cb_();
    return QObject::eventFilter(obj, ev);
  }
 private:
  Cb cb_;
};

class CerrTap : public std::streambuf {
 public:
  using OnLine = std::function<void(const std::string &)>;
  CerrTap(std::streambuf *passthrough, OnLine cb)
    : passthrough_(passthrough), onLine_(std::move(cb)) {}

 protected:
  int_type overflow(int_type c) override {
    if (c == traits_type::eof()) return traits_type::not_eof(c);
    if (passthrough_) passthrough_->sputc(static_cast<char>(c));
    if (c == '\n') {
      if (onLine_ && !buffer_.empty()) onLine_(buffer_);
      buffer_.clear();
    } else {
      buffer_.push_back(static_cast<char>(c));
    }
    return c;
  }
  std::streamsize xsputn(const char *s, std::streamsize n) override {
    if (passthrough_) passthrough_->sputn(s, n);
    for (std::streamsize i = 0; i < n; ++i) {
      if (s[i] == '\n') {
        if (onLine_ && !buffer_.empty()) onLine_(buffer_);
        buffer_.clear();
      } else {
        buffer_.push_back(s[i]);
      }
    }
    return n;
  }

 private:
  std::streambuf *passthrough_;
  OnLine onLine_;
  std::string buffer_;
};
}

class KeyboardInputFilter : public QObject {
public:
  explicit KeyboardInputFilter(std::function<void(int, bool)> callback, QObject *parent = nullptr)
      : QObject(parent), callback_(std::move(callback)) {}

protected:
  bool eventFilter(QObject *obj, QEvent *event) override {
    Q_UNUSED(obj);
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
      auto *keyEvent = static_cast<QKeyEvent *>(event);
      if (!keyEvent->isAutoRepeat() && callback_) {
        callback_(keyEvent->key(), event->type() == QEvent::KeyPress);
      }
    }
    return QObject::eventFilter(obj, event);
  }

private:
  std::function<void(int, bool)> callback_;
};

#if defined(Q_OS_LINUX) || defined(__APPLE__)
static void carla_studio_signal_trace(int sig) {
  void *frames[64];
  const int n = backtrace(frames, 64);
  const int fd = open("/tmp/carla_studio_crash.log",
                      O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd >= 0) {
    char hdr[256];
    const int len = std::snprintf(hdr, sizeof(hdr),
        "\n=== carla-studio fatal signal %d (%s) at %ld ===\n",
        sig, strsignal(sig), (long)time(nullptr));
    if (len > 0) (void)!write(fd, hdr, std::min<size_t>(static_cast<size_t>(len), sizeof(hdr)));
    backtrace_symbols_fd(frames, n, fd);
    close(fd);
  }
  std::signal(sig, SIG_DFL);
  std::raise(sig);
}
#endif

namespace {

#ifdef CARLA_STUDIO_WITH_LIBCARLA
static int carla_cli_probe_main(int argc, char *argv[]) {
  QCoreApplication app(argc, argv);
  const QStringList args = app.arguments();
  QTextStream out(stdout);
  QTextStream err(stderr);

  QString host = "localhost";
  int port = 2000;
  bool ensureStartupRig = false;
  QString vehicleBlueprintOverride;
  for (int i = 1; i < args.size(); ++i) {
    const QString a = args[i];
    if ((a == "--host" || a == "-H") && i + 1 < args.size())
      host = args[++i];
    else if ((a == "--port" || a == "-p") && i + 1 < args.size())
      port = args[++i].toInt();
    else if (a == "--ensure-startup-rig")
      ensureStartupRig = true;
    else if (a == "--vehicle-blueprint" && i + 1 < args.size())
      vehicleBlueprintOverride = args[++i].trimmed();
  }

  out << "[probe] Connecting to CARLA at " << host << ":" << port << "\n";
  out.flush();

  try {
    cc::Client client(host.toStdString(), static_cast<uint16_t>(port));
    client.SetTimeout(std::chrono::seconds(5));

    const QString serverVer = QString::fromStdString(client.GetServerVersion());
    const QString clientVer = QString::fromStdString(client.GetClientVersion());
    out << "[probe] server version : " << serverVer << "\n";
    out << "[probe] client version : " << clientVer << "\n";

    auto world  = client.GetWorld();
    auto map    = world.GetMap();
    const QString mapName = map ? QString::fromStdString(map->GetName()) : "(unknown)";
    out << "[probe] map            : " << mapName << "\n";

    auto actors   = world.GetActors();
    int vehicles  = 0;
    int walkers   = 0;
    int sensors   = 0;
    carla::SharedPtr<cc::Actor> heroActor;
    if (actors) {
      for (auto a : *actors) {
        if (!a) continue;
        const QString tid = QString::fromStdString(a->GetTypeId());
        if (tid.startsWith("vehicle."))      { ++vehicles;
          for (const auto &attr : a->GetAttributes())
            if (attr.GetId() == "role_name" && attr.GetValue() == "hero") { heroActor = a; break; }
        } else if (tid.startsWith("walker.")) ++walkers;
        else if (tid.startsWith("sensor."))  ++sensors;
      }
    }
    out << "[probe] actors         : " << (actors ? static_cast<int>(actors->size()) : 0)
        << "  (vehicles=" << vehicles
        << "  walkers=" << walkers
        << "  sensors=" << sensors << ")\n";
    if (heroActor)
      out << "[probe] hero vehicle   : " << QString::fromStdString(heroActor->GetTypeId())
          << "  id=" << heroActor->GetId() << "\n";
    else
      out << "[probe] hero vehicle   : none (fisheye preview will spawn one)\n";

    if (ensureStartupRig) {
      QString requiredBlueprint = vehicleBlueprintOverride;
      if (requiredBlueprint.trimmed().isEmpty()) {
        requiredBlueprint = QSettings()
          .value("vehicle/blueprint", "vehicle.lincoln.mkz_2017")
          .toString()
          .trimmed();
      }
      out << "[probe] ensure rig     : enabled\n";
      out << "[probe] target vehicle : " << requiredBlueprint << "\n";

      auto refreshActors = [&]() {
        actors = world.GetActors();
      };

      auto findHero = [&]() -> carla::SharedPtr<cc::Actor> {
        if (!actors) return nullptr;
        for (auto a : *actors) {
          if (!a) continue;
          const QString tid = QString::fromStdString(a->GetTypeId());
          if (!tid.startsWith("vehicle.")) continue;
          for (const auto &attr : a->GetAttributes()) {
            if (attr.GetId() == "role_name" && attr.GetValue() == "hero") {
              return a;
            }
          }
        }
        return nullptr;
      };

      auto spawnHero = [&](const QString &blueprintId) -> carla::SharedPtr<cc::Vehicle> {
        auto bps = world.GetBlueprintLibrary();
        if (!bps) return nullptr;
        const auto *bpPtr = bps->Find(blueprintId.toStdString());
        if (!bpPtr) return nullptr;
        auto bp = *bpPtr;
        if (bp.ContainsAttribute("role_name")) bp.SetAttribute("role_name", "hero");

        auto mapRef = world.GetMap();
        const auto spawnPoints = mapRef ? mapRef->GetRecommendedSpawnPoints()
                                        : std::vector<cg::Transform>{};
        for (const auto &sp : spawnPoints) {
          auto actor = world.TrySpawnActor(bp, sp);
          if (actor) {
            return std::static_pointer_cast<cc::Vehicle>(actor);
          }
        }
        return nullptr;
      };

      refreshActors();
      heroActor = findHero();

      if (heroActor) {
        const QString heroType = QString::fromStdString(heroActor->GetTypeId());
        if (heroType != requiredBlueprint) {
          out << "[probe] hero mismatch  : " << heroType
              << " (replacing with " << requiredBlueprint << ")\n";
          try { heroActor->Destroy(); } catch (...) {}
          refreshActors();
          heroActor = nullptr;
        }
      }

      if (!heroActor) {
        auto heroVeh = spawnHero(requiredBlueprint);
        if (!heroVeh) {
          err << "[probe] FAIL: could not spawn hero vehicle " << requiredBlueprint << "\n";
          err.flush();
          return 1;
        }
        heroActor = heroVeh;
        out << "[probe] hero spawned    : "
            << QString::fromStdString(heroActor->GetTypeId())
            << "  id=" << heroActor->GetId() << "\n";
      }

      auto bps = world.GetBlueprintLibrary();
      if (!bps) {
        err << "[probe] FAIL: blueprint library unavailable\n";
        err.flush();
        return 1;
      }
      const auto *fisheyeBpPtr = bps->Find("sensor.camera.rgb_fisheye");
      if (!fisheyeBpPtr) {
        err << "[probe] FAIL: sensor.camera.rgb_fisheye blueprint unavailable\n";
        err.flush();
        return 1;
      }

      struct RigCam {
        const char *role;
        cg::Transform tr;
      };
      const std::array<RigCam, 4> rig = {{
        {"fisheye_front", cg::Transform(cg::Location(2.2f,  0.0f, 1.4f), cg::Rotation( 0.0f,   0.0f, 0.0f))},
        {"fisheye_rear",  cg::Transform(cg::Location(-2.2f, 0.0f, 1.4f), cg::Rotation( 0.0f, 180.0f, 0.0f))},
        {"fisheye_left",  cg::Transform(cg::Location(0.0f, -1.0f, 1.4f), cg::Rotation( 0.0f, -90.0f, 0.0f))},
        {"fisheye_right", cg::Transform(cg::Location(0.0f,  1.0f, 1.4f), cg::Rotation( 0.0f,  90.0f, 0.0f))},
      }};

      auto countAttachedFisheye = [&](QSet<QString> *roles = nullptr) -> int {
        int c = 0;
        if (!actors || !heroActor) return 0;
        for (auto a : *actors) {
          if (!a) continue;
          const QString tid = QString::fromStdString(a->GetTypeId());
          if (tid != "sensor.camera.rgb_fisheye") continue;
          carla::SharedPtr<cc::Actor> parent;
          try { parent = a->GetParent(); } catch (...) { parent = nullptr; }
          if (!parent || parent->GetId() != heroActor->GetId()) continue;
          ++c;
          if (roles) {
            for (const auto &attr : a->GetAttributes()) {
              if (attr.GetId() == "role_name") {
                roles->insert(QString::fromStdString(attr.GetValue()));
                break;
              }
            }
          }
        }
        return c;
      };

      refreshActors();
      QSet<QString> existingRoles;
      int beforeCount = countAttachedFisheye(&existingRoles);
      out << "[probe] fisheye before : " << beforeCount << "\n";

      for (const auto &cam : rig) {
        if (existingRoles.contains(QString::fromLatin1(cam.role))) continue;
        auto bp = *fisheyeBpPtr;
        if (bp.ContainsAttribute("role_name"))    bp.SetAttribute("role_name", cam.role);
        if (bp.ContainsAttribute("image_size_x")) bp.SetAttribute("image_size_x", "800");
        if (bp.ContainsAttribute("image_size_y")) bp.SetAttribute("image_size_y", "450");
        if (bp.ContainsAttribute("fov"))          bp.SetAttribute("fov", "180");
        if (bp.ContainsAttribute("lens_model"))   bp.SetAttribute("lens_model", "fisheye-equidistant");
        try {
          (void)world.TrySpawnActor(bp, cam.tr, heroActor.get());
        } catch (...) {}
      }

      refreshActors();
      QSet<QString> finalRoles;
      const int finalCount = countAttachedFisheye(&finalRoles);
      out << "[probe] fisheye after  : " << finalCount << "\n";
      out << "[probe] fisheye roles  : " << finalRoles.values().join(", ") << "\n";

      if (finalCount < 4
          || !finalRoles.contains("fisheye_front")
          || !finalRoles.contains("fisheye_rear")
          || !finalRoles.contains("fisheye_left")
          || !finalRoles.contains("fisheye_right")) {
        err << "[probe] FAIL: fisheye rig incomplete\n";
        err.flush();
        return 1;
      }
    }

    const bool versionMatch = (serverVer == clientVer);
    out << "[probe] version match  : " << (versionMatch ? "yes" : "NO — mismatch may cause crashes") << "\n";
    out << "[probe] PASS\n";
    out.flush();
    return 0;
  } catch (const std::exception &ex) {
    err << "[probe] FAIL: " << QString::fromStdString(ex.what()) << "\n";
    err.flush();
    return 1;
  } catch (...) {
    err << "[probe] FAIL: unknown exception\n";
    err.flush();
    return 1;
  }
}
#endif // CARLA_STUDIO_WITH_LIBCARLA

bool dispatchSubcommand(int argc, char *argv[]) {
  if (argc < 2) return false;
  const std::string sub = argv[1];

  if (sub == "vehicle-import") {
    std::exit(runVehicleImportCli(argc, argv));
  }

  std::vector<char *> sub_argv;
  sub_argv.reserve(static_cast<size_t>(argc - 1));
  sub_argv.push_back(argv[0]);
  for (int i = 2; i < argc; ++i) sub_argv.push_back(argv[i]);
  sub_argv.push_back(nullptr);
  const int sub_argc = static_cast<int>(sub_argv.size()) - 1;

  if      (sub == "cleanup")                  std::exit(carla_cli_cleanup_main(sub_argc, sub_argv.data()));
  else if (sub == "setup" || sub == "build")  std::exit(carla_cli_setup_main(sub_argc, sub_argv.data()));
  else if (sub == "start" || sub == "launch") std::exit(carla_cli_start_main(sub_argc, sub_argv.data()));
  else if (sub == "stop")                     std::exit(carla_cli_stop_main(sub_argc, sub_argv.data()));
  else if (sub == "load-additional-maps")     std::exit(carla_cli_maps_main(sub_argc, sub_argv.data()));
  else if (sub == "sensor")                   std::exit(carla_cli_sensor_main(sub_argc, sub_argv.data()));
  else if (sub == "adas-demo")               std::exit(carla_cli_adas_demo_main(sub_argc, sub_argv.data()));
  else if (sub == "actuate")                  std::exit(carla_cli_actuate_main(sub_argc, sub_argv.data()));
  else if (sub == "healthcheck")              std::exit(carla_cli_healthcheck_main(sub_argc, sub_argv.data()));
#ifdef CARLA_STUDIO_WITH_LIBCARLA
  else if (sub == "probe")                    std::exit(carla_cli_probe_main(sub_argc, sub_argv.data()));
#endif
  else if (sub == "cosim")                   std::exit(carla_cli_cosim_main(sub_argc, sub_argv.data()));
  else if (sub == "preview")                 std::exit(carla_cli_preview_main(sub_argc, sub_argv.data()));
  else if (sub == "scenario")                std::exit(carla_cli_scenario_main(sub_argc, sub_argv.data()));
  else if (sub == "keepalive")               std::exit(carla_cli_keepalive_main(sub_argc, sub_argv.data()));
  else if (sub == "camera-test")             std::exit(carla_cli_camera_test_main(sub_argc, sub_argv.data()));
  else if (sub == "stack")                   std::exit(carla_cli_stack_main(sub_argc, sub_argv.data()));
  else if (sub == "codegen")                 std::exit(carla_cli_codegen_main(sub_argc, sub_argv.data()));
  else if (sub == "run-test-suite") {
#if defined(Q_OS_WIN)
    const QString suitePath =
        QFileInfo(QString::fromLocal8Bit(argv[0])).absolutePath()
        + "/carla-studio-test-suite.exe";
    QStringList testArgs;
    for (int i = 1; i < sub_argc; ++i)
      testArgs.push_back(QString::fromLocal8Bit(sub_argv[static_cast<size_t>(i)]));
    QProcess testSuite;
    testSuite.start(suitePath, testArgs);
    if (!testSuite.waitForStarted()) {
      QTextStream(stderr) << "carla-studio: failed to start test suite '"
                          << suitePath << "': " << testSuite.errorString() << "\n";
      std::_Exit(127);
    }
    if (!testSuite.waitForFinished(-1)) {
      QTextStream(stderr) << "carla-studio: test suite failed: "
                          << testSuite.errorString() << "\n";
      std::_Exit(126);
    }
    std::exit(testSuite.exitStatus() == QProcess::NormalExit
                  ? testSuite.exitCode()
                  : 128);
#else
    char selfPath[4096] = {0};
    const ssize_t n = ::readlink("/proc/self/exe", selfPath, sizeof(selfPath) - 1);
    std::string dir = (n > 0) ? (selfPath[n] = '\0', std::string(selfPath)) : std::string(".");
    const auto pos = dir.find_last_of('/');
    if (pos != std::string::npos) dir.resize(pos);
    const std::string fullPath = dir + "/carla-studio-test-suite";
    ::execv(fullPath.c_str(), sub_argv.data());
    std::fprintf(stderr, "carla-studio: failed to exec test suite '%s': %s\n",
                 fullPath.c_str(), std::strerror(errno));
    std::_Exit(126);
#endif
  }
  else if (sub == "help" || sub == "--help" || sub == "-h") {
    std::printf(
      "carla-studio - CARLA Studio dispatcher\n\n"
      "  carla-studio                                   open the GUI (default)\n"
      "  carla-studio --map mcity                       open GUI preset to McityMap_Main + MKZ and auto-START\n"
      "  carla-studio --launch-mcity-mkz                open GUI preset to McityMap_Main + MKZ and auto-START\n"
      "  carla-studio vehicle-import [...]              one-shot import + cook + drive + zip\n"
      "  carla-studio cleanup                           kill stale CARLA Studio / UE processes\n"
      "  carla-studio run-test-suite [--update-documentation]  run full test suite\n"
      "  carla-studio setup --directory <dir> --release <ver>  download CARLA binary\n"
      "  carla-studio build --directory <dir> --branch <b> [--engine <path>]  build from source\n"
      "  carla-studio start [--map <map>] [--port <rpc>]  launch CARLA simulator\n"
      "  carla-studio stop                              stop running CARLA simulator\n"
      "  carla-studio load-additional-maps <provider>   install community maps (mcity|apollo)\n"
      "  carla-studio sensor fisheye --configure        print fisheye JSON config\n"
      "  carla-studio sensor fisheye --viewport         open calibration viewport\n"
      "  carla-studio adas-demo [--list|--run ID [--manual]]  play an ADAS scenario with the L5 driver or your controller\n"
      "  carla-studio actuate sae-l5|l4|l3|l2|l1|l0    set SAE autonomy level\n"
      "  carla-studio actuate sae-l1 --keyboard         L1 with keyboard ego control\n"
      "  carla-studio healthcheck [--host h] [--port p] environment & connectivity check\n"
      "  carla-studio probe [--host h] [--port p]    libcarla API probe (version/map/actors)\n"
      "  carla-studio cosim [--directory <dir>]        TeraSim co-simulation\n"
      "  carla-studio preview [--directory <dir>]      ROS2 preview control\n"
      "  carla-studio scenario [--scenario <s>]        TeraSim scenario\n"
      "  carla-studio keepalive [disable|enable|status|run]  system keepalive\n"
      "  carla-studio camera-test [--list|--preset ID|--vendor NAME|--modes all]  stream camera presets, print bandwidth\n"
      "  carla-studio codegen templates|sensor-rig|dbc [...]  generate code from editable templates\n"
      "  carla-studio stack [--terminator]             launch full cosim stack\n"
      "  carla-studio stop --full                      stop full stack\n"
      "  carla-studio help                              this message\n");
    std::fflush(stdout);
    std::exit(0);
  }
  else return false;

  return true;
}

static void applyEnvironmentDefaults() {
  QSettings app;

  QString iniPath = QCoreApplication::applicationDirPath() + "/cfg/env.ini";
#ifdef Q_OS_MACOS
  // In a .app bundle, data lives in Contents/Resources (Contents/MacOS is sealed by codesign).
  if (!QFileInfo::exists(iniPath))
    iniPath = QCoreApplication::applicationDirPath() + "/../Resources/cfg/env.ini";
#endif
  const bool hasIni = QFileInfo::exists(iniPath);

  // Read from env.ini if present, otherwise return the hardcoded fallback.
  // Opens QSettings lazily per call; files this small are re-read from OS cache.
  const auto iniStr = [&](const QString &key, const QString &def) -> QString {
    if (!hasIni) return def;
    return QSettings(iniPath, QSettings::IniFormat).value(key, def).toString().trimmed();
  };
  const auto setDefault = [&](const QString &key, const QVariant &val) {
    if (!app.contains(key)) app.setValue(key, val);
  };
  const auto boolStr = [](const QString &s) -> bool {
    const QString lo = s.toLower();
    return lo == "true" || lo == "1" || lo == "yes";
  };

  if (!app.contains("render/quality_epic") && !app.contains("render/quality_low")) {
    const QString q = iniStr("render/quality", "Epic");
    app.setValue("render/quality_epic", q.compare("Epic", Qt::CaseInsensitive) == 0);
    app.setValue("render/quality_low",  q.compare("Low",  Qt::CaseInsensitive) == 0);
  }
  setDefault("render/launch_profile", boolStr(iniStr("render/offscreen", "true")) ? "headless" : "windowed");
  setDefault("render/no_sound",      boolStr(iniStr("render/no_sound",     "false")));
  setDefault("render/prefer_nvidia", boolStr(iniStr("render/prefer_nvidia", "true")));
  setDefault("render/window_small",  boolStr(iniStr("render/window_small", "false")));

  const QString defaultRuntime = iniStr("runtime/default_target", "").toLower();
  const QString defaultHost = iniStr("runtime/default_host", "").trimmed();
  if (!defaultHost.isEmpty()) {
    setDefault("carla/last_host", defaultHost);
    QStringList remoteHosts = app.value("remote/hosts").toStringList();
    if (!remoteHosts.contains(defaultHost)) {
      remoteHosts << defaultHost;
      app.setValue("remote/hosts", remoteHosts);
    }
    QSettings legacyApp("CARLA", "CARLAStudio");
    QStringList legacyHosts = legacyApp.value("remote/hosts").toStringList();
    if (!legacyHosts.contains(defaultHost)) {
      legacyHosts << defaultHost;
      legacyApp.setValue("remote/hosts", legacyHosts);
    }
  }
  if (!app.contains("carla/last_runtime")) {
    if ((defaultRuntime == "remote" || defaultRuntime == "remotehost") && !defaultHost.isEmpty()) {
      app.setValue("carla/last_runtime", QString("%1 (remote)").arg(defaultHost));
    } else if (defaultRuntime == "container" || defaultRuntime == "docker") {
      app.setValue("carla/last_runtime", QStringLiteral("container"));
    } else if (defaultRuntime == "local" || defaultRuntime == "localhost") {
      app.setValue("carla/last_runtime", QStringLiteral("localhost"));
    }
  }
  setDefault("preview/auto_fisheye4_on_start",
             boolStr(iniStr("runtime/auto_fisheye4_on_start", "false")));

  if (qgetenv("CARLA_ROOT").isEmpty()) {
    // Load from env.ini — do NOT check isDir() locally; the path may live on a
    // remote host and won't exist on this machine.
    const QString root = iniStr("carla/root_path", "");
    if (!root.isEmpty())
      qputenv("CARLA_ROOT", root.toLocal8Bit());
  }
  // Fallback: restore from last GUI session persisted in QSettings.
  if (qgetenv("CARLA_ROOT").isEmpty()) {
    const QString saved = QSettings().value("carla/last_root").toString().trimmed();
    if (!saved.isEmpty())
      qputenv("CARLA_ROOT", saved.toLocal8Bit());
  }
}

struct GuiLaunchOverrides {
  QString carlaRoot;
  QString runtime;
  QString host;
  QString map;
  QString remoteUser;
  QString remotePass;
  QString remoteBindAddress;
  int port = -1;
  bool launchMcityMkz = false;
};

static GuiLaunchOverrides parseGuiLaunchOverrides(int argc, char *argv[]) {
  GuiLaunchOverrides o;
  for (int i = 1; i < argc; ++i) {
    const QString a = QString::fromLocal8Bit(argv[i]);
    auto next = [&](QString &out) -> bool {
      if (i + 1 >= argc) return false;
      out = QString::fromLocal8Bit(argv[++i]).trimmed();
      return !out.isEmpty();
    };
    if (a == "--carla-root") {
      (void)next(o.carlaRoot);
    } else if (a == "--runtime") {
      (void)next(o.runtime);
      o.runtime = o.runtime.toLower();
    } else if (a == "--host" || a == "--remote-host") {
      (void)next(o.host);
      if (o.runtime.isEmpty())   // both --host and --remote-host imply remote
        o.runtime = "remote";
    } else if (a == "--map") {
      (void)next(o.map);
      const QString low = o.map.trimmed().toLower();
      if (low == "mcity") {
        o.map = QStringLiteral("McityMap_Main");
        o.launchMcityMkz = true;
      }
    } else if (a == "--remote-user") {
      (void)next(o.remoteUser);
    } else if (a == "--remote-pass") {
      (void)next(o.remotePass);
    } else if (a == "--remote-bind-address") {
      (void)next(o.remoteBindAddress);
    } else if ((a == "--port" || a == "-p") && i + 1 < argc) {
      bool ok = false;
      const int p = QString::fromLocal8Bit(argv[++i]).toInt(&ok);
      if (ok && p > 0 && p <= 65535) o.port = p;
    } else if (a == "--launch-mcity-mkz" || a == "--mcity-mkz") {
      o.launchMcityMkz = true;
    }
  }
  return o;
}

}

// While a sensor is being configured (Assembly), the previews stop decoding and drawing frames.
static std::atomic<bool> g_previewsPaused{false};

int main(int argc, char *argv[]) {
  if (dispatchSubcommand(argc, argv)) return 0;

  const GuiLaunchOverrides guiOverrides = parseGuiLaunchOverrides(argc, argv);

#if defined(Q_OS_LINUX) || defined(__APPLE__)
  for (int s : {SIGSEGV, SIGBUS, SIGABRT, SIGFPE, SIGILL}) {
    std::signal(s, carla_studio_signal_trace);
  }
#endif

  std::set_terminate([]() {
    // Guard against recursive terminate (e.g. from pthread_exit unwinding).
    static std::atomic<int> depth{0};
    if (depth.fetch_add(1) > 0) {
      // Recursive terminate — bail out immediately to avoid infinite loop.
      std::_Exit(3);
    }

    // Identify exception info before doing anything else.
    std::string exType, exWhat;
    if (auto eptr = std::current_exception()) {
      try {
        std::rethrow_exception(eptr);
      } catch (const std::exception &e) {
        exType = typeid(e).name();
        exWhat = e.what();
      } catch (...) {
        exType = "<non-std exception>";
      }
    }

#ifndef Q_OS_WIN
    // Print backtrace to identify the call site.
    void *frames[64];
    int nframes = backtrace(frames, 64);
    std::fprintf(stderr, "[carla-studio] terminate: backtrace (%d frames):\n", nframes);
    backtrace_symbols_fd(frames, nframes, 2 /*stderr*/);
    std::fflush(stderr);
#endif

    // If the uncaught exception is on a libcarla background thread (not the
    // Qt event-loop thread), exit just that thread so the UI keeps running.
    QThread *qt = qApp ? qApp->thread() : nullptr;
    const bool onQtThread = !qt || (QThread::currentThread() == qt);
    std::fprintf(stderr,
        "[carla-studio] terminate: onQtThread=%d type=%s what=%s\n",
        (int)onQtThread, exType.c_str(), exWhat.c_str());
    std::fflush(stderr);

#ifndef Q_OS_WIN
    if (!onQtThread) {
      std::fprintf(stderr,
        "[carla-studio] WARNING: uncaught exception on libcarla background thread"
        " — killing thread, UI continues.\n");
      std::fflush(stderr);
      // pthread_exit() re-triggers terminate via _Unwind_ForcedUnwind.
      // Workaround: restore default terminate first, then have a helper thread
      // cancel us so the cancellation unwind runs under the default handler.
      std::set_terminate(std::abort);
      pthread_t self = pthread_self();
      pthread_t killer;
      pthread_create(&killer, nullptr, [](void *arg) -> void * {
        ::usleep(1000); // give terminate handler time to reach pause()
        pthread_cancel(*static_cast<pthread_t *>(arg));
        return nullptr;
      }, &self);
      pthread_detach(killer);
      // Enable cancellation on this thread and park at a cancellation point.
      pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, nullptr);
      pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, nullptr);
      while (true) ::pause(); // cancelled by killer thread above
    }
#else
    (void)onQtThread;   // no per-thread cancellation on Windows: the process exits
#endif

    // On the Qt main thread we cannot recover — exit the whole process.
    std::fprintf(stderr,
      "\n[carla-studio] FATAL: uncaught C++ exception on Qt thread.\n"
      "             type: %s\n"
      "             what: %s\n",
      exType.c_str(), exWhat.c_str());
    std::_Exit(1);
  });

  // Prefer hardware-accelerated OpenGL rendering.  Qt auto-falls back to
  // llvmpipe/software when no GPU driver is present, so this is safe on
  // CPU-only machines.  Must be set before QApplication is constructed.
  QApplication::setAttribute(Qt::AA_UseDesktopOpenGL, true);
  {
    QSurfaceFormat fmt;
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    QSurfaceFormat::setDefaultFormat(fmt);
  }

#ifdef Q_OS_LINUX
  // Capture / CLI automation on a box with no display (SSH session, container, CI): render
  // off-screen instead of failing with "no Qt platform plugin could be initialized". A caller
  // that chose a platform, or has a display, is left alone.
  if (qEnvironmentVariableIsEmpty("DISPLAY") && qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
      && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "offscreen");
#endif

#ifdef Q_OS_MACOS
  // Qt3D's Metal backend draws nothing inside a dialog's window container (the Calibration View
  // stayed black); its OpenGL backend draws it. A QT3D_RENDERER set by the user still wins.
  if (!qEnvironmentVariableIsSet("QT3D_RENDERER")) qputenv("QT3D_RENDERER", "opengl");
#endif
  QApplication app(argc, argv);
  app.setApplicationName("CARLA Studio");
  app.setApplicationDisplayName("CARLA Studio");
  app.setOrganizationName("CARLA Simulator");

  std::vector<QWidget *> simRequiredButtons;
  auto setSimReachable = [&simRequiredButtons](bool reachable) {
    for (auto *b : simRequiredButtons) {
      if (b) b->setEnabled(reachable);
    }
  };

  QIcon studioAppIcon;
  {
    QFile f(QStringLiteral(":/icons/carla-studio-1024.png"));
    if (f.open(QIODevice::ReadOnly)) {
      QPixmap pm;
      if (pm.loadFromData(f.readAll())) {
        for (int sz : {16, 24, 32, 48, 64, 128, 256, 512})
          studioAppIcon.addPixmap(pm.scaled(sz, sz, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        studioAppIcon.addPixmap(pm);
      }
    }
  }
  if (!studioAppIcon.isNull())
    app.setWindowIcon(studioAppIcon);
#if defined(Q_OS_LINUX)
  QGuiApplication::setDesktopFileName(QStringLiteral("carla-studio"));
#endif

  std::signal(SIGINT, HandleStudioTerminationSignal);
  std::signal(SIGTERM, HandleStudioTerminationSignal);
#ifdef SIGHUP
  std::signal(SIGHUP, HandleStudioTerminationSignal);
#endif
  app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

  QCoreApplication::setOrganizationName("CARLA Simulator");
  QCoreApplication::setOrganizationDomain("carla.org");
  QCoreApplication::setApplicationName("CARLA Studio");

  applyEnvironmentDefaults();

  StudioTheme currentTheme = detectInitialTheme();
  applyStudioTheme(app, currentTheme);
  bool darkMode = lastAppliedIsDark();

  auto reapplyCurrentTheme = [&]() {
    if (currentTheme == StudioTheme::SystemAuto) {
      applyStudioTheme(app, currentTheme);
      darkMode = lastAppliedIsDark();
    }
  };
  app.installEventFilter(new PaletteChangeWatcher(reapplyCurrentTheme, &app));
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  QObject::connect(QGuiApplication::styleHints(),
                   &QStyleHints::colorSchemeChanged,
                   &app, [reapplyCurrentTheme](Qt::ColorScheme) {
                     reapplyCurrentTheme();
                   });
#endif

  QMainWindow window;
  if (!studioAppIcon.isNull())
    window.setWindowIcon(studioAppIcon);
  window.setWindowTitle("CARLA Studio");

  const int phoneWidthTarget  = 520;
  const int phoneHeightTarget = 960;
  QRect availableGeometry(0, 0, phoneWidthTarget, phoneHeightTarget);
  if (QScreen *screen = app.primaryScreen()) {
    availableGeometry = screen->availableGeometry();
  }
  const int fixedWidth  = std::min(phoneWidthTarget,  availableGeometry.width());
  const int fixedHeight = std::min(phoneHeightTarget, availableGeometry.height());
  const int startX = availableGeometry.x() + std::max(0, (availableGeometry.width()  - fixedWidth)  / 2);
  const int startY = availableGeometry.y() + std::max(0, (availableGeometry.height() - fixedHeight) / 2);
  window.setGeometry(startX, startY, fixedWidth, fixedHeight);
  window.setFixedSize(fixedWidth, fixedHeight);

  QTabWidget *tabs = new QTabWidget();

  QWidget *healthCheckPage = new QWidget();
  QVBoxLayout *healthCheckPageOuterLayout = nullptr;

  QWidget *w1 = new QWidget();
  QGridLayout *l1 = new QGridLayout();

  QGroupBox *launchGroup = new QGroupBox();   // under the "Console" heading, as Sense and Actuate have theirs
  QVBoxLayout *launchLayout = new QVBoxLayout();

  auto discoverCarlaRoot = []() -> QString {
    const QString home = QDir::homePath();
    QStringList candidates;
    for (const QString &dir : { home + "/carla", QString("/opt/carla"), QString("/simulators/carla") }) {
      QDir d(dir);
      if (!d.exists()) continue;
      candidates << d.absolutePath();
      for (const QString &sub : d.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed)) {
        const QString subPath = d.absoluteFilePath(sub);
        candidates << subPath;
        QDir ss(subPath);
        for (const QString &deep : ss.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed)) {
          candidates << ss.absoluteFilePath(deep);
        }
      }
    }
    QString bestUnreal, bestUE5, bestUE4;
    for (const QString &c : candidates) {
      if (QFileInfo(c + "/CarlaUnreal.sh").isFile() && bestUnreal.isEmpty()) bestUnreal = c;
      if (QFileInfo(c + "/CarlaUE5.sh").isFile()    && bestUE5.isEmpty())    bestUE5    = c;
      if (QFileInfo(c + "/CarlaUE4.sh").isFile()    && bestUE4.isEmpty())    bestUE4    = c;
    }
    if (!bestUnreal.isEmpty()) return bestUnreal;
    if (!bestUE5.isEmpty())    return bestUE5;
    if (!bestUE4.isEmpty())    return bestUE4;
    return QString();
  };

  // For remote-runtime sessions (last_runtime saved in QSettings) do NOT
  // override the saved remote CARLA path with a locally-discovered install.
  // The path lives on the remote host and won't have local .sh launchers.
  const bool savedRuntimeIsRemote = []() -> bool {
    const QString r = QSettings().value("carla/last_runtime").toString();
    return r.endsWith("(remote)") || r == "remote";
  }();

  QString root_str = QString::fromLocal8Bit(qgetenv("CARLA_ROOT"));
  if (!savedRuntimeIsRemote) {
    const bool envHasUnreal = !root_str.isEmpty()
                              && QFileInfo(root_str + "/CarlaUnreal.sh").isFile();
    if (!envHasUnreal) {
      const QString discovered = discoverCarlaRoot();
      const bool discoveredHasUnreal = !discovered.isEmpty()
                                       && QFileInfo(discovered + "/CarlaUnreal.sh").isFile();
      const bool envValid = !root_str.isEmpty() &&
        (QFileInfo(root_str + "/CarlaUE4.sh").isFile() ||
         QFileInfo(root_str + "/CarlaUE5.sh").isFile() ||
         QFileInfo(root_str + "/CarlaUnreal.sh").isFile() ||
         QFileInfo(root_str + "/Unreal/CarlaUnreal/Source").isDir() ||
         QFileInfo(root_str + "/Unreal/CarlaUE4/Source").isDir() ||
         QFileInfo(root_str + "/Unreal/CarlaUE5/Source").isDir());
      if (!envValid && (discoveredHasUnreal || !discovered.isEmpty())) {
        root_str = discovered;
      }
    }
  }

  QLineEdit *carla_root_path = new QLineEdit();
  carla_root_path->setPlaceholderText(
    "Enter $CARLA_ROOT path or 👆 bottom right of this page");
  carla_root_path->setToolTip(
    "Path to your CARLA install (the directory that holds CarlaUE4.sh, "
    "CarlaUE5.sh, or CarlaUnreal.sh). Use Cfg → Install / Update CARLA "
    "to fetch one.");
  {
    QPalette pal = carla_root_path->palette();
    pal.setColor(QPalette::PlaceholderText, QColor(0, 0, 0, 153));
    carla_root_path->setPalette(pal);
  }
  carla_root_path->setText(root_str);

  QFormLayout *launchForm = new QFormLayout();
  launchForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
  launchForm->setFormAlignment(Qt::AlignTop | Qt::AlignLeft);
  launchForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  launchForm->setHorizontalSpacing(8);
  launchForm->setVerticalSpacing(8);

  QLabel *rootPathLabel = new QLabel("CARLA root:");
  launchForm->addRow(rootPathLabel, carla_root_path);

  // ── Vehicle: first scenario row ─────────────────────────────────────────
  QComboBox *egoVehicleCombo = new QComboBox();
  egoVehicleCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  egoVehicleCombo->setToolTip("CARLA blueprint ID of the ego vehicle to spawn at simulation start.");
  using VehiclePair = QPair<QString, QString>;
  static const QList<VehiclePair> kHomeVehicles = {
    {"Lincoln MKZ 2017",       "vehicle.lincoln.mkz_2017"},
    {"Lincoln MKZ 2020",       "vehicle.lincoln.mkz_2020"},
    {"Mini Cooper S",          "vehicle.mini.cooper_s"},
    {"Dodge Charger",          "vehicle.dodge.charger"},
    {"Dodge Charger (Police)", "vehicle.dodgecop.charger"},
    {"Nissan Patrol",          "vehicle.nissan.patrol"},
    {"Ford Mustang",           "vehicle.ue4.ford.mustang"},
    {"Ford Crown Victoria",    "vehicle.ue4.ford.crown"},
    {"BMW Gran Tourer",        "vehicle.ue4.bmw.grantourer"},
    {"Audi TT",                "vehicle.ue4.audi.tt"},
    {"Mercedes CCC",           "vehicle.ue4.mercedes.ccc"},
    {"Chevrolet Impala",       "vehicle.ue4.chevrolet.impala"},
    {"Ford Ambulance",         "vehicle.ambulance.ford"},
    {"Mercedes Sprinter",      "vehicle.sprinter.mercedes"},
    {"Mitsubishi Fuso",        "vehicle.fuso.mitsubishi"},
    {"Fire Truck",             "vehicle.firetruck.actors"},
    {"Carla Cola",             "vehicle.carlacola.actors"},
    {"Ford Taxi",              "vehicle.taxi.ford"},
  };
  for (const auto &v : kHomeVehicles)
    egoVehicleCombo->addItem(v.first, v.second);
  {
    const QString saved = QSettings().value("vehicle/blueprint", "vehicle.lincoln.mkz_2017").toString();
    bool found = false;
    for (int i = 0; i < egoVehicleCombo->count(); ++i) {
      if (egoVehicleCombo->itemData(i).toString() == saved) {
        egoVehicleCombo->setCurrentIndex(i); found = true; break;
      }
    }
    if (!found) egoVehicleCombo->setCurrentIndex(0);
  }
  QObject::connect(egoVehicleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
    &window, [egoVehicleCombo](int) {
      QSettings().setValue("vehicle/blueprint", egoVehicleCombo->currentData().toString());
    });
  launchForm->addRow(new QLabel("Vehicle:"), egoVehicleCombo);

  QWidget *scenarioField = new QWidget();
  QHBoxLayout *scenarioLayout = new QHBoxLayout(scenarioField);
  scenarioLayout->setContentsMargins(0, 0, 0, 0);
  scenarioLayout->setSpacing(4);
  QComboBox *scenarioSelect = new QComboBox();
  scenarioSelect->setToolTip(
    "Map loaded into the simulator at start. Refresh (⟳) repopulates "
    "from the running sim; + Maps installs additional packs.");

  scenarioSelect->addItems(QStringList() << "Town10HD_Opt");
  scenarioSelect->setCurrentIndex(0);
  scenarioSelect->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  scenarioLayout->addWidget(scenarioSelect, 1);
  QPushButton *refreshScenarioBtn = new QPushButton("⟳");
  refreshScenarioBtn->setToolTip(
    "Re-query the running sim for available maps. No-op when CARLA "
    "isn't reachable.");
  refreshScenarioBtn->setFixedWidth(34);
  QPushButton *loadMapsBtn = new QPushButton("+ Maps");
  loadMapsBtn->setToolTip(
    "Browse CARLA releases and install the matching AdditionalMaps pack "
    "into your CARLA_ROOT (or follow the source-build ingestion guide "
    "if this is a source install).");
  loadMapsBtn->setFixedHeight(refreshScenarioBtn->sizeHint().height());
  scenarioLayout->addWidget(loadMapsBtn);
  scenarioLayout->addWidget(refreshScenarioBtn);
  launchForm->addRow(new QLabel("Map:"), scenarioField);

  QAction *optRenderOffscreen = new QAction("Headless, no server window (-RenderOffScreen) (default)", &window);
  optRenderOffscreen->setCheckable(true);

  QAction *optWindowSmall = new QAction("Windowed 640×480", &window);
  optWindowSmall->setCheckable(true);
  QAction *optQualityEpic = new QAction("Quality Epic (-quality-level=Epic)", &window);
  optQualityEpic->setCheckable(true);
  QAction *optQualityLow = new QAction("Quality Low (-quality-level=Low)", &window);
  optQualityLow->setCheckable(true);
  QAction *optNoSound = new QAction("No Sound (-nosound)", &window);
  optNoSound->setCheckable(true);
  QAction *optRos2 = new QAction("ROS Native (--ros2)", &window);
  optRos2->setCheckable(true);
  // CARLA 1.0 selects the DDS middleware with -rmw= (fastdds is the default).
  QAction *optRosCyclone = new QAction("ROS DDS: CycloneDDS (-rmw=cyclonedds)", &window);
  optRosCyclone->setCheckable(true);
  optRosCyclone->setToolTip("CARLA 1.0 only; applies when ROS Native is on. Default middleware is Fast DDS.");
  QActionGroup *viewportProfileGroup = new QActionGroup(&window);
  viewportProfileGroup->setExclusive(true);
  QMenu *viewportProfileMenu = new QMenu("Viewport profile (CARLA 1.0)", &window);
  {
    QAction *def = viewportProfileMenu->addAction("(server default)");
    def->setCheckable(true); def->setChecked(true);
    viewportProfileGroup->addAction(def);
    for (const QString &pn : studio::sensors::builtinProfileNames()) {
      QAction *a = viewportProfileMenu->addAction(pn);
      a->setCheckable(true); a->setData(pn);
      viewportProfileGroup->addAction(a);
    }
  }
  QAction *optPreferNvidia = new QAction("Prefer NVIDIA (-prefernvidia)", &window);
  optPreferNvidia->setCheckable(true);

  optPreferNvidia->setChecked(true);
  {
    const bool savedExplicit = QSettings().contains("render/prefer_nvidia");
    if (savedExplicit) {
      optPreferNvidia->setChecked(QSettings().value("render/prefer_nvidia").toBool());
    }
    QProcess nv;
    nv.setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    nv.start("/usr/bin/nvidia-smi", QStringList() << "-L");
    const bool finished = nv.waitForFinished(1500);
    if (!finished) {
      nv.kill();
      nv.waitForFinished(500);
    }
    const bool ok = finished
                    && nv.exitStatus() == QProcess::NormalExit
                    && nv.exitCode() == 0;
    const QString out = ok
        ? QString::fromLocal8Bit(nv.readAllStandardOutput()).trimmed()
        : QString();
    if (!out.isEmpty()) {
      optPreferNvidia->setToolTip(
          QString("Auto-enabled - NVIDIA GPU detected:\n%1\n\nToggle off if "
                  "you want CARLA to pick its own renderer (llvmpipe fallback).")
              .arg(out));
    } else {
      optPreferNvidia->setToolTip(
          "Default-on. Forces CARLA to use the NVIDIA Vulkan driver instead "
          "of the llvmpipe software fallback (which produces ~0 % GPU load "
          "and an unusably slow simulator). Toggle off only if you don't "
          "have an NVIDIA card.");
    }
  }
  QObject::connect(optPreferNvidia, &QAction::toggled, &window, [](bool on) {
    QSettings().setValue("render/prefer_nvidia", on);
  });
  QAction *optDriverInApp = new QAction("In-app LibCarla driver (default)", &window);
  optDriverInApp->setCheckable(true);
  QAction *optDriverPython = new QAction("Python manual_control.py (optional)", &window);
  optDriverPython->setCheckable(true);
#ifdef CARLA_STUDIO_WITH_LIBCARLA
  optDriverInApp->setChecked(true);
  optDriverPython->setChecked(false);
#else
  optDriverInApp->setChecked(false);
  optDriverInApp->setEnabled(false);
  optDriverInApp->setText("In-app LibCarla driver (unavailable: carla-client not linked)");
  optDriverPython->setChecked(false);
#endif

  QComboBox *driverViewMode = new QComboBox();
  driverViewMode->addItems(QStringList()
    << "First Person" << "Third Person" << "Cockpit" << "Bird Eye");
  driverViewMode->setCurrentText("Third Person");
  driverViewMode->setVisible(false);

  QPushButton *fpvBtn = new QPushButton("Driver");
  QPushButton *tpvBtn = new QPushButton("Chase");
  QPushButton *cpvBtn = new QPushButton("Cockpit");
  QPushButton *bevBtn = new QPushButton("Bird Eye View");
  for (QPushButton *b : {fpvBtn, tpvBtn, cpvBtn, bevBtn}) {
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    b->setMinimumWidth(0);
  }
  fpvBtn->setToolTip(
    "<b>Driver view</b> (a.k.a. FPV / first-person)<br>"
    "Camera at the driver's eye position, looking forward through the "
    "windshield. The natural viewpoint for evaluating perception models "
    "the way a human would see the road. Click to open a live RGB camera "
    "viewer at this perspective.");
  tpvBtn->setToolTip(
    "<b>Chase view</b> (a.k.a. TPV / third-person)<br>"
    "Camera follows the vehicle from behind and slightly above - same "
    "framing most driving games default to. Useful when you want to see "
    "the ego car in context with traffic and lane geometry.");
  cpvBtn->setToolTip(
    "<b>Cockpit view</b> (a.k.a. CPV)<br>"
    "Interior framing - driver display, infotainment, windshield, and "
    "partial A-pillars visible. Closest to what a human sees when "
    "driving; narrower effective FOV than Driver view.");
  bevBtn->setToolTip(
    "<b>BEV - Bird's-Eye View</b><br>"
    "Standard automotive industry term for the top-down camera. Camera "
    "straight overhead looking down. Used for path planning review, "
    "occupancy-grid visualisation, BEV perception models, and screenshots "
    "that show the intersection geometry around the ego vehicle.");
  fpvBtn->setCheckable(true);
  tpvBtn->setCheckable(true);
  cpvBtn->setCheckable(true);
  bevBtn->setCheckable(true);
  simRequiredButtons.push_back(fpvBtn);
  simRequiredButtons.push_back(tpvBtn);
  simRequiredButtons.push_back(cpvBtn);
  simRequiredButtons.push_back(bevBtn);
  for (QPushButton *b : {fpvBtn, tpvBtn, cpvBtn, bevBtn}) b->setEnabled(false);

  auto *viewBtnGroup = new QButtonGroup(&window);
  viewBtnGroup->setExclusive(true);
  viewBtnGroup->addButton(fpvBtn);
  viewBtnGroup->addButton(tpvBtn);
  viewBtnGroup->addButton(cpvBtn);
  viewBtnGroup->addButton(bevBtn);

  QHBoxLayout *viewBtnRow = new QHBoxLayout();
  viewBtnRow->setContentsMargins(0, 0, 0, 0);
  viewBtnRow->setSpacing(4);
  viewBtnRow->addWidget(fpvBtn, 1);
  viewBtnRow->addWidget(tpvBtn, 1);
  viewBtnRow->addWidget(cpvBtn, 1);
  viewBtnRow->addWidget(bevBtn, 1);

  QComboBox *runtimeTarget = new QComboBox();
  runtimeTarget->addItem("localhost");
  runtimeTarget->addItem("container");
  runtimeTarget->addItem("remotehost - Please configure in settings");
  runtimeTarget->setToolTip(
    "<b>Runtime - where CARLA runs</b><br>"
    "<b>Local</b>: this machine.<br>"
    "<b>Docker</b>: a local container running the CARLA simulator.<br>"
    "<b>Remote</b>: SSH to a host on your subnet (configure under "
    "<i>Cfg → Remote / SSH Settings</i>; remote hosts then appear in "
    "this list as <i>&lt;hostname&gt; (remote)</i>).<br>"
    "<b>Cloud (Brev)</b>: NVIDIA-managed cloud GPU instance "
    "(Cfg → Compute (HPC) Settings - coming next pass)."
    "<br><br>The address row below adapts to your selection: hostname "
    "for Remote, container name for Docker, hidden for Local.");
  QHBoxLayout *hostPortRow = new QHBoxLayout();
  hostPortRow->setContentsMargins(0, 0, 0, 0);
  hostPortRow->setSpacing(6);
  hostPortRow->addWidget(runtimeTarget, 2);
  // targetHost appears inline when a manual address is needed (Docker/remotehost).
  QLineEdit *targetHost = new QLineEdit();
  targetHost->setToolTip("Hostname or IP for Remote, container name for Docker.");
  targetHost->setVisible(false);
  hostPortRow->addWidget(targetHost, 1);
  QWidget *hostPortHost = new QWidget();
  hostPortHost->setLayout(hostPortRow);
  launchForm->addRow(new QLabel("Runtime:"), hostPortHost);


  auto syncAddressRow = [targetHost, runtimeTarget]() {
    const QString r = runtimeTarget->currentText();
    static const QStringList kKnownDefaults = {"localhost", "carla-server", "carla", ""};
    auto suggestIfDefault = [targetHost](const QStringList &defs, const QString &next) {
      if (defs.contains(targetHost->text().trimmed())) targetHost->setText(next);
    };
    if (r == "localhost" || r == "Local") {
      targetHost->setVisible(false);
      suggestIfDefault(kKnownDefaults, "localhost");
    } else if (r == "container" || r == "Docker") {
      targetHost->setVisible(true);
      targetHost->setPlaceholderText("container name");
      suggestIfDefault(kKnownDefaults, "carla-server");
    } else if (r.endsWith("(remote)")) {
      targetHost->setVisible(false);
      const QString parsedHost = r.left(r.size() - int(strlen(" (remote)"))).trimmed();
      if (!parsedHost.isEmpty()) {
        targetHost->setText(parsedHost);
      } else {
        const QString savedHost = QSettings().value("carla/last_host").toString().trimmed();
        if (!savedHost.isEmpty()) targetHost->setText(savedHost);
      }
    } else if (r.startsWith("remotehost") || r.startsWith("Remote")) {
      targetHost->setVisible(true);
      targetHost->setPlaceholderText("hostname or IP");
    } else {
      targetHost->setVisible(true);
      targetHost->setPlaceholderText("");
    }
  };
  QObject::connect(runtimeTarget, &QComboBox::currentTextChanged,
    &window, [syncAddressRow](const QString &) { syncAddressRow(); });
  syncAddressRow();

  QComboBox *weatherCombo = new QComboBox();
  weatherCombo->setToolTip(
    "Sun + cloud + rain preset. Applied at sim start; <i>Default</i> "
    "leaves the server's weather untouched.");
  static const std::array<std::pair<const char *, const char *>, 21>
    kWeatherPresets = {{
      {"Default",                        "Default"},
      {"☀ Clear · Noon",                 "ClearNoon"},
      {"☁ Cloudy · Noon",                "CloudyNoon"},
      {"☂ Wet · Noon",                   "WetNoon"},
      {"☂ Wet & Cloudy · Noon",          "WetCloudyNoon"},
      {"🌦 Mid Rain · Noon",             "MidRainyNoon"},
      {"🌧 Hard Rain · Noon",            "HardRainNoon"},
      {"🌦 Soft Rain · Noon",            "SoftRainNoon"},
      {"☀ Clear · Sunset",               "ClearSunset"},
      {"☁ Cloudy · Sunset",              "CloudySunset"},
      {"☂ Wet · Sunset",                 "WetSunset"},
      {"☂ Wet & Cloudy · Sunset",        "WetCloudySunset"},
      {"🌦 Mid Rain · Sunset",           "MidRainSunset"},
      {"🌧 Hard Rain · Sunset",          "HardRainSunset"},
      {"🌦 Soft Rain · Sunset",          "SoftRainSunset"},
      {"☾ Clear · Night",               "ClearNight"},
      {"☾ Cloudy · Night",              "CloudyNight"},
      {"☾ Wet · Night",                 "WetNight"},
      {"☾ Wet & Cloudy · Night",        "WetCloudyNight"},
      {"☾ Soft Rain · Night",           "SoftRainNight"},
      {"☾ Mid Rain · Night",            "MidRainyNight"},
    }};
  for (const auto &[pretty, canonical] : kWeatherPresets) {
    weatherCombo->addItem(QString::fromUtf8(pretty), QString::fromLatin1(canonical));
  }

  class WeatherDelegate : public QStyledItemDelegate {
   public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override {
      QStyleOptionViewItem opt = option;
      initStyleOption(&opt, index);
      opt.text.clear();
      QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
      style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

      const QString full = index.data(Qt::DisplayRole).toString();
      const qsizetype dotIdx = full.indexOf(QStringLiteral(" · "));
      const QColor textColor = (opt.state & QStyle::State_Selected)
                                  ? opt.palette.color(QPalette::HighlightedText)
                                  : opt.palette.color(QPalette::Text);
      painter->save();
      painter->setPen(textColor);
      const QRect inner = opt.rect.adjusted(8, 0, -8, 0);

      if (dotIdx <= 0) {
        painter->drawText(inner, Qt::AlignLeft | Qt::AlignVCenter, full);
        painter->restore();
        return;
      }

      const QString time = full.mid(static_cast<int>(dotIdx + 3));
      const QString head = full.left(static_cast<int>(dotIdx)).trimmed();
      QString icon, weather;
      const qsizetype sp = head.indexOf(' ');
      if (sp > 0) { icon = head.left(static_cast<int>(sp)); weather = head.mid(static_cast<int>(sp + 1)).trimmed(); }
      else        { weather = head; }

      const int iconCol = 22;
      const int timeCol = 64;
      QRect iconR(inner.left(),                inner.top(), iconCol,                 inner.height());
      QRect midR (inner.left() + iconCol,      inner.top(),
                   inner.width() - iconCol - timeCol,                                inner.height());
      QRect timeR(inner.right() - timeCol + 1, inner.top(), timeCol,                 inner.height());

      painter->drawText(iconR, Qt::AlignLeft   | Qt::AlignVCenter, icon);
      painter->drawText(midR,  Qt::AlignCenter | Qt::AlignVCenter, weather);
      painter->drawText(timeR, Qt::AlignRight  | Qt::AlignVCenter, time);
      painter->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem &option,
                    const QModelIndex &index) const override {
      QSize s = QStyledItemDelegate::sizeHint(option, index);
      s.setHeight(std::max(s.height(), 24));
      return s;
    }
  };
  if (auto *popup = weatherCombo->view()) {
    popup->setItemDelegate(new WeatherDelegate(popup));
  }
  weatherCombo->view()->setMinimumWidth(280);

  QSpinBox *cfgVehicles    = new QSpinBox();
  cfgVehicles->setRange(0, 200);
  cfgVehicles->setValue(30);
  QSpinBox *cfgPedestrians = new QSpinBox();
  cfgPedestrians->setRange(0, 500);
  cfgPedestrians->setValue(50);
  QSpinBox *cfgSeed        = new QSpinBox();
  cfgSeed->setRange(0, 1000000);
  cfgSeed->setValue(42);

  launchLayout->addLayout(launchForm);

  QGroupBox *integrationsGroup = new QGroupBox();   // untitled: the co-simulation rows or the live view
  QVBoxLayout *integrationsLayout = new QVBoxLayout();

  QFormLayout *tpForm = new QFormLayout();
  tpForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
  tpForm->setFormAlignment(Qt::AlignTop | Qt::AlignLeft);
  tpForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  tpForm->setHorizontalSpacing(8);
  tpForm->setVerticalSpacing(6);

  QSettings tpSettings;

  QHBoxLayout *terasimRow = new QHBoxLayout();
  terasimRow->setContentsMargins(0, 0, 0, 0);
  QCheckBox *terasimEnable = new QCheckBox("Enable");
  terasimEnable->setChecked(tpSettings.value("addon/terasim_enabled", false).toBool());
  terasimEnable->setToolTip(
    "Run the TeraSim co-simulation alongside CARLA (SUMO traffic, "
    "scenario library: default_sumo, construction, safetest_nade, "
    "pedestrian, cyclist, multi_cav). Requires Redis on the chosen "
    "compute host.");
  terasimRow->addWidget(terasimEnable);
  QComboBox *terasimScenario = new QComboBox();
  terasimScenario->addItems(QStringList()
    << "default_sumo" << "construction" << "safetest_nade"
    << "pedestrian"   << "cyclist"      << "multi_cav");
  terasimScenario->setCurrentText(
    tpSettings.value("addon/terasim_scenario", "default_sumo").toString());
  terasimScenario->setEnabled(terasimEnable->isChecked());
  terasimRow->addWidget(terasimScenario, 1);
  QPushButton *terasimCfg = new QPushButton("⚙");
  terasimCfg->setFixedWidth(34);
  terasimCfg->setToolTip("TeraSim settings (Redis host, vehicle blueprint, "
                          "install).");
  terasimRow->addWidget(terasimCfg);
  QWidget *terasimHost = new QWidget();
  terasimHost->setLayout(terasimRow);
  tpForm->addRow(new QLabel("TeraSim:"), terasimHost);

  QHBoxLayout *autowareRow = new QHBoxLayout();
  autowareRow->setContentsMargins(0, 0, 0, 0);
  QCheckBox *autowareEnable = new QCheckBox("Enable");
  autowareEnable->setChecked(tpSettings.value("addon/autoware_enabled", false).toBool());
  autowareEnable->setToolTip(
    "Run the Autoware planning + control stack against the CARLA world "
    "via the ROS2 bridge.");
  autowareRow->addWidget(autowareEnable);
  QComboBox *autowareStack = new QComboBox();
  autowareStack->addItems(QStringList()
    << "planning_simulator"
    << "real_car_stack"
    << "preview_control");
  autowareStack->setCurrentText(
    tpSettings.value("addon/autoware_stack", "planning_simulator").toString());
  autowareStack->setEnabled(autowareEnable->isChecked());
  autowareRow->addWidget(autowareStack, 1);
  QPushButton *autowareCfg = new QPushButton("⚙");
  autowareCfg->setFixedWidth(34);
  autowareCfg->setToolTip("Autoware settings (workspace path, ROS distro, "
                            "vehicle/sensor model, prebuilt-vs-source).");
  autowareRow->addWidget(autowareCfg);
  QWidget *autowareHost = new QWidget();
  autowareHost->setLayout(autowareRow);
  tpForm->addRow(new QLabel("Autoware:"), autowareHost);

  QLabel *integNotConfigured = new QLabel("Not Running");
  integNotConfigured->setAlignment(Qt::AlignCenter);
  integNotConfigured->setStyleSheet(
    "QLabel { color: #888; font-style: italic; padding: 12px; }");
  integNotConfigured->setToolTip(
    "Install TeraSim or Autoware via <i>Cfg → Third-Party Tools…</i> to "
    "enable these rows.");
  integrationsLayout->addStretch(1);
  integrationsLayout->addWidget(integNotConfigured);
  integrationsLayout->addLayout(tpForm);
  integrationsLayout->addStretch(1);
  auto *coSimPage = new QWidget();
  coSimPage->setLayout(integrationsLayout);

  // The ego view (Driver, Chase, Cockpit, Bird Eye) shows in this box while a run is going, in place
  // of the co-simulation rows; the box returns to them when the simulation stops.
  QLabel *homeViewLabel = new QLabel();
  homeViewLabel->setAlignment(Qt::AlignCenter);
  homeViewLabel->setMinimumHeight(220);
  homeViewLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);   // frames never resize the box
  homeViewLabel->setStyleSheet("QLabel { background: #111; color: #AAA; border-radius: 4px; }");
  QStackedWidget *homeViewStack = new QStackedWidget();
  homeViewStack->addWidget(coSimPage);
  homeViewStack->addWidget(homeViewLabel);
  auto *integrationsGroupLayout = new QVBoxLayout();
  integrationsGroupLayout->addWidget(homeViewStack);
  integrationsGroup->setLayout(integrationsGroupLayout);
  QString homeViewSensor;   // the ego view's sensor name while it is shown, e.g. "Ego Chase"

  auto refreshIntegrationsVisibility = [&]() {
    QSettings s;
    const bool tsOn = s.value("addon/terasim_installed",  false).toBool();
    const bool awOn = s.value("addon/autoware_installed", false).toBool();
    terasimHost->setVisible(tsOn);
    autowareHost->setVisible(awOn);
    for (int row = 0; row < tpForm->rowCount(); ++row) {
      QLayoutItem *fld = tpForm->itemAt(row, QFormLayout::FieldRole);
      QLayoutItem *lbl = tpForm->itemAt(row, QFormLayout::LabelRole);
      if (fld && fld->widget() && lbl && lbl->widget()) {
        lbl->widget()->setVisible(fld->widget()->isVisible());
      }
    }
    integNotConfigured->setVisible(!tsOn && !awOn);
  };
  refreshIntegrationsVisibility();

  QObject::connect(terasimEnable, &QCheckBox::toggled, &window,
    [terasimScenario](bool on) {
      QSettings().setValue("addon/terasim_enabled", on);
      terasimScenario->setEnabled(on);
    });
  QObject::connect(terasimScenario, &QComboBox::currentTextChanged, &window,
    [](const QString &v) { QSettings().setValue("addon/terasim_scenario", v); });
  QObject::connect(autowareEnable, &QCheckBox::toggled, &window,
    [autowareStack](bool on) {
      QSettings().setValue("addon/autoware_enabled", on);
      autowareStack->setEnabled(on);
    });
  QObject::connect(autowareStack, &QComboBox::currentTextChanged, &window,
    [](const QString &v) { QSettings().setValue("addon/autoware_stack", v); });

  QObject::connect(terasimCfg, &QPushButton::clicked, &window, [&]() {
    QMessageBox::information(&window, "TeraSim",
      "TeraSim settings dialog lands with the next pass. For now, the row "
      "above persists scenario selection; install/update lives in "
      "Cfg → Third-Party Tools.");
  });
  QObject::connect(autowareCfg, &QPushButton::clicked, &window, [&]() {
    QMessageBox::information(&window, "Autoware",
      "Autoware settings dialog lands with the next pass. For now, the row "
      "above persists stack selection; install/update lives in "
      "Cfg → Third-Party Tools.");
  });

  launchGroup->setLayout(launchLayout);

  QSpinBox *portSpin = new QSpinBox();
  portSpin->setRange(1024, 65535);
  portSpin->setValue(2000);
  portSpin->setToolTip(
    "CARLA RPC port. Default 2000 - sim listens on this port + the next "
    "two (streaming, secondary). Change only if you've reassigned ports.");
  QLabel *endpointLabel = new QLabel("Endpoint: localhost:2000");
  endpointLabel->setVisible(false);
  hostPortRow->addWidget(new QLabel("Port:"));
  hostPortRow->addWidget(portSpin);
  launchForm->addRow(new QLabel("Weather:"), weatherCombo);
  launchForm->addRow(new QLabel("View:"), viewBtnRow);

  QGroupBox *connGroup = new QGroupBox();
  connGroup->setVisible(false);
  QVBoxLayout *connLayout = new QVBoxLayout();

  QLabel *statusLabel = new QLabel("Status: Idle");
  statusLabel->setObjectName("carlaStudioStatus");
  statusLabel->setStyleSheet(
    darkMode
      ? "QLabel { padding: 4px 10px; color: #E6E9EE; font-weight: 600;"
        "  background: #2F3440; border: 1px solid #3A3F4B; border-radius: 4px; }"
      : "QLabel { padding: 4px 10px; color: #374053; font-weight: 600;"
        "  background: #EDF0F4; border: 1px solid #E1E5EC; border-radius: 4px; }");

  QLabel *apiWarningLabel = new QLabel();
  apiWarningLabel->setVisible(false);
  apiWarningLabel->setCursor(Qt::PointingHandCursor);
  apiWarningLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  apiWarningLabel->setToolTip("Click to view full CARLA runtime log");
  auto libcarlaLogLinesPtr = std::make_shared<QStringList>();

  static std::streambuf *g_origCerr = std::cerr.rdbuf();
  static QPointer<QLabel> g_apiWarningLabel = apiWarningLabel;
  static std::shared_ptr<QStringList> g_libcarlaLogLines = libcarlaLogLinesPtr;
  static bool g_sdkVersionMismatch = false;
  static QString g_reportedSimVersion;
  static std::function<void()> g_refreshStatusBadge;
  auto *cerrTap = new CerrTap(g_origCerr, [](const std::string &line) {
    const QString qline = QString::fromStdString(line).trimmed();
    if (qline.isEmpty()) return;
    QMetaObject::invokeMethod(QCoreApplication::instance(),
      [qline]() {
        if (!g_libcarlaLogLines) return;
        g_libcarlaLogLines->append(qline);
        while (g_libcarlaLogLines->size() > 500) g_libcarlaLogLines->removeFirst();

        bool saw = false;
        QString simVer, clientVer;
        for (const QString &l : *g_libcarlaLogLines) {
          if (l.contains("Version mismatch")) saw = true;
          const qsizetype eq = l.indexOf('=');
          if (eq < 0) continue;
          if (l.contains("Simulator API version")) simVer = l.mid(eq + 1).trimmed();
          if (l.contains("Client API version")) clientVer = l.mid(eq + 1).trimmed();
        }
        // A client built from source ("1.0-<commit>") against the "1.0" release is the same release:
        // LibCarla still warns, but the simulation buttons stay usable.
        if (saw && !simVer.isEmpty() && !clientVer.isEmpty()
            && studio::utils::sameCarlaRelease(clientVer, simVer))
          saw = false;
        // Recomputed on every line: the warning comes before the version lines, so it settles
        // once both versions are known. It only marks the status badge; nothing is disabled.
        if (saw != g_sdkVersionMismatch) {
          g_sdkVersionMismatch = saw;
          if (saw && !simVer.isEmpty()) g_reportedSimVersion = simVer;
          if (g_refreshStatusBadge) g_refreshStatusBadge();
        }
      }, Qt::QueuedConnection);
  });
  std::cerr.rdbuf(cerrTap);

  QObject::connect(&app, &QApplication::aboutToQuit, &app, []() {
    std::cerr.rdbuf(g_origCerr);
  });

  QGroupBox *perfGroup = new QGroupBox();   // no title: the table and the cards speak for themselves
  QVBoxLayout *perfLayout = new QVBoxLayout();

  // ── Process table ─────────────────────────────────────────────────────────
  QTableWidget *carla_process_table = new QTableWidget();
  carla_process_table->setColumnCount(7);
  carla_process_table->setHorizontalHeaderLabels(
    QStringList() << "" << "PID" << "Name" << "CPU" << "MEM" << "GPU" << "NET");
  carla_process_table->verticalHeader()->setVisible(false);
  carla_process_table->setSelectionMode(QAbstractItemView::SingleSelection);
  carla_process_table->setSelectionBehavior(QAbstractItemView::SelectRows);
  carla_process_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  carla_process_table->setFocusPolicy(Qt::NoFocus);
  carla_process_table->setMinimumHeight(120);
  carla_process_table->setAlternatingRowColors(true);
  // Col 0: host indicator (L)/(R), fixed narrow
  carla_process_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
  carla_process_table->setColumnWidth(0, 28);
  carla_process_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
  carla_process_table->setColumnWidth(1, 60);
  carla_process_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
  carla_process_table->setColumnWidth(2, 120);
  carla_process_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
  carla_process_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
  carla_process_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
  carla_process_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
  carla_process_table->setShowGrid(false);
  carla_process_table->horizontalHeader()->setHighlightSections(false);
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM)
  // Apple silicon: the GPU shares the system memory, so the MEM column covers both and GPU is hidden.
  constexpr bool unifiedMemory = true;
  carla_process_table->setColumnHidden(5, true);
#else
  constexpr bool unifiedMemory = false;
#endif
  perfLayout->addWidget(carla_process_table);

  // ── Stat cards (CPU · Memory · GPU) ──────────────────────────────────────
  // Each card: accent title | big live value | 4-px bar | sparkline history
  SparklineWidget *cpuSparkline = new SparklineWidget(90);
  cpuSparkline->setColor(QColor(0x21, 0x96, 0xF3));
  SparklineWidget *memSparkline = new SparklineWidget(90);
  memSparkline->setColor(QColor(0x4C, 0xAF, 0x50));
  SparklineWidget *gpuSparkline = new SparklineWidget(90);
  gpuSparkline->setColor(QColor(0xFF, 0x98, 0x00));
  SparklineWidget *netSparkline = new SparklineWidget(90);
  netSparkline->setColor(QColor(0x00, 0xBC, 0xD4));  // cyan — network bandwidth

  QLabel *cpuValueLabel = nullptr;
  QLabel *memValueLabel = nullptr;
  QLabel *gpuValueLabel = nullptr;
  QLabel *netValueLabel = nullptr;
  QLabel *cpuSubLabel   = nullptr;
  QLabel *memSubLabel   = nullptr;
  QLabel *gpuSubLabel   = nullptr;
  QLabel *netSubLabel   = nullptr;
  QProgressBar *totalCpuBar = nullptr;
  QProgressBar *totalMemBar = nullptr;
  QProgressBar *totalGpuBar = nullptr;
  QProgressBar *totalNetBar = nullptr;

  auto makeStatCard = [&](const QString &title,
                          QLabel *&bigLabel, QLabel *&subLabel,
                          QProgressBar *&bar, SparklineWidget *spark,
                          const QString &accent) -> QWidget * {
    QFrame *card = new QFrame();
    card->setObjectName("statCard");
    card->setFrameShape(QFrame::StyledPanel);
    card->setStyleSheet(
      "QFrame#statCard {"
      "  background: palette(base);"
      "  border: 1px solid rgba(128,128,128,45);"
      "  border-radius: 7px; }");
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(10, 7, 10, 7);
    cl->setSpacing(2);

    QLabel *titleLbl = new QLabel(title);
    titleLbl->setStyleSheet(
      QString("font-size: 10px; font-weight: 600; color: %1; "
              "text-transform: uppercase; letter-spacing: 0.5px;")
        .arg(accent));

    bigLabel = new QLabel("—");
    bigLabel->setStyleSheet(
      QString("font-size: 22px; font-weight: 400; color: palette(text);"));

    subLabel = new QLabel();
    subLabel->setStyleSheet("font-size: 10px; color: palette(mid);");

    bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setMaximumHeight(4);
    bar->setTextVisible(false);
    bar->setStyleSheet(QString(
      "QProgressBar { border: none; border-radius: 2px;"
      "  background: rgba(128,128,128,28); }"
      "QProgressBar::chunk { border-radius: 2px; background: %1; }").arg(accent));

    cl->addWidget(titleLbl);
    cl->addWidget(bigLabel);
    cl->addWidget(subLabel);
    cl->addWidget(bar);
    cl->addWidget(spark);
    return card;
  };

  // ── Remote stat cards (shown in remote mode as second row) ─────────────
  QWidget *cpuCard = makeStatCard("CPU (R)", cpuValueLabel, cpuSubLabel,
                                  totalCpuBar, cpuSparkline, "#2196F3");
  QWidget *memCard = makeStatCard("MEM (R)", memValueLabel, memSubLabel,
                                  totalMemBar, memSparkline, "#FF9800");
  QWidget *gpuCard = makeStatCard("GPU (R)", gpuValueLabel, gpuSubLabel,
                                  totalGpuBar, gpuSparkline, "#4CAF50");
  QWidget *netCard = makeStatCard("NET",     netValueLabel, netSubLabel,
                                  totalNetBar, netSparkline, "#00BCD4");

  // ── Local stat cards (always shown, local machine /proc + nvidia-smi) ─────
  QLabel *cpuValueLabelL = nullptr, *cpuSubLabelL = nullptr;
  QLabel *memValueLabelL = nullptr, *memSubLabelL = nullptr;
  QLabel *gpuValueLabelL = nullptr, *gpuSubLabelL = nullptr;
  QProgressBar *totalCpuBarL = nullptr, *totalMemBarL = nullptr, *totalGpuBarL = nullptr;
  SparklineWidget *cpuSparklineL = new SparklineWidget(90);
  cpuSparklineL->setColor(QColor(0x1A, 0x73, 0xE8));
  SparklineWidget *memSparklineL = new SparklineWidget(90);
  memSparklineL->setColor(QColor(0xF4, 0x51, 0x1E));
  SparklineWidget *gpuSparklineL = new SparklineWidget(90);
  gpuSparklineL->setColor(QColor(0x34, 0xA8, 0x53));
  QWidget *cpuCardL = makeStatCard("CPU (L)", cpuValueLabelL, cpuSubLabelL,
                                   totalCpuBarL, cpuSparklineL, "#1A73E8");
  QWidget *memCardL = makeStatCard(unifiedMemory ? "UNIFIED MEM (L)" : "MEM (L)", memValueLabelL, memSubLabelL,
                                   totalMemBarL, memSparklineL, "#F4511E");
  QWidget *gpuCardL = makeStatCard("GPU (L)", gpuValueLabelL, gpuSubLabelL,
                                   totalGpuBarL, gpuSparklineL, "#34A853");

  // ── NET card: RX + TX halves; one row tall locally, both rows when remote ─
  QLabel *netRxValueLabel = nullptr;
  QLabel *netTxValueLabel = nullptr;
  QLabel *netTotalLabel   = nullptr;  // cumulative bytes \u2193 X GB  \u2191 X GB
  QLabel *netTitleLabel   = nullptr;  // updated with link speed e.g. "NET (1 GbE)"
  QLabel *netLinkLabel    = nullptr;  // beside the title: host, interface, max speed, MTU
  QProgressBar *netRxBar  = nullptr;
  QProgressBar *netTxBar  = nullptr;
  QBoxLayout *netHalvesLayout = nullptr;
  QFrame *netDivider = nullptr;
  QGridLayout *statsGrid = nullptr;
  // (netSparkline already declared above)
  {
    auto *nf = new QFrame();
    nf->setObjectName("statCard");
    nf->setFrameShape(QFrame::StyledPanel);
    nf->setStyleSheet(
      "QFrame#statCard {"
      "  background: palette(base);"
      "  border: 1px solid rgba(128,128,128,45);"
      "  border-radius: 7px; }");
    auto *cl = new QVBoxLayout(nf);
    cl->setContentsMargins(10, 7, 10, 7);   // the stat cards' margins and spacing
    cl->setSpacing(2);

    netTitleLabel = new QLabel("NET");
    netTitleLabel->setStyleSheet(
      "font-size: 10px; font-weight: 600; color: #00BCD4;"
      "text-transform: uppercase; letter-spacing: 0.5px;");
    netLinkLabel = new QLabel();
    netLinkLabel->setStyleSheet("font-size: 9px; color: palette(mid);");
    netLinkLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    auto *netTitleRow = new QHBoxLayout();
    netTitleRow->setContentsMargins(0, 0, 0, 0);
    netTitleRow->addWidget(netTitleLabel);
    netTitleRow->addStretch(1);
    netTitleRow->addWidget(netLinkLabel);
    cl->addLayout(netTitleRow);

    // RX and TX halves: side by side while the simulator is on this machine (the card matches the
    // CPU, MEM and GPU cards), stacked and two rows tall when it is on another machine.
    auto makeNetHalf = [&](const QString &header, const char *barColor, QLabel *&value,
                          QProgressBar *&bar) {
      auto *half = new QWidget();
      auto *hl = new QVBoxLayout(half);
      hl->setContentsMargins(0, 0, 0, 0);
      hl->setSpacing(2);   // as the stat cards, so the bars line up with theirs
      auto *hdr = new QLabel(header);
      hdr->setStyleSheet("font-size: 10px; font-weight: 500; color: palette(mid);");
      value = new QLabel("—");
      value->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);   // never widen the column
      // The header and value take the height of a stat card's value and sub-line, so this bar sits
      // on the same line as the CPU and MEM bars.
      value->setMinimumHeight(cpuValueLabelL->sizeHint().height());
      bar = new QProgressBar();
      bar->setRange(0, 100); bar->setMaximumHeight(4); bar->setTextVisible(false);
      bar->setStyleSheet(QString(
        "QProgressBar { border: none; border-radius: 2px; background: rgba(128,128,128,28); }"
        "QProgressBar::chunk { border-radius: 2px; background: %1; }").arg(barColor));
      hl->addWidget(hdr);
      hl->addWidget(value);
      hl->addWidget(bar);
      return half;
    };
    QWidget *rxHalf = makeNetHalf("↓ RX", "#00BCD4", netRxValueLabel, netRxBar);
    QWidget *txHalf = makeNetHalf("↑ TX", "#26C6DA", netTxValueLabel, netTxBar);
    netDivider = new QFrame();
    netDivider->setFrameShape(QFrame::HLine);
    netDivider->setStyleSheet("color: rgba(128,128,128,40);");
    netHalvesLayout = new QBoxLayout(QBoxLayout::LeftToRight);
    netHalvesLayout->setSpacing(8);
    netHalvesLayout->setContentsMargins(0, 0, 0, 0);
    netHalvesLayout->addWidget(rxHalf, 1);
    netHalvesLayout->addWidget(netDivider);
    netHalvesLayout->addWidget(txHalf, 1);
    cl->addLayout(netHalvesLayout);

    // Total transferred
    netTotalLabel = new QLabel();
    netTotalLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    netTotalLabel->setStyleSheet(
      "font-size: 10px; color: palette(mid); margin-top: 2px;");
    // The totals on the left, the word "total" at the right edge of the card.
    auto *netTotalWord = new QLabel(QStringLiteral("total"));
    netTotalWord->setStyleSheet("font-size: 10px; color: palette(mid); margin-top: 2px;");
    auto *netTotalRow = new QHBoxLayout();
    netTotalRow->setContentsMargins(0, 0, 0, 0);
    netTotalRow->addWidget(netTotalLabel, 1);   // takes the free width, so its text shows on the left
    netTotalRow->addWidget(netTotalWord);
    cl->addLayout(netTotalRow);

    cl->addStretch(1);
    cl->addWidget(netSparkline);
    netCard = nf;
  }

  // ── 2×3 grid + NET column (row-span 2) ────────────────────────────────────
  QWidget *statsGridWidget = new QWidget();
  {
    auto *g = statsGrid = new QGridLayout(statsGridWidget);
    g->setContentsMargins(0, 0, 0, 0);
    g->setSpacing(8);
    g->setColumnStretch(0, 1); g->setColumnStretch(1, 1);
    g->setColumnStretch(2, 1); g->setColumnStretch(3, 1);
    // Row 0: local (always visible)
    // Every card takes its columns' share of the width, never what its content asks for, so the
    // stretch factors decide: equal columns.
    for (QWidget *card : {cpuCardL, memCardL, gpuCardL, netCard, cpuCard, memCard, gpuCard})
      card->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    g->addWidget(cpuCardL, 0, 0);
    // Apple silicon: CPU, Unified MEM and NET in three equal columns (no GPU card there).
    g->addWidget(memCardL, 0, 1);
    // Apple silicon shows GPU use on the Unified Memory card, so its GPU card is left out.
    if (unifiedMemory) gpuCardL->setVisible(false);
    else g->addWidget(gpuCardL, 0, 2);
    // Row 1: remote (hidden until remote mode active)
    cpuCard->setVisible(false);
    memCard->setVisible(false);
    gpuCard->setVisible(false);
    g->addWidget(cpuCard, 1, 0);
    g->addWidget(memCard, 1, 1);
    g->addWidget(gpuCard, 1, 2);
    // NET in col 3: one row while local, both rows when remote (setNetCardRemote)
    g->addWidget(netCard, 0, 3);
  }
  perfLayout->addWidget(statsGridWidget);

  // Local: RX and TX side by side in one row, the card the size of CPU, MEM and GPU. Remote (data
  // crosses the network adapter to another machine): stacked, spanning the local and remote rows.
  auto setNetCardRemote = [&](bool remote) {
    netHalvesLayout->setDirection(remote ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    netDivider->setFrameShape(remote ? QFrame::HLine : QFrame::VLine);
    const QString valueStyle = QString("font-size: %1px; font-weight: 400; color: palette(text);")
                                 .arg(remote ? 22 : 15);
    netRxValueLabel->setStyleSheet(valueStyle);
    netTxValueLabel->setStyleSheet(valueStyle);
    statsGrid->removeWidget(netCard);
    // Next to the local cards while local: column 2 on Apple silicon (no GPU card, so CPU, MEM and
    // NET are three equal columns), else column 3. Remote: column 3, both rows.
    const int localNetColumn = unifiedMemory ? 2 : 3;
    statsGrid->addWidget(netCard, 0, remote ? 3 : localNetColumn, remote ? 2 : 1, 1);
    statsGrid->setColumnStretch(3, remote || !unifiedMemory ? 1 : 0);
  };
  setNetCardRemote(false);

  QHBoxLayout *procButtons = new QHBoxLayout();
  QPushButton *refreshProcBtn = new QPushButton("⟳");
  refreshProcBtn->setToolTip(
    "Re-scan running CARLA processes. Updates the table + total bars.");
  refreshProcBtn->setFixedWidth(34);
  QPushButton *startBtn = new QPushButton("START");
  QPushButton *stopBtn = new QPushButton("STOP");
  startBtn->setToolTip(
    "Launch CARLA with the chosen Map / View / Host / Weather / Port. "
    "Disabled while CARLA root isn't configured or a launch is in flight.");
  stopBtn->setToolTip(
    "Stop the running CARLA process(es). Sends SIGTERM, then SIGKILL "
    "after 60 s if still alive.");
  startBtn->setStyleSheet(
    "QPushButton {"
    "  background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #43A047, stop:1 #2E7D32);"
    "  color: white; font-weight: 700; padding: 7px 14px;"
    "  border: 1px solid #1B5E20; border-radius: 4px; }"
    "QPushButton:hover { background: #388E3C; }"
    "QPushButton:pressed { background: #1B5E20; }"
    "QPushButton:disabled { background: #C5E1A5; color: #F5F5F5; border-color: #9CCC65; }");
  stopBtn->setStyleSheet(
    "QPushButton {"
    "  background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #E53935, stop:1 #C62828);"
    "  color: white; font-weight: 700; padding: 7px 14px;"
    "  border: 1px solid #B71C1C; border-radius: 4px; }"
    "QPushButton:hover { background: #D32F2F; }"
    "QPushButton:pressed { background: #B71C1C; }"
    "QPushButton:disabled { background: #FFCDD2; color: #F5F5F5; border-color: #EF9A9A; }");
  procButtons->addWidget(refreshProcBtn);
  procButtons->addWidget(startBtn);
  procButtons->addWidget(stopBtn);
  QVBoxLayout *protocolHostLayout = new QVBoxLayout();
  protocolHostLayout->setContentsMargins(0, 4, 0, 4);
  perfLayout->addLayout(protocolHostLayout);
  perfLayout->addLayout(procButtons);
  perfGroup->setLayout(perfLayout);
  connGroup->setLayout(connLayout);

  QList<qint64> trackedCarlaPids;
  // PIDs this Studio itself started. Only these are terminated when Studio exits; processes
  // found by discoverCarlaSimPids() (a simulator launched elsewhere) stay untouched.
  QSet<qint64> studioStartedPids;
  bool launchRequestedOrRunning = false;
  QString g_dockerContainerId;
  bool rootConfiguredOk = false;
  QStringList pluginSearchDirs;
  int pluginsLoadedCount = 0;
  QTimer *forceStopTimer = new QTimer(&window);
  forceStopTimer->setSingleShot(true);
  std::function<void()> refreshProcessList;
  // Processes whose tree is open in the table: + in the first column opens it, − closes it.
  QSet<qint64> expandedProcPids;
  QObject::connect(carla_process_table, &QTableWidget::cellClicked, &window, [&](int row, int column) {
    if (column != 0) return;
    const QTableWidgetItem *toggle = carla_process_table->item(row, 0);
    if (!toggle || !toggle->data(Qt::UserRole).isValid()) return;
    const qint64 pid = toggle->data(Qt::UserRole).toLongLong();
    if (!expandedProcPids.remove(pid)) expandedProcPids.insert(pid);
    if (refreshProcessList) refreshProcessList();
  });
  // Opens the ego chase view once per run, the first time the simulator is connected and running.
  std::function<void()> openDefaultRunView;
  // Offers to drive once connected: the Actuate wing slides open and the EGO drive window pops out.
  std::function<void()> offerToDrive;
  bool defaultRunViewOpened = false;
  std::function<void()> closeHomeView;   // back to the co-simulation rows when the run ends

  auto setSimulationStatus = [&](const QString &state) {
    statusLabel->setText(QString("Status: %1").arg(state));
    const bool isBusy = state.startsWith("Running") || state.startsWith("Initializing");
    launchRequestedOrRunning = isBusy;
    startBtn->setEnabled(rootConfiguredOk && !isBusy);
    stopBtn->setEnabled(rootConfiguredOk);
    setSimReachable(state.startsWith("Running"));

    const bool isConnecting = isBusy && (state.contains("connecting", Qt::CaseInsensitive)
                                         || state.contains("Initializing", Qt::CaseInsensitive)
                                         || state.contains("loading", Qt::CaseInsensitive));
    const bool isRunning    = state.startsWith("Running") && !isConnecting;

    static const char kBtnBase[] =
      "QPushButton { color: white; font-weight: 700; padding: 7px 14px;"
      "  border: 1px solid %3; border-radius: 4px;"
      "  background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 %1, stop:1 %2); }"
      "QPushButton:hover  { background: %2; }"
      "QPushButton:pressed{ background: %3; }"
      "QPushButton:disabled{ background: #C5E1A5; color: #F5F5F5; border-color: #9CCC65; }";
    if (isConnecting) {
      startBtn->setText("Connecting…");
      startBtn->setStyleSheet(QString(kBtnBase).arg("#F9A825", "#F57F17", "#E65100"));
    } else if (isRunning) {
      startBtn->setText("Running");
      startBtn->setStyleSheet(QString(kBtnBase).arg("#43A047", "#2E7D32", "#1B5E20"));
    } else {
      startBtn->setText("START");
      startBtn->setStyleSheet(QString(kBtnBase).arg("#43A047", "#2E7D32", "#1B5E20"));
    }

    if (!isBusy) {
      defaultRunViewOpened = false;
      if (closeHomeView) closeHomeView();
    } else if (isRunning && !defaultRunViewOpened && openDefaultRunView) {
      defaultRunViewOpened = true;
      QTimer::singleShot(0, &window, [&]() { openDefaultRunView(); });
    }
  };

  auto refreshRememberedPidList = [&]() {
    Q_UNUSED(trackedCarlaPids);
  };

  auto rememberPid = [&](qint64 pid) {
    if (pid <= 0) {
      return;
    }
    if (!trackedCarlaPids.contains(pid)) {
      trackedCarlaPids.append(pid);
      refreshRememberedPidList();
    }
  };

  auto rememberStartedPid = [&](qint64 pid) {
    if (pid > 0) studioStartedPids.insert(pid);
    rememberPid(pid);
  };

  // True if pid is, or descends from, a process this Studio started.
  auto isStudioStartedTree = [&](qint64 pid) -> bool {
    qint64 cur = pid;
    for (int depth = 0; depth < 8 && cur > 1; ++depth) {
      if (studioStartedPids.contains(cur)) return true;
      QProcess ps;
      ps.start("/bin/ps", QStringList() << "-o" << "ppid=" << "-p" << QString::number(cur));
      ps.waitForFinished(500);
      bool ok = false;
      const qint64 parent = QString::fromLocal8Bit(ps.readAllStandardOutput()).trimmed().toLongLong(&ok);
      if (!ok || parent <= 1) return false;
      cur = parent;
    }
    return false;
  };

  auto discoverCarlaSimPids = [&]() {
    QProcess finder;
    finder.start("/bin/bash", QStringList() << "-lc"
      << "pgrep -f 'CarlaUE[45]-Linux-Shipping|CarlaUnreal-Linux-Shipping|UnrealEditor|CarlaUnreal|CarlaUE4|CarlaUE5' 2>/dev/null | head -20");
    finder.waitForFinished(1500);
    const QString out = QString::fromLocal8Bit(finder.readAllStandardOutput());
    for (const QString &token : out.split('\n', Qt::SkipEmptyParts)) {
      bool ok = false;
      const qint64 pid = token.trimmed().toLongLong(&ok);
      if (ok && isStudioStartedTree(pid)) {
        rememberStartedPid(pid);   // on Linux the simulator is a child of CarlaUnreal.sh
      }
    }
  };

  auto killTrackedPids = [&]() {
    for (qint64 pid : trackedCarlaPids) {
      if (pid > 0) {
        QProcess::execute("/bin/bash", QStringList() << "-lc" << QString("kill -TERM %1 2>/dev/null || true").arg(pid));
      }
    }
    trackedCarlaPids.clear();
    refreshRememberedPidList();
  };

  auto killAllCarlaProcesses = [&]() {

    QProcess::execute("/bin/bash", QStringList() << "-lc"
        << "pkill -TERM -f 'CarlaUE4|CarlaUE5|CarlaUnreal|CarlaUE' 2>/dev/null || true");
  };

  auto forceStopNow = [&]() {

    QProcess::execute("/bin/bash", QStringList() << "-lc"
        << "pkill -KILL -f 'CarlaUE4|CarlaUE5|CarlaUnreal|CarlaUE' 2>/dev/null || true");
    trackedCarlaPids.clear();
    refreshRememberedPidList();
    refreshProcessList();
    setSimulationStatus("Stopped");
  };

  QObject::connect(forceStopTimer, &QTimer::timeout, &window, [&]() {
    forceStopNow();
  });

  QGroupBox *kbGroup = new QGroupBox("Keyboard Control");
  QVBoxLayout *kbLayout = new QVBoxLayout();
  QLabel *keyLastPressedLabel = new QLabel("Last key: none");
  QLabel *keyBindingsLabel = new QLabel("Keys: W A S D / ↑ ↓ ← → / Space");
  keyBindingsLabel->setWordWrap(true);
  kbLayout->addWidget(keyLastPressedLabel);
  kbLayout->addWidget(keyBindingsLabel);
  kbGroup->setLayout(kbLayout);

  auto setControlGroupConnected = [&](QGroupBox *group, bool connected) {
    group->setEnabled(connected);
  };

  struct DriveKeyState {
    bool throttle = false;
    bool brake = false;
    bool steerLeft = false;
    bool steerRight = false;
    bool handbrake = false;
  } driveKeys;
  bool inAppDriverControlActive = false;

  auto setDriveKeyState = [&](int key, bool pressed) {
    if (!inAppDriverControlActive) {
      return;
    }
    switch (key) {
      case Qt::Key_W:
      case Qt::Key_Up:
        driveKeys.throttle = pressed;
        break;
      case Qt::Key_S:
      case Qt::Key_Down:
        driveKeys.brake = pressed;
        break;
      case Qt::Key_A:
      case Qt::Key_Left:
        driveKeys.steerLeft = pressed;
        break;
      case Qt::Key_D:
      case Qt::Key_Right:
        driveKeys.steerRight = pressed;
        break;
      case Qt::Key_Space:
        driveKeys.handbrake = pressed;
        break;
      default:
        break;
    }
  };

  KeyboardInputFilter *keyboardFilter = new KeyboardInputFilter(
    [&](int key, bool pressed) {
      setDriveKeyState(key, pressed);
      if (!pressed) {
        return;
      }
      switch (key) {
        case Qt::Key_W: keyLastPressedLabel->setText("Last key: W"); break;
        case Qt::Key_A: keyLastPressedLabel->setText("Last key: A"); break;
        case Qt::Key_S: keyLastPressedLabel->setText("Last key: S"); break;
        case Qt::Key_D: keyLastPressedLabel->setText("Last key: D"); break;
        case Qt::Key_Up: keyLastPressedLabel->setText("Last key: Up"); break;
        case Qt::Key_Down: keyLastPressedLabel->setText("Last key: Down"); break;
        case Qt::Key_Left: keyLastPressedLabel->setText("Last key: Left"); break;
        case Qt::Key_Right: keyLastPressedLabel->setText("Last key: Right"); break;
        case Qt::Key_Space: keyLastPressedLabel->setText("Last key: Space"); break;
        default: break;
      }
    },
    &window);
  app.installEventFilter(keyboardFilter);

  auto isKeyboardConnected = [&]() -> bool {
    QDir byPath("/dev/input/by-path");
    if (byPath.exists()) {
      const QStringList kbDevices = byPath.entryList(QStringList() << "*kbd*", QDir::System | QDir::Files | QDir::NoDotAndDotDot);
      if (!kbDevices.isEmpty()) {
        return true;
      }
    }
    QDir byId("/dev/input/by-id");
    if (byId.exists()) {
      const QStringList kbDevices = byId.entryList(QStringList() << "*kbd*", QDir::System | QDir::Files | QDir::NoDotAndDotDot);
      if (!kbDevices.isEmpty()) {
        return true;
      }
    }
    return false;
  };

  setControlGroupConnected(kbGroup, isKeyboardConnected());

  auto bindKeyShortcut = [&](const QString &sequence, const QString &displayText) {
    QShortcut *shortcut = new QShortcut(QKeySequence(sequence), &window);
    QObject::connect(shortcut, &QShortcut::activated, &window, [&, displayText]() {
      keyLastPressedLabel->setText(QString("Last key: %1").arg(displayText));
    });
  };
  bindKeyShortcut("W", "W");
  bindKeyShortcut("A", "A");
  bindKeyShortcut("S", "S");
  bindKeyShortcut("D", "D");
  bindKeyShortcut("Up", "Up");
  bindKeyShortcut("Down", "Down");
  bindKeyShortcut("Left", "Left");
  bindKeyShortcut("Right", "Right");
  bindKeyShortcut("Space", "Space");

  QGroupBox *jsGroup = new QGroupBox("Joystick Control");
  QVBoxLayout *jsLayout = new QVBoxLayout();
  QLabel *jsStatus = new QLabel("Joystick: not connected");
  jsStatus->hide();

  jsLayout->addWidget(new QLabel("Connection:"));
  QHBoxLayout *connTypeLayout = new QHBoxLayout();
  QRadioButton *usbIndicator = new QRadioButton();
  QLabel *usbText = new QLabel("USB");
  QLabel *usbCountText = new QLabel("x0");
  QRadioButton *bluetoothIndicator = new QRadioButton();
  QLabel *bluetoothText = new QLabel("Bluetooth");
  QLabel *bluetoothCountText = new QLabel("x0");
  usbIndicator->setEnabled(false);
  bluetoothIndicator->setEnabled(false);
  usbIndicator->setStyleSheet("color: #D32F2F;");
  bluetoothIndicator->setStyleSheet("color: #D32F2F;");
  connTypeLayout->addWidget(usbIndicator);
  connTypeLayout->addWidget(usbText);
  connTypeLayout->addWidget(usbCountText);
  connTypeLayout->addSpacing(12);
  connTypeLayout->addWidget(bluetoothIndicator);
  connTypeLayout->addWidget(bluetoothText);
  connTypeLayout->addWidget(bluetoothCountText);
  connTypeLayout->addStretch();
  jsLayout->addLayout(connTypeLayout);

  QTextEdit *assignments = new QTextEdit();
  assignments->setReadOnly(true);
  assignments->setMaximumHeight(90);
  assignments->setText("No active joystick assignments.");
  jsLayout->addWidget(assignments);

  QHBoxLayout *mainAssignmentLayout = new QHBoxLayout();
  mainAssignmentLayout->addWidget(new QLabel("Primary controls:"));
  QComboBox *mainControllerTarget = new QComboBox();
  mainControllerTarget->setEditable(true);
  mainControllerTarget->addItems(QStringList() << "Player 1 / Ego Car" << "Player 2 / NPC Car" << "Player 3 / Support Car");
  mainAssignmentLayout->addWidget(mainControllerTarget);
  jsLayout->addLayout(mainAssignmentLayout);

  QHBoxLayout *controllerLayout = new QHBoxLayout();

  QVBoxLayout *leftControllerLayout = new QVBoxLayout();
  QGroupBox *leftStickGroup = new QGroupBox();
  leftStickGroup->setAlignment(Qt::AlignHCenter);
  QGridLayout *leftStickGrid = new QGridLayout();
  QLabel *leftUpLabel = new QLabel("↑");
  QLabel *leftLeftLabel = new QLabel("←");
  QLabel *leftCenterLabel = new QLabel("L");
  QLabel *leftRightLabel = new QLabel("→");
  QLabel *leftDownLabel = new QLabel("↓");
  leftCenterLabel->setStyleSheet("font-weight: bold; border: 1px solid #888; border-radius: 12px; padding: 4px; min-width: 20px;");
  leftUpLabel->setAlignment(Qt::AlignCenter);
  leftLeftLabel->setAlignment(Qt::AlignCenter);
  leftCenterLabel->setAlignment(Qt::AlignCenter);
  leftRightLabel->setAlignment(Qt::AlignCenter);
  leftDownLabel->setAlignment(Qt::AlignCenter);
  leftStickGrid->addWidget(leftUpLabel, 0, 1);
  leftStickGrid->addWidget(leftLeftLabel, 1, 0);
  leftStickGrid->addWidget(leftCenterLabel, 1, 1);
  leftStickGrid->addWidget(leftRightLabel, 1, 2);
  leftStickGrid->addWidget(leftDownLabel, 2, 1);
  leftStickGroup->setLayout(leftStickGrid);
  leftControllerLayout->addWidget(leftStickGroup);

  QGroupBox *leftDpadGroup = new QGroupBox("D-Pad (Display)");
  QGridLayout *leftDpadGrid = new QGridLayout();
  QLabel *dpadUp = new QLabel("↑");
  QLabel *dpadLeft = new QLabel("←");
  QLabel *dpadRight = new QLabel("→");
  QLabel *dpadDown = new QLabel("↓");
  dpadUp->setAlignment(Qt::AlignCenter);
  dpadLeft->setAlignment(Qt::AlignCenter);
  dpadRight->setAlignment(Qt::AlignCenter);
  dpadDown->setAlignment(Qt::AlignCenter);
  dpadUp->setStyleSheet("color: #333; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; padding: 3px;");
  dpadLeft->setStyleSheet("color: #333; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; padding: 3px;");
  dpadRight->setStyleSheet("color: #333; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; padding: 3px;");
  dpadDown->setStyleSheet("color: #333; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; padding: 3px;");
  dpadUp->setMinimumSize(28, 22);
  dpadLeft->setMinimumSize(28, 22);
  dpadRight->setMinimumSize(28, 22);
  dpadDown->setMinimumSize(28, 22);
  leftDpadGrid->addWidget(dpadUp, 0, 1);
  leftDpadGrid->addWidget(dpadLeft, 1, 0);
  leftDpadGrid->addWidget(dpadRight, 1, 2);
  leftDpadGrid->addWidget(dpadDown, 2, 1);
  leftDpadGroup->setLayout(leftDpadGrid);

  QPushButton *l1ValueLabel = new QPushButton("L1");
  l1ValueLabel->setEnabled(false);
  QPushButton *ltValueLabel = new QPushButton("L2: 0.00");
  ltValueLabel->setEnabled(false);
  leftControllerLayout->addWidget(l1ValueLabel);
  leftControllerLayout->addWidget(ltValueLabel);

  QPushButton *l3ValueLabel = new QPushButton("L3");
  l3ValueLabel->setEnabled(false);
  leftControllerLayout->addWidget(l3ValueLabel);

  leftControllerLayout->addWidget(leftDpadGroup);

  leftControllerLayout->addStretch();

  QVBoxLayout *rightControllerLayout = new QVBoxLayout();
  QGroupBox *rightStickGroup = new QGroupBox();
  rightStickGroup->setAlignment(Qt::AlignHCenter);
  QGridLayout *rightStickGrid = new QGridLayout();
  QLabel *rightUpLabel = new QLabel("↑");
  QLabel *rightLeftLabel = new QLabel("←");
  QLabel *rightCenterLabel = new QLabel("R");
  QLabel *rightRightLabel = new QLabel("→");
  QLabel *rightDownLabel = new QLabel("↓");
  rightCenterLabel->setStyleSheet("font-weight: bold; border: 1px solid #888; border-radius: 12px; padding: 4px; min-width: 20px;");
  rightUpLabel->setAlignment(Qt::AlignCenter);
  rightLeftLabel->setAlignment(Qt::AlignCenter);
  rightCenterLabel->setAlignment(Qt::AlignCenter);
  rightRightLabel->setAlignment(Qt::AlignCenter);
  rightDownLabel->setAlignment(Qt::AlignCenter);
  rightStickGrid->addWidget(rightUpLabel, 0, 1);
  rightStickGrid->addWidget(rightLeftLabel, 1, 0);
  rightStickGrid->addWidget(rightCenterLabel, 1, 1);
  rightStickGrid->addWidget(rightRightLabel, 1, 2);
  rightStickGrid->addWidget(rightDownLabel, 2, 1);
  rightStickGroup->setLayout(rightStickGrid);
  rightControllerLayout->addWidget(rightStickGroup);

  QPushButton *r1ValueLabel = new QPushButton("R1");
  r1ValueLabel->setEnabled(false);
  QPushButton *rtValueLabel = new QPushButton("R2: 0.00");
  rtValueLabel->setEnabled(false);

  rightControllerLayout->addWidget(r1ValueLabel);
  rightControllerLayout->addWidget(rtValueLabel);

  QPushButton *r3ValueLabel = new QPushButton("R3");
  r3ValueLabel->setEnabled(false);
  rightControllerLayout->addWidget(r3ValueLabel);

  QGroupBox *buttonsGroup = new QGroupBox("Buttons & Function Mapping");
  QGridLayout *buttonsGrid = new QGridLayout();
  buttonsGrid->setHorizontalSpacing(6);
  buttonsGrid->setVerticalSpacing(4);
  buttonsGrid->addWidget(new QLabel("Button"), 0, 0);
  buttonsGrid->addWidget(new QLabel("Pressed"), 0, 1);
  buttonsGrid->addWidget(new QLabel("Function"), 0, 2);

  QStringList functionOptions = {
    "Accelerate", "Brake", "HandBrake", "Lights", "Horn",
    "Gear Up", "Gear Down", "Camera Toggle", "Autopilot Toggle", "Custom"
  };

  QCheckBox *btnA = new QCheckBox("A");
  QCheckBox *btnB = new QCheckBox("B");
  QCheckBox *btnX = new QCheckBox("X");
  QCheckBox *btnY = new QCheckBox("Y");
  btnA->setEnabled(false);
  btnB->setEnabled(false);
  btnX->setEnabled(false);
  btnY->setEnabled(false);

  QComboBox *mapA = new QComboBox();
  QComboBox *mapB = new QComboBox();
  QComboBox *mapX = new QComboBox();
  QComboBox *mapY = new QComboBox();
  mapA->addItems(functionOptions);
  mapB->addItems(functionOptions);
  mapX->addItems(functionOptions);
  mapY->addItems(functionOptions);
  mapA->setCurrentText("Accelerate");
  mapB->setCurrentText("Brake");
  mapX->setCurrentText("HandBrake");
  mapY->setCurrentText("Lights");
  mapA->setFixedWidth(130);
  mapB->setFixedWidth(130);
  mapX->setFixedWidth(130);
  mapY->setFixedWidth(130);

  buttonsGrid->addWidget(new QLabel("A"), 1, 0);
  buttonsGrid->addWidget(btnA, 1, 1);
  buttonsGrid->addWidget(mapA, 1, 2);
  buttonsGrid->addWidget(new QLabel("B"), 2, 0);
  buttonsGrid->addWidget(btnB, 2, 1);
  buttonsGrid->addWidget(mapB, 2, 2);
  buttonsGrid->addWidget(new QLabel("X"), 3, 0);
  buttonsGrid->addWidget(btnX, 3, 1);
  buttonsGrid->addWidget(mapX, 3, 2);
  buttonsGrid->addWidget(new QLabel("Y"), 4, 0);
  buttonsGrid->addWidget(btnY, 4, 1);
  buttonsGrid->addWidget(mapY, 4, 2);
  buttonsGroup->setLayout(buttonsGrid);
  buttonsGroup->setMaximumWidth(300);
  rightControllerLayout->addWidget(buttonsGroup);

  controllerLayout->addLayout(leftControllerLayout, 1);
  controllerLayout->addSpacing(10);
  controllerLayout->addLayout(rightControllerLayout, 1);
  jsLayout->addLayout(controllerLayout);

  auto setIndicatorState = [](QRadioButton *indicator, bool active) {
    indicator->setChecked(active);
    indicator->setStyleSheet(active ? "color: #2E7D32;" : "color: #D32F2F;");
  };

  auto setDpadState = [](QLabel *label, const QString &arrow, bool pressed) {
    label->setText(arrow);
    label->setStyleSheet(pressed
      ? "color: #111; border: 1px solid #616161; border-radius: 4px; background: #757575; padding: 3px; font-weight: bold;"
      : "color: #333; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; padding: 3px;");
  };

  double lt = 0.0, rt = 0.0, lx = 0.0, ly = 0.0, rx = 0.0, ry = 0.0;
  bool aPressed = false, bPressed = false, xPressed = false, yPressed = false;
  bool l1Pressed = false, r1Pressed = false;
  bool l3Pressed = false, r3Pressed = false;
  bool dpadUpPressed = false, dpadDownPressed = false, dpadLeftPressed = false, dpadRightPressed = false;
  bool jsConnected = false;
  QStringList jsDeviceNames;
  auto *gamepadManager = new carla_studio::input::GamepadManager(&window);
  QString jsName;
  std::vector<QWidget *> joystickMirrorWindows;
  std::vector<QLabel *> joystickMirrorTelemetryLabels;

  [[maybe_unused]] auto scanJoystickDevices = [&]() -> QStringList {
    return gamepadManager->deviceNames();
  };

  [[maybe_unused]] auto rebuildJoystickMirrorWindows = [&](const QStringList &allJoysticks) {
    for (QWidget *windowPtr : joystickMirrorWindows) {
      if (windowPtr) {
        windowPtr->close();
        windowPtr->deleteLater();
      }
    }
    joystickMirrorWindows.clear();
    joystickMirrorTelemetryLabels.clear();

    for (int index = 1; index < allJoysticks.size(); ++index) {
      QWidget *mirrorWindow = new QWidget(nullptr, Qt::Window);
      mirrorWindow->setWindowTitle(QString("Joystick %1").arg(index + 1));
      mirrorWindow->resize(340, 220);
      mirrorWindow->move(180 + (index * 24), 160 + (index * 24));

      QVBoxLayout *mirrorLayout = new QVBoxLayout();
      mirrorLayout->addWidget(new QLabel(QString("Source device: %1").arg(allJoysticks[index])));
      QHBoxLayout *assignmentLayout = new QHBoxLayout();
      assignmentLayout->addWidget(new QLabel("Controlling:"));
      QComboBox *targetCombo = new QComboBox();
      targetCombo->setEditable(true);
      targetCombo->addItems(QStringList()
        << QString("Player %1 / Car %1").arg(index + 1)
        << QString("Player %1 / Ego Car").arg(index + 1)
        << QString("Player %1 / Support Car").arg(index + 1));
      assignmentLayout->addWidget(targetCombo);
      mirrorLayout->addLayout(assignmentLayout);

      QLabel *mirrorTelemetry = new QLabel("Awaiting telemetry...");
      mirrorTelemetry->setWordWrap(true);
      mirrorTelemetry->setStyleSheet("border: 1px solid #9e9e9e; border-radius: 4px; background: #f5f5f5; padding: 6px;");
      mirrorLayout->addWidget(mirrorTelemetry);

      mirrorWindow->setLayout(mirrorLayout);
      mirrorWindow->show();

      joystickMirrorWindows.push_back(mirrorWindow);
      joystickMirrorTelemetryLabels.push_back(mirrorTelemetry);
    }
  };

  auto updateTelemetry = [&]() {
    leftUpLabel->setText("↑");
    leftLeftLabel->setText("←");
    leftRightLabel->setText("→");
    leftDownLabel->setText("↓");

    rightUpLabel->setText("↑");
    rightLeftLabel->setText("←");
    rightRightLabel->setText("→");
    rightDownLabel->setText("↓");

    const bool l2Pressed = lt > 0.05;
    const bool r2Pressed = rt > 0.05;
    ltValueLabel->setText(l2Pressed
      ? QString("L2: %1 (Pressed)").arg(lt, 0, 'f', 2)
      : QString("L2: %1").arg(lt, 0, 'f', 2));
    rtValueLabel->setText(r2Pressed
      ? QString("R2: %1 (Pressed)").arg(rt, 0, 'f', 2)
      : QString("R2: %1").arg(rt, 0, 'f', 2));
    ltValueLabel->setStyleSheet(l2Pressed
      ? "font-family: monospace; border: 1px solid #616161; border-radius: 4px; background: #757575; color: #111; padding: 3px; font-weight: bold;"
      : "font-family: monospace; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; color: #333; padding: 3px;");
    rtValueLabel->setStyleSheet(r2Pressed
      ? "font-family: monospace; border: 1px solid #616161; border-radius: 4px; background: #757575; color: #111; padding: 3px; font-weight: bold;"
      : "font-family: monospace; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; color: #333; padding: 3px;");

    l1ValueLabel->setText(l1Pressed ? "L1: Pressed" : "L1");
    r1ValueLabel->setText(r1Pressed ? "R1: Pressed" : "R1");
    l1ValueLabel->setStyleSheet(l1Pressed
      ? "font-family: monospace; border: 1px solid #616161; border-radius: 4px; background: #757575; color: #111; padding: 3px; font-weight: bold;"
      : "font-family: monospace; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; color: #333; padding: 3px;");
    r1ValueLabel->setStyleSheet(r1Pressed
      ? "font-family: monospace; border: 1px solid #616161; border-radius: 4px; background: #757575; color: #111; padding: 3px; font-weight: bold;"
      : "font-family: monospace; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; color: #333; padding: 3px;");

    l3ValueLabel->setText(l3Pressed ? "L3: Pressed" : "L3");
    r3ValueLabel->setText(r3Pressed ? "R3: Pressed" : "R3");
    l3ValueLabel->setStyleSheet(l3Pressed
      ? "font-family: monospace; border: 1px solid #616161; border-radius: 4px; background: #757575; color: #111; padding: 3px; font-weight: bold;"
      : "font-family: monospace; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; color: #333; padding: 3px;");
    r3ValueLabel->setStyleSheet(r3Pressed
      ? "font-family: monospace; border: 1px solid #616161; border-radius: 4px; background: #757575; color: #111; padding: 3px; font-weight: bold;"
      : "font-family: monospace; border: 1px solid #9e9e9e; border-radius: 4px; background: #e0e0e0; color: #333; padding: 3px;");

    btnA->setChecked(aPressed);
    btnB->setChecked(bPressed);
    btnX->setChecked(xPressed);
    btnY->setChecked(yPressed);

    setDpadState(dpadUp, "↑", dpadUpPressed);
    setDpadState(dpadDown, "↓", dpadDownPressed);
    setDpadState(dpadLeft, "←", dpadLeftPressed);
    setDpadState(dpadRight, "→", dpadRightPressed);

    const QString mirrorText = QString("Controls: %1\nL(%2, %3)  R(%4, %5)\nL2: %6  R2: %7\nA:%8 B:%9 X:%10 Y:%11")
      .arg(mainControllerTarget->currentText())
      .arg(lx, 0, 'f', 2)
      .arg(ly, 0, 'f', 2)
      .arg(rx, 0, 'f', 2)
      .arg(ry, 0, 'f', 2)
      .arg(lt, 0, 'f', 2)
      .arg(rt, 0, 'f', 2)
      .arg(aPressed ? "On" : "Off")
      .arg(bPressed ? "On" : "Off")
      .arg(xPressed ? "On" : "Off")
      .arg(yPressed ? "On" : "Off");
    for (QLabel *label : joystickMirrorTelemetryLabels) {
      if (label) {
        label->setText(mirrorText);
      }
    }
  };

  auto resetJoystickUi = [&]() {
    lt = rt = lx = ly = rx = ry = 0.0;
    aPressed = bPressed = xPressed = yPressed = false;
    l1Pressed = r1Pressed = false;
    l3Pressed = r3Pressed = false;
    dpadUpPressed = dpadDownPressed = dpadLeftPressed = dpadRightPressed = false;
    jsStatus->setText("Joystick: not connected");
    setControlGroupConnected(jsGroup, false);
    usbCountText->setText("x0");
    bluetoothCountText->setText("x0");
    assignments->setText("No active joystick assignments.");
    setIndicatorState(usbIndicator, false);
    setIndicatorState(bluetoothIndicator, false);
    updateTelemetry();
  };

  auto tryConnectJoystick = [&]() {
    const QVector<carla_studio::input::GamepadDeviceInfo> devices = gamepadManager->devices();
    if (devices.isEmpty()) {
      jsConnected = false;
      jsDeviceNames.clear();
      jsName.clear();
      resetJoystickUi();
      return;
    }

    jsConnected = true;
    jsName = devices.first().name;
    jsDeviceNames = gamepadManager->deviceNames();
    jsStatus->setText("Joystick connected: " + jsName);
    setControlGroupConnected(jsGroup, true);
    int usbCount = 0;
    int btCount = 0;
    for (const auto &device : devices) {
      const QString lower = device.name.toLower();
      if (device.connection == carla_studio::input::GamepadConnection::Bluetooth ||
          lower.contains("bluetooth") || lower.contains("wireless")) {
        ++btCount;
      } else {
        ++usbCount;
      }
    }
    usbCountText->setText(QString("x%1").arg(usbCount));
    bluetoothCountText->setText(QString("x%1").arg(btCount));
    setIndicatorState(usbIndicator, usbCount > 0);
    setIndicatorState(bluetoothIndicator, btCount > 0);
    assignments->setText(QString("#1 %1 -> EGO Vehicle Control").arg(jsName));
    rebuildJoystickMirrorWindows(jsDeviceNames);
    updateTelemetry();
  };

  auto pollJoystick = [&]() {
    gamepadManager->pollOnce();
    if (gamepadManager->deviceCount() == 0) {
      if (jsConnected) {
        jsConnected = false;
        jsDeviceNames.clear();
        jsName.clear();
        resetJoystickUi();
      }
      return;
    }
    if (!jsConnected || gamepadManager->deviceNames() != jsDeviceNames) {
      tryConnectJoystick();
    }

    const carla_studio::input::GamepadState pad = gamepadManager->state(0);
    const bool changed =
      lx != pad.lx || ly != pad.ly || rx != pad.rx || ry != pad.ry ||
      lt != pad.lt || rt != pad.rt ||
      aPressed != pad.a || bPressed != pad.b || xPressed != pad.x || yPressed != pad.y ||
      l1Pressed != pad.l1 || r1Pressed != pad.r1 || l3Pressed != pad.l3 || r3Pressed != pad.r3 ||
      dpadUpPressed != pad.dpadUp || dpadDownPressed != pad.dpadDown ||
      dpadLeftPressed != pad.dpadLeft || dpadRightPressed != pad.dpadRight;
    lx = pad.lx; ly = pad.ly; rx = pad.rx; ry = pad.ry;
    lt = pad.lt; rt = pad.rt;
    aPressed = pad.a; bPressed = pad.b; xPressed = pad.x; yPressed = pad.y;
    l1Pressed = pad.l1; r1Pressed = pad.r1; l3Pressed = pad.l3; r3Pressed = pad.r3;
    dpadUpPressed = pad.dpadUp; dpadDownPressed = pad.dpadDown;
    dpadLeftPressed = pad.dpadLeft; dpadRightPressed = pad.dpadRight;
    if (changed) {
      updateTelemetry();
    }
  };

  QTimer *joystickTimer = new QTimer(&window);
  QObject::connect(joystickTimer, &QTimer::timeout, &window, [&]() { pollJoystick(); });
  joystickTimer->start(50);

  QTimer *keyboardStateTimer = new QTimer(&window);
  QObject::connect(keyboardStateTimer, &QTimer::timeout, &window, [&]() {
    setControlGroupConnected(kbGroup, isKeyboardConnected());
  });
  keyboardStateTimer->start(2000);

  tryConnectJoystick();
  jsLayout->addStretch();
  jsGroup->setLayout(jsLayout);

  QString detectedEngineLabel = "Unreal ?";
  QString remoteRuntimeUser = guiOverrides.remoteUser.trimmed();
  QString remoteRuntimePass = guiOverrides.remotePass.trimmed();
  QString remoteRuntimeBindAddress = guiOverrides.remoteBindAddress.trimmed();
  if (remoteRuntimeUser.isEmpty()) {
    remoteRuntimeUser = QString::fromLocal8Bit(qgetenv("CARLA_REMOTE_USER")).trimmed();
  }
  if (remoteRuntimePass.isEmpty()) {
    remoteRuntimePass = QString::fromLocal8Bit(qgetenv("CARLA_REMOTE_PASS")).trimmed();
  }
  if (remoteRuntimeBindAddress.isEmpty()) {
    remoteRuntimeBindAddress = QString::fromLocal8Bit(qgetenv("CARLA_REMOTE_BIND_ADDRESS")).trimmed();
  }

  // Helper: load / save per-host credentials from QSettings.
  auto loadStoredCreds = [&](const QString &host) {
    if (host.isEmpty()) return;
    if (remoteRuntimeUser.isEmpty())
      remoteRuntimeUser = QSettings().value(QString("remote/cred/%1/user").arg(host)).toString().trimmed();
    if (remoteRuntimePass.isEmpty())
      remoteRuntimePass = QSettings().value(QString("remote/cred/%1/pass").arg(host)).toString().trimmed();
  };
  // Apply stored credentials for the initial host (--remote-host or last saved host).
  {
    const QString initHost = guiOverrides.host.isEmpty()
                               ? QSettings().value("carla/last_host").toString().trimmed()
                               : guiOverrides.host;
    loadStoredCreds(initHost);
  }

  // --- Remote probe cache ---
  // sshpass availability is checked once and cached so we never re-spawn a shell
  // just to locate the binary on every poll cycle.
  bool g_sshpassCheckDone = false;
  bool g_sshpassOk        = false;

  // badge: last result of the SSH source-tree probe so updateStatusBadge() is instant.
  QString g_cachedBadgeLabel;
  bool    g_badgeProbeInflight = false;
  QElapsedTimer g_badgeProbeClock;

  // port: last result of the async port-reachability probe.
  //  -1 = never probed / unknown   0 = not reachable   >0 = port number
  int  g_cachedPortResult  = -1;
  bool g_portProbeInflight = false;
  QElapsedTimer g_portProbeClock;

  // Minimum interval (ms) between successive remote probes so we never
  // saturate the SSH connection.
  static constexpr int kRemotePortProbeIntervalMs  = 8000;
  static constexpr int kRemoteBadgeProbeIntervalMs = 30000;

  auto probeInstalledCarlaVersion = [&]() -> QString {
    const QString root = carla_root_path ? carla_root_path->text().trimmed() : QString();
    if (root.isEmpty()) return QString();

    for (const QString &p : { root + "/VERSION", root + "/version.txt" }) {
      QFile f(p);
      if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString raw = QString::fromUtf8(f.readLine()).trimmed();
        if (!raw.isEmpty()) return raw;
      }
    }

    // Packages put the version in the directory name (Carla-1.0-Linux-Shipping);
    // otherwise leave it to the caller, which falls back to the linked libcarla.
    if (QFileInfo(root + "/CarlaUnreal.sh").isFile()) {
      static const QRegularExpression kDirVersion(QStringLiteral("(?:^|[-_])(\\d+\\.\\d+(?:\\.\\d+)?)(?:[-_]|$)"));
      const QRegularExpressionMatch m = kDirVersion.match(QFileInfo(root).fileName());
      if (m.hasMatch()) return m.captured(1);
    }
    return QString();
  };

  auto updateStatusBadge = [&]() {
    if (!apiWarningLabel) return;
    QString text;
    QString color;
    const bool isRemoteRuntime = runtimeTarget && runtimeTarget->currentText().endsWith("(remote)");
    const QString sbRoot = carla_root_path ? carla_root_path->text().trimmed() : QString();
    const bool hasUE5Tree = !sbRoot.isEmpty() && (
        QFileInfo(sbRoot + "/Unreal/CarlaUnreal/Source").isDir()
        || QFileInfo(sbRoot + "/Unreal/CarlaUE5/Source").isDir());
    const bool hasUE4Tree = !sbRoot.isEmpty()
        && QFileInfo(sbRoot + "/Unreal/CarlaUE4/Source").isDir();
    // Fire an async badge probe if the cache is stale, then use cached value.
    // This keeps updateStatusBadge() instant (no blocking SSH).
    auto fireBadgeProbeIfNeeded = [&]() {
      if (!isRemoteRuntime || sbRoot.isEmpty()) return;
      if (g_badgeProbeInflight) return;
      if (g_badgeProbeClock.isValid()
          && g_badgeProbeClock.elapsed() < kRemoteBadgeProbeIntervalMs) return;

      QString host = targetHost ? targetHost->text().trimmed() : QString();
      if (host.isEmpty()) {
        const QString runtimeText = runtimeTarget ? runtimeTarget->currentText() : QString();
        host = runtimeText.left(runtimeText.size() - 9).trimmed(); // strip " (remote)"
      }
      if (host.isEmpty()) return;
      // Use remoteRuntimeUser if set; otherwise omit user@ and let SSH config decide.
      const QString sshTarget = remoteRuntimeUser.isEmpty()
                                  ? host
                                  : QString("%1@%2").arg(remoteRuntimeUser, host);

      if (!g_sshpassCheckDone) {
        QProcess chk; chk.start("/bin/sh", {"-c", "command -v sshpass"});
        chk.waitForFinished(1000);
        g_sshpassOk = (chk.exitCode() == 0);
        g_sshpassCheckDone = true;
      }

      auto shEsc = [](const QString &s) {
        QString o = s; o.replace("'", "'\\''"); return "'" + o + "'";
      };
      const QString probeCmd = QString(
        "if [ -d %1/Unreal/CarlaUnreal/Source ] || [ -d %1/Unreal/CarlaUE5/Source ];"
        " then echo UE5;"
        " elif [ -d %1/Unreal/CarlaUE4/Source ]; then echo UE4;"
        " else echo NONE; fi").arg(shEsc(sbRoot));

      QString program = "ssh"; QStringList args;
      if (!remoteRuntimePass.isEmpty() && g_sshpassOk) {
        program = "sshpass"; args << "-p" << remoteRuntimePass << "ssh";
      }
      if (!remoteRuntimeBindAddress.isEmpty())
        args << "-o" << QString("BindAddress=%1").arg(remoteRuntimeBindAddress);
      args << "-o" << "StrictHostKeyChecking=accept-new"
           << "-o" << "ConnectTimeout=3"
           << sshTarget << probeCmd;

      auto *proc = new QProcess(&window);
      g_badgeProbeInflight = true;
      QObject::connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
        &window, [proc, &g_badgeProbeInflight, &g_cachedBadgeLabel,
                  &g_badgeProbeClock]
                 (int exitCode, QProcess::ExitStatus) {
          proc->deleteLater();
          g_badgeProbeInflight = false;
          g_badgeProbeClock.restart();
          if (exitCode == 0) {
            const QString out = QString::fromLocal8Bit(proc->readAllStandardOutput()).trimmed();
            if (out == "UE5")      g_cachedBadgeLabel = QStringLiteral("Carla(src) w/ UE5");
            else if (out == "UE4") g_cachedBadgeLabel = QStringLiteral("Carla(src) w/ UE4");
            else                   g_cachedBadgeLabel.clear();
          }
          if (g_refreshStatusBadge) g_refreshStatusBadge();
        });
      proc->start(program, args);
    };
    fireBadgeProbeIfNeeded();
    const QString remoteSrcText = g_cachedBadgeLabel;
    const QString remoteFallbackSrcText = [=]() -> QString {
      if (!isRemoteRuntime || sbRoot.isEmpty()) return QString();
      if (detectedEngineLabel.contains("4")) return QStringLiteral("Carla(src) w/ UE4");
      if (detectedEngineLabel.contains("5")) return QStringLiteral("Carla(src) w/ UE5");
      // Engine unknown locally — badge probe is in-flight; show a clean
      // placeholder instead of the confusing "UE?" that users read as
      // "not built".
      return g_badgeProbeInflight
        ? QStringLiteral("Carla (remote · detecting…)")
        : QStringLiteral("Carla (remote · src)");
    }();

    if (!rootConfiguredOk) {
      text  = "Not Configured (click to configure)";
      color = "#F9A825";
    } else if (!remoteSrcText.isEmpty()) {
      text = remoteSrcText;
      color = g_sdkVersionMismatch ? "#C62828" : "";
    } else if (!remoteFallbackSrcText.isEmpty()) {
      text = remoteFallbackSrcText;
      color = g_sdkVersionMismatch ? "#C62828" : "";
    } else if (hasUE5Tree || hasUE4Tree) {
      text = QString("Carla(src) w/ UE%1").arg(hasUE5Tree ? 5 : 4);
      color = g_sdkVersionMismatch ? "#C62828" : "";
    } else if (g_sdkVersionMismatch) {
      const QString v = g_reportedSimVersion.isEmpty()
                         ? QStringLiteral("?")
                         : g_reportedSimVersion;
      text  = QString("CARLA %1 with %2").arg(v, detectedEngineLabel);
      color = "#C62828";
    } else {
      QString v = probeInstalledCarlaVersion();
      if (v.isEmpty()) {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
        v = QString::fromLatin1(carla::version());
#else
        v = QStringLiteral("offline");
#endif
      }
      text = QString("CARLA %1 with %2").arg(v, detectedEngineLabel);
      color = "";
    }
    apiWarningLabel->setText(text);
    apiWarningLabel->setVisible(true);
    const QString col = color.isEmpty()
                          ? QString()
                          : QString(" color: %1; font-weight: 600;").arg(color);
    apiWarningLabel->setStyleSheet(
      QString("QLabel { padding: 2px 6px; font-weight: 500;%1 }"
              "QLabel:hover { text-decoration: underline; }").arg(col));
  };

  g_refreshStatusBadge = [&]() { updateStatusBadge(); };

  auto validateCarlaRoot = [&]() {
    const QString path = carla_root_path->text().trimmed();
    const QString runtimeText = runtimeTarget ? runtimeTarget->currentText() : QString();
    const bool isRemoteRuntime = runtimeText.endsWith("(remote)")
                                 || runtimeText.startsWith("remotehost")
                                 || runtimeText.startsWith("Remote");

    const bool hasUE4    = QFileInfo(path + "/CarlaUE4.sh").isFile();
    const bool hasUE5    = QFileInfo(path + "/CarlaUE5.sh").isFile();
    // macOS packages are app bundles (CarlaUnreal-Mac-Shipping.app, ...), not .sh launchers.
    // CARLA_ROOT may be the .app bundle itself (macOS), or the folder that contains it.
    const bool hasMacApp =
        !studio::utils::macAppExecutable(path).isEmpty()
        || QFileInfo(path + "/CarlaUnreal-Mac-Shipping.app/Contents/MacOS/CarlaUnreal-Mac-Shipping").isFile()
        || QFileInfo(path + "/Mac/CarlaUnreal-Mac-Shipping.app/Contents/MacOS/CarlaUnreal-Mac-Shipping").isFile()
        || QFileInfo(path + "/CarlaUnreal.app/Contents/MacOS/CarlaUnreal").isFile();
    const bool hasUnreal = QFileInfo(path + "/CarlaUnreal.sh").isFile() || hasMacApp;
    const QString envUnrealPath = QString::fromLocal8Bit(qgetenv("CARLA_UNREAL_ENGINE_PATH")).trimmed();

    auto inferEngine = [&]() -> QString {
      const QString envLower = envUnrealPath.toLower();
      if (envLower.contains("ue5") || envLower.contains("unrealengine5") || envLower.contains("5.")) return "Unreal 5";
      if (envLower.contains("ue4") || envLower.contains("unrealengine4") || envLower.contains("4.")) return "Unreal 4";

      if (hasUE5 && !hasUE4) return "Unreal 5";
      if (hasUE4 && !hasUE5) return "Unreal 4";
      if (hasUE5 &&  hasUE4) return "Unreal 4/5";
      if (hasUnreal)         return "Unreal 5";
      return "Unreal ?";
    };

    detectedEngineLabel = inferEngine();
    const bool hasSourceTree =
        !path.isEmpty() && (
          QFileInfo(path + "/Unreal/CarlaUnreal/Source").isDir()
          || QFileInfo(path + "/Unreal/CarlaUE4/Source").isDir()
          || QFileInfo(path + "/Unreal/CarlaUE5/Source").isDir());
    rootConfiguredOk    = isRemoteRuntime
      ? !path.isEmpty()
      : (!path.isEmpty() && (hasUE4 || hasUE5 || hasUnreal || hasSourceTree));

    const bool showPathRow = !rootConfiguredOk;
    carla_root_path->setVisible(showPathRow);
    rootPathLabel->setVisible(showPathRow);

    startBtn->setEnabled(rootConfiguredOk && !launchRequestedOrRunning);
    stopBtn->setEnabled(rootConfiguredOk);

    updateStatusBadge();
    return rootConfiguredOk;
  };

  QSettings appSettings("CARLA", "CARLAStudio");
  QStringList configuredRemoteHosts = appSettings.value("remote/hosts").toStringList();
  QStringList managedSshKeys = appSettings.value("ssh/keys").toStringList();

  auto detectDockerReady = [&]() {
    QProcess dockerProbe;
    dockerProbe.start("/bin/bash", QStringList() << "-lc"
      << "command -v docker >/dev/null 2>&1 && docker info >/dev/null 2>&1");
    dockerProbe.waitForFinished(2500);
    return dockerProbe.exitStatus() == QProcess::NormalExit && dockerProbe.exitCode() == 0;
  };

  auto getSelectedLaunchArgs = [&]() -> QStringList {
    QStringList args;
    if (optRenderOffscreen->isChecked()) {
      args << "-RenderOffScreen";
    } else if (optWindowSmall->isChecked()) {
      args << "-windowed" << "-ResX=640" << "-ResY=480";
    }

    if (optQualityLow->isChecked()) {
      args << "-quality-level=Low";
    } else if (optQualityEpic->isChecked()) {
      args << "-quality-level=Epic";
    } else {
      args << "-quality-level=Low";
    }
    if (optNoSound->isChecked()) {
      args << "-nosound";
    }
    if (optRos2->isChecked()) {
      args << "--ros2";
      if (optRosCyclone->isChecked()) args << "-rmw=cyclonedds";
    }
    // CARLA 1.0 spectator/viewport post-process profile (default: Cinematic).
    if (QAction *vp = viewportProfileGroup->checkedAction(); vp && !vp->data().toString().isEmpty())
      args << QString("-ini:Engine:[ConsoleVariables]:carla.PostProcess.ViewportProfile=%1")
                .arg(vp->data().toString());
    if (optPreferNvidia->isChecked()) {
      args << "-prefernvidia";
    }
    return args;
  };

  auto fitCarlaWindowToSafeSize = []() {
    auto *poll = new QTimer();
    poll->setInterval(1000);
    auto *deadline = new QTimer();
    deadline->setSingleShot(true);
    deadline->setInterval(30000);
    QObject::connect(poll, &QTimer::timeout, [poll, deadline]() {
      QProcess find;
      find.start("xdotool", QStringList() << "search" << "--name" << "CarlaUnreal");
      if (!find.waitForFinished(800)) { return; }
      const QString out = QString::fromLocal8Bit(find.readAllStandardOutput()).trimmed();
      if (out.isEmpty()) return;
      const QStringList wids = out.split('\n');
      const QString wid = wids.last();
      QProcess geom;
      geom.start("xdotool", QStringList() << "getwindowgeometry" << wid);
      geom.waitForFinished(500);
      const QString g = QString::fromLocal8Bit(geom.readAllStandardOutput());

      if (g.contains(QRegularExpression(R"(Geometry:\s*(\d{4,})x(\d{3,}))"))) {
        QProcess resize;
        resize.start("xdotool",
            QStringList() << "windowsize" << wid << "640" << "480");
        resize.waitForFinished(500);
      }
      poll->stop();
      deadline->stop();
      poll->deleteLater();
      deadline->deleteLater();
    });
    QObject::connect(deadline, &QTimer::timeout, [poll, deadline]() {
      poll->stop();
      poll->deleteLater();
      deadline->deleteLater();
    });
    poll->start();
    deadline->start();
  };

  QObject::connect(optQualityEpic, &QAction::toggled, &window, [&](bool checked) {
    if (checked && optQualityLow->isChecked()) {
      optQualityLow->setChecked(false);
    }
    QSettings().setValue("render/quality_epic", checked);
  });
  QObject::connect(optQualityLow, &QAction::toggled, &window, [&](bool checked) {
    if (checked && optQualityEpic->isChecked()) {
      optQualityEpic->setChecked(false);
    }
    QSettings().setValue("render/quality_low", checked);
  });
  QObject::connect(optNoSound, &QAction::toggled, &window, [](bool on) {
    QSettings().setValue("render/no_sound", on);
  });
  QObject::connect(optRenderOffscreen, &QAction::toggled, &window, [&](bool on) {
    QSettings().setValue("render/launch_profile", on ? "headless" : "windowed");
    if (on && optWindowSmall->isChecked()) optWindowSmall->setChecked(false);
  });
  QObject::connect(optWindowSmall, &QAction::toggled, &window, [&](bool on) {
    QSettings().setValue("render/window_small", on);
    if (on && optRenderOffscreen->isChecked()) optRenderOffscreen->setChecked(false);
  });

  {
    QSettings s;
    optQualityLow->setChecked(s.value("render/quality_low",     true ).toBool());
    optQualityEpic->setChecked(s.value("render/quality_epic",   false).toBool());
    optNoSound->setChecked(s.value("render/no_sound",           true ).toBool());

    // Start launches CARLA headless (-RenderOffScreen, no server window) unless the user has
    // chosen a windowed launch; the previews show the simulation. A new key, so the old forced
    // "render/offscreen=false" does not count as a user choice.
    const bool headless = s.value("render/launch_profile", "headless").toString() == "headless";
    QSignalBlocker blockOffscreen(optRenderOffscreen), blockWindowed(optWindowSmall);
    optRenderOffscreen->setChecked(headless);
    optWindowSmall->setChecked(!headless && s.value("render/window_small", true).toBool());
  }

  auto refreshRuntimeOptions = [&]() {
    const QString previous = runtimeTarget->currentText();
    runtimeTarget->clear();
    runtimeTarget->addItem("localhost");

    const bool dockerReady = detectDockerReady();
    const int dockerIndex = runtimeTarget->count();
    runtimeTarget->addItem(dockerReady ? "container" : "container (Docker not configured)");

    if (configuredRemoteHosts.isEmpty()) {
      const int remoteIndex = runtimeTarget->count();
      runtimeTarget->addItem("remotehost - Please configure in settings");
      if (QStandardItemModel *model = qobject_cast<QStandardItemModel *>(runtimeTarget->model())) {
        if (QStandardItem *item = model->item(remoteIndex)) {
          item->setEnabled(false);
        }
      }
    } else {
      for (const QString &host : configuredRemoteHosts) {
        runtimeTarget->addItem(QString("%1 (remote)").arg(host));
      }
    }

    if (QStandardItemModel *model = qobject_cast<QStandardItemModel *>(runtimeTarget->model())) {
      if (QStandardItem *dockerItem = model->item(dockerIndex)) {
        dockerItem->setEnabled(dockerReady);
      }
    }

    const int previousIndex = runtimeTarget->findText(previous);
    if (previousIndex >= 0) {
      runtimeTarget->setCurrentIndex(previousIndex);
    } else {
      runtimeTarget->setCurrentIndex(0);
    }
  };

  auto populateScenarios = [&]() {
    const QString previous = scenarioSelect->currentText();
    QSet<QString> scenarios;
    const QStringList defaults = {"Town01", "Town02", "Town03", "Town04", "Town05", "Town06"};
    for (const QString &town : defaults) {
      scenarios.insert(town);
    }

    const QString rootPath = carla_root_path->text().trimmed();
    const QStringList mapPaths = {
      rootPath + "/Unreal/CarlaUnreal/Content/Carla/Maps",
      rootPath + "/Unreal/CarlaUE5/Content/Carla/Maps",
      rootPath + "/Unreal/CarlaUE4/Content/Carla/Maps"
    };
    for (const QString &path : mapPaths) {
      QDir dir(path);
      if (!dir.exists()) {
        continue;
      }
      const QStringList umaps = dir.entryList(QStringList() << "*.umap", QDir::Files);
      for (const QString &umap : umaps) {
        scenarios.insert(QFileInfo(umap).baseName());
      }
    }

    QStringList sorted = scenarios.values();
    sorted.sort(Qt::CaseInsensitive);
    scenarioSelect->clear();

    scenarioSelect->addItems(sorted);
    const int idx = scenarioSelect->findText(previous);
    scenarioSelect->setCurrentIndex(idx >= 0 ? idx : 0);
  };

  auto runtimeIsRemote = [&]() -> bool {
    if (!runtimeTarget) return false;
    const QString t = runtimeTarget->currentText();
    return t.endsWith("(remote)") || t.startsWith("remotehost") || t.startsWith("Remote");
  };

  auto selectedRemoteHost = [&]() -> QString {
    QString host = targetHost ? targetHost->text().trimmed() : QString();
    if (!host.isEmpty()) return host;
    const QString runtimeText = runtimeTarget ? runtimeTarget->currentText().trimmed() : QString();
    if (runtimeText.endsWith("(remote)")) {
      host = runtimeText.left(runtimeText.size() - int(strlen(" (remote)"))).trimmed();
      if (!host.isEmpty()) return host;
    }
    return QSettings().value("carla/last_host").toString().trimmed();
  };

  // Synchronous port-reachability check — used for one-shot calls (e.g. docker
  // attach, stop detection) where we know we're already on a worker/timer path
  // and a brief block is acceptable.  NOT used in the 2-second poll loop.
  auto isCarlaPortReachable = [&](int port) -> bool {
    if (port <= 0) return false;

    if (runtimeIsRemote()) {
      const QString host = selectedRemoteHost();
      if (host.isEmpty()) return false;

      // Fast path: direct TCP from this machine to the remote host.
      // Works whenever the RPC port is exposed on the network (the normal case).
      {
        QProcess direct;
        direct.start("/bin/sh", QStringList() << "-c"
          << QString("nc -z -w2 %1 %2 >/dev/null 2>&1").arg(host).arg(port));
        direct.waitForFinished(3000);
        if (direct.exitStatus() == QProcess::NormalExit && direct.exitCode() == 0)
          return true;
      }

      // Slow path: SSH tunnel probe (firewall / NAT scenario where only SSH is exposed).
      const QString sshTarget = remoteRuntimeUser.isEmpty()
                                  ? host
                                  : QString("%1@%2").arg(remoteRuntimeUser, host);

      // Lazy one-time sshpass check
      if (!g_sshpassCheckDone) {
        QProcess chk; chk.start("/bin/sh", {"-c", "command -v sshpass"});
        chk.waitForFinished(1000);
        g_sshpassOk = (chk.exitCode() == 0);
        g_sshpassCheckDone = true;
      }

      QString program = "ssh"; QStringList args;
      if (!remoteRuntimePass.isEmpty() && g_sshpassOk) {
        program = "sshpass"; args << "-p" << remoteRuntimePass << "ssh";
      }
      if (!remoteRuntimeBindAddress.isEmpty())
        args << "-o" << QString("BindAddress=%1").arg(remoteRuntimeBindAddress);
      args << "-o" << "StrictHostKeyChecking=accept-new"
           << "-o" << "ConnectTimeout=2"
           << sshTarget
           << QString("nc -z -w1 127.0.0.1 %1 >/dev/null 2>&1").arg(port);

      QProcess p; p.start(program, args);
      if (!p.waitForFinished(3500)) { p.kill(); p.waitForFinished(500); return false; }
      return p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
    }

    // Local probe
    QProcess probe;
    probe.start("/bin/sh", QStringList() << "-c"
      << QString("nc -z -w1 127.0.0.1 %1 >/dev/null 2>&1").arg(port));
    probe.waitForFinished(2000);
    return probe.exitStatus() == QProcess::NormalExit && probe.exitCode() == 0;
  };

  // Quick synchronous scan — only for local mode or one-shot contexts.
  // For the remote poll loop, scheduleAsyncRemotePortProbe() is used instead.
  auto scanCarlaPort = [&]() -> int {
    const int configured = portSpin ? portSpin->value() : 2000;
    if (isCarlaPortReachable(configured)) return configured;
    return -1;
  };

  // Schedule an async (non-blocking) remote port probe and update status from
  // the result.  Safe to call on every poll cycle — internally rate-limited.
  auto scheduleAsyncRemotePortProbe = [&]() {
    if (!runtimeIsRemote()) return;
    if (g_portProbeInflight) return;
    if (g_portProbeClock.isValid()
        && g_portProbeClock.elapsed() < kRemotePortProbeIntervalMs) {
      // Use the cached result without launching a new SSH process.
      if (g_cachedPortResult > 0 && !launchRequestedOrRunning) {
        if (portSpin && portSpin->value() != g_cachedPortResult)
          portSpin->setValue(g_cachedPortResult);
        setSimulationStatus(QString("Running (detected existing CARLA on port %1)")
                            .arg(g_cachedPortResult));
      }
      return;
    }

    const QString host = selectedRemoteHost();
    if (host.isEmpty()) return;
    const QString sshTarget = remoteRuntimeUser.isEmpty()
                                ? host
                                : QString("%1@%2").arg(remoteRuntimeUser, host);

    if (!g_sshpassCheckDone) {
      QProcess chk; chk.start("/bin/sh", {"-c", "command -v sshpass"});
      chk.waitForFinished(1000);
      g_sshpassOk = (chk.exitCode() == 0);
      g_sshpassCheckDone = true;
    }

    const int probePort = portSpin ? portSpin->value() : 2000;
    QString program = "ssh"; QStringList args;
    if (!remoteRuntimePass.isEmpty() && g_sshpassOk) {
      program = "sshpass"; args << "-p" << remoteRuntimePass << "ssh";
    }
    if (!remoteRuntimeBindAddress.isEmpty())
      args << "-o" << QString("BindAddress=%1").arg(remoteRuntimeBindAddress);
    args << "-o" << "StrictHostKeyChecking=accept-new"
         << "-o" << "ConnectTimeout=2"
         << sshTarget
         << QString("nc -z -w1 127.0.0.1 %1 >/dev/null 2>&1").arg(probePort);

    auto *proc = new QProcess(&window);
    g_portProbeInflight = true;
    QObject::connect(proc, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),
      &window, [proc, probePort, &g_portProbeInflight, &g_cachedPortResult,
                &g_portProbeClock, &launchRequestedOrRunning,
                &portSpin, &setSimulationStatus]
               (int exitCode, QProcess::ExitStatus) {
        proc->deleteLater();
        g_portProbeInflight = false;
        g_portProbeClock.restart();
        g_cachedPortResult = (exitCode == 0) ? probePort : 0;
        if (g_cachedPortResult > 0 && !launchRequestedOrRunning) {
          if (portSpin && portSpin->value() != g_cachedPortResult)
            portSpin->setValue(g_cachedPortResult);
          setSimulationStatus(QString("Running (detected existing CARLA on port %1)")
                              .arg(g_cachedPortResult));
        }
      });
    proc->start(program, args);
  };

  // Network-card sampling state (persists across refreshProcessList calls).
  QString netIface;          // cached interface name for the route to CARLA host
  QString netIfaceForHost;   // host for which netIface was resolved
  qint64  netRxPrev   = -1;
  qint64  netTxPrev   = -1;
  qint64  netTimePrev = -1;
  qint64  netTotalRxBytes = 0;  // cumulative bytes received since session start
  qint64  netTotalTxBytes = 0;  // cumulative bytes sent
  qint64  netPreviewLastMs = -1;
  QMap<QString, double> netPreviewMbpsByName;
  qint64  remoteGpuLastProbeMs = 0;
  double  remoteGpuLastUtil = -1.0;
  qint64  remoteGpuLastMemUsedMiB = -1;
  qint64  remoteGpuLastMemTotalMiB = -1;
  // Local /proc CPU sampling state
  // carla-studio self-CPU sampling (/proc/self/stat jiffies)
  qint64  selfCpuPrevJiffies = 0;
  qint64  selfCpuPrevWallMs  = 0;
  qint64  selfMemRssKib      = 0;  // updated each refresh

  auto setProcessAreaEnabled = [&](bool enabled) {
    carla_process_table->setEnabled(enabled);
    totalCpuBar->setEnabled(enabled);
    totalMemBar->setEnabled(enabled);
    totalGpuBar->setEnabled(enabled);
    netRxBar->setEnabled(enabled);
    netTxBar->setEnabled(enabled);
  };
  setProcessAreaEnabled(false);

  refreshProcessList = [&]() {
    const bool isRemote = runtimeIsRemote();

    // ── Layout visibility: hide Co-Simulation when remote; toggle remote stat row.
    integrationsGroup->setVisible(!isRemote);
    cpuCard->setVisible(isRemote);
    memCard->setVisible(isRemote);
    gpuCard->setVisible(isRemote);
    {
      static int netCardRemote = -1;
      if (netCardRemote != int(isRemote)) { netCardRemote = int(isRemote); setNetCardRemote(isRemote); }
    }

    // ── Local usage: Studio itself and the processes it started, not the whole machine ──
    if (!isRemote) {
      static carla_studio_stats::ProcessSampler localSampler;
      QList<qint64> roots;
      roots << QCoreApplication::applicationPid();
      for (qint64 pid : trackedCarlaPids) roots << pid;
      const carla_studio_stats::Usage u = localSampler.sample(roots);
      const QString who = QString("Studio and the %1 process(es) it started or runs").arg(std::max(0, u.processes - 1));
      for (QWidget *w : {static_cast<QWidget *>(cpuCardL), static_cast<QWidget *>(memCardL), static_cast<QWidget *>(gpuCardL)})
        if (w) w->setToolTip(who);
      if (u.valid) {
        totalCpuBarL->setValue(int(u.cpuPct));
        cpuValueLabelL->setText(QString("%1%").arg(u.cpuPct, 0, 'f', 1));
        cpuSubLabelL->setText(QString("≈ %1 cores").arg(u.cores, 0, 'f', 1));
        cpuSparklineL->addSample(u.cpuPct);
      } else {
        cpuValueLabelL->setText(QStringLiteral("…"));
      }
      totalMemBarL->setValue(int(u.memPct));
      if (unifiedMemory) {   // one pool for CPU and GPU: the share of it is the headline
        memValueLabelL->setText(QString("%1%").arg(u.memPct, 0, 'f', 1));
        memSubLabelL->setText(QString("%1 / %2 GB").arg(u.memGb, 0, 'f', 1).arg(u.memTotalGb, 0, 'f', 0));
      } else {
        memValueLabelL->setText(QString("%1 GB").arg(u.memGb, 0, 'f', 1));
        memSubLabelL->setText(QString("%1 / %2 GB  (%3%)").arg(u.memGb, 0, 'f', 1).arg(u.memTotalGb, 0, 'f', 0).arg(u.memPct, 0, 'f', 1));
      }
      memSparklineL->addSample(u.memPct);
      if (u.gpuPct >= 0) {
        totalGpuBarL->setValue(int(u.gpuPct));
        gpuValueLabelL->setText(QString("%1%").arg(u.gpuPct, 0, 'f', 1));
        gpuSubLabelL->setText(u.gpuName);
        gpuSparklineL->addSample(u.gpuPct);
      } else {
        gpuValueLabelL->setText(QStringLiteral("n/a"));
      }
    } else {
      gpuValueLabelL->setText(QStringLiteral("n/a"));
      gpuSubLabelL->setText(QStringLiteral("remote runtime"));
    }
    if (!isRemote) discoverCarlaSimPids();
    totalCpuBar->setValue(0);
    totalMemBar->setValue(0);
    totalGpuBar->setValue(0);
    totalCpuBar->setFormat("0.0%");
    totalMemBar->setFormat("0.0%");
    totalGpuBar->setFormat("n/a");
    carla_process_table->setRowCount(0);

    // ── Read carla-studio self stats (common to both local and remote mode) ──
    double selfCpuPctEarly = 0.0;
    {
      QFile sf("/proc/self/stat");
      if (sf.open(QIODevice::ReadOnly)) {
        const QStringList f = QString::fromLocal8Bit(sf.readAll())
                                .split(' ', Qt::SkipEmptyParts);
        if (f.size() > 15) {
          const qint64 jiff  = f[13].toLongLong() + f[14].toLongLong();
          const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
          if (selfCpuPrevWallMs > 0 && nowMs > selfCpuPrevWallMs) {
#ifdef Q_OS_WIN
            const double hz = 100.0;   // not reached: there is no /proc to read
#else
            const double hz = static_cast<double>(sysconf(_SC_CLK_TCK));
#endif
            selfCpuPctEarly = static_cast<double>(jiff - selfCpuPrevJiffies) / hz
                              / (static_cast<double>(nowMs - selfCpuPrevWallMs) / 1000.0) * 100.0;
            selfCpuPctEarly = std::max(0.0, selfCpuPctEarly);
          }
          selfCpuPrevJiffies = jiff;
          selfCpuPrevWallMs  = nowMs;
        }
      }
      QFile st("/proc/self/status");
      if (st.open(QIODevice::ReadOnly)) {
        static const QRegularExpression reRSS(R"(VmRSS:\s+(\d+))");
        const auto m = reRSS.match(QString::fromLocal8Bit(st.readAll()));
        if (m.hasMatch()) selfMemRssKib = m.captured(1).toLongLong();
      }
    }
    const qint64 selfPidEarly = QCoreApplication::applicationPid();

    auto cardBarColor = [](QProgressBar *b, double pct, const QString &base) {
      QString color = base;
      if (pct >= 95.0)      color = "#C64545";
      else if (pct >= 75.0) color = "#D9A13A";
      b->setStyleSheet(QString(
        "QProgressBar { border: none; border-radius: 2px;"
        "  background: rgba(128,128,128,28); }"
        "QProgressBar::chunk { border-radius: 2px; background: %1; }").arg(color));
    };

    // ── Local NET: the interface to CARLA on this machine (loopback), its counters, speed and MTU ──
    if (!isRemote) {
      const carla_studio_stats::LinkSample ls = carla_studio_stats::sampleLink(QStringLiteral("localhost"));
      if (!ls.valid) {
        netLinkLabel->setText(QStringLiteral("localhost"));
      } else {
        const QString speed = ls.loopback ? QStringLiteral("no link limit")
                            : ls.speedMbps >= 1000 ? QString("%1 Gbps").arg(double(ls.speedMbps) / 1000.0, 0, 'g', 3)
                            : ls.speedMbps > 0     ? QString("%1 Mbps").arg(ls.speedMbps)
                                                   : QStringLiteral("speed n/a");
        // One line: interface and MTU, e.g. "lo0 (16384)", plus the link speed when there is one.
        netLinkLabel->setText(ls.loopback || ls.speedMbps <= 0
                                ? QString("%1 (%2)").arg(ls.iface).arg(ls.mtu)
                                : QString("%1 (%2) \u00b7 %3").arg(ls.iface).arg(ls.mtu).arg(speed));
        netLinkLabel->setToolTip(QString("CARLA runs on this machine: its traffic stays on %1 (%2), MTU %3 bytes.")
                                   .arg(ls.iface, ls.loopback ? QStringLiteral("loopback, no physical link") : speed)
                                   .arg(ls.mtu));
        if (netIfaceForHost != QLatin1String("localhost") || netIface != ls.iface) {
          netIface = ls.iface;
          netIfaceForHost = QStringLiteral("localhost");
          netRxPrev = netTxPrev = netTimePrev = -1;
        }
        netTitleLabel->setText(QStringLiteral("NET"));
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const qint64 rxNow = qint64(ls.rxBytes), txNow = qint64(ls.txBytes);
        if (netRxPrev >= 0 && now > netTimePrev && rxNow >= netRxPrev && txNow >= netTxPrev) {
          const double dt = double(now - netTimePrev) / 1000.0;
          const double rxMBs = double(rxNow - netRxPrev) / dt / 1e6;
          const double txMBs = double(txNow - netTxPrev) / dt / 1e6;
          // Bars against the link; loopback has none, so against 1 Gbps as the preview bar is.
          const double linkMBs = double(ls.speedMbps > 0 ? ls.speedMbps : 1000) / 8.0;
          const double rxPct = std::min(100.0, rxMBs / linkMBs * 100.0);
          const double txPct = std::min(100.0, txMBs / linkMBs * 100.0);
          auto fmtMBs = [](double v) -> QString {
            if (v < 0.001) return QStringLiteral("0 MB/s");
            if (v < 1.0)   return QString("%1 KB/s").arg(v * 1000.0, 0, 'f', 0);
            return QString("%1 MB/s").arg(v, 0, 'f', 2);
          };
          netRxValueLabel->setText(fmtMBs(rxMBs));
          netTxValueLabel->setText(fmtMBs(txMBs));
          netRxBar->setValue(int(rxPct));
          netTxBar->setValue(int(txPct));
          cardBarColor(netRxBar, rxPct, "#00BCD4");
          cardBarColor(netTxBar, txPct, "#26C6DA");
          netSparkline->addSample(std::max(rxPct, txPct));
          netTotalRxBytes += rxNow - netRxPrev;
          netTotalTxBytes += txNow - netTxPrev;
          auto fmtTotal = [](qint64 b) -> QString {
            if (b < 1024LL * 1024 * 100) return QString("%1 MB").arg(b / (1024 * 1024));
            return QString("%1 GB").arg(double(b) / 1024.0 / 1024.0 / 1024.0, 0, 'f', 2);
          };
          netTotalLabel->setText(QString("↓%1  ↑%2").arg(fmtTotal(netTotalRxBytes), fmtTotal(netTotalTxBytes)));
        }
        netRxPrev = rxNow;
        netTxPrev = txNow;
        netTimePrev = now;
      }
    }

    if (isRemote) {
      // In remote runtime, list actual remote CARLA/UE processes (not local ssh/sshpass helpers).
      const QString host = selectedRemoteHost();
      const QString sshTarget = remoteRuntimeUser.isEmpty()
                                  ? host
                                  : QString("%1@%2").arg(remoteRuntimeUser, host);
      if (host.isEmpty()) {
        setProcessAreaEnabled(false);
        scheduleAsyncRemotePortProbe();
        return;
      }

      if (!g_sshpassCheckDone) {
        QProcess chk;
        chk.start("/bin/sh", {"-c", "command -v sshpass"});
        chk.waitForFinished(1000);
        g_sshpassOk = (chk.exitCode() == 0);
        g_sshpassCheckDone = true;
      }

      QString program = "ssh";
      QStringList args;
      if (!remoteRuntimePass.isEmpty() && g_sshpassOk) {
        program = "sshpass";
        args << "-p" << remoteRuntimePass << "ssh";
      }
      if (!remoteRuntimeBindAddress.isEmpty())
        args << "-o" << QString("BindAddress=%1").arg(remoteRuntimeBindAddress);
      args << "-o" << "StrictHostKeyChecking=accept-new"
           << "-o" << "ConnectTimeout=3"
           << sshTarget
           << "ps -eo pid=,pcpu=,pmem=,rss=,comm= --sort=-pcpu | awk '$5 ~ /(Carla|UnrealEditor|CarlaUE|CarlaUnreal)/ { print }' | head -20";

      QProcess remotePs;
      remotePs.start(program, args);
      if (!remotePs.waitForFinished(3500)) {
        remotePs.terminate();
        if (!remotePs.waitForFinished(500)) {
          remotePs.kill();
          remotePs.waitForFinished(500);
        }
      }
      const QString remoteOut = QString::fromLocal8Bit(remotePs.readAllStandardOutput());
      const QStringList lines = remoteOut.split('\n', Qt::SkipEmptyParts);

      // Keep cards and network monitor alive even when remote ps is temporarily empty.
      setProcessAreaEnabled(true);
      carla_process_table->setRowCount(static_cast<int>(lines.size()) + 1);
      carla_process_table->verticalHeader()->setDefaultSectionSize(30);

      int row = 0;
      // ── self row (grey, pinned at top) ────────────────────────────────
      {
        auto *hi = new QTableWidgetItem("\u25CF");
        hi->setTextAlignment(Qt::AlignCenter);
        hi->setForeground(QColor("#9E9E9E"));
        hi->setToolTip("carla-studio (this process)");
        carla_process_table->setItem(row, 0, hi);
        auto *pi = new QTableWidgetItem(QString::number(selfPidEarly));
        pi->setTextAlignment(Qt::AlignCenter);
        carla_process_table->setItem(row, 1, pi);
        auto *ni = new QTableWidgetItem("CARLA Studio");
        ni->setForeground(QColor("#9E9E9E"));
        ni->setToolTip("carla-studio — monitoring itself");
        carla_process_table->setItem(row, 2, ni);
        carla_process_table->setItem(row, 3, new QTableWidgetItem(
          selfCpuPctEarly > 0 ? QString("%1%").arg(selfCpuPctEarly, 0, 'f', 1)
                              : QString("measuring\u2026")));
        carla_process_table->setItem(row, 4, new QTableWidgetItem(
          selfMemRssKib > 0 ? QString("%1 MiB").arg(selfMemRssKib / 1024)
                            : QString("—")));
        carla_process_table->setItem(row, 5, new QTableWidgetItem("local"));
        carla_process_table->setItem(row, 6, new QTableWidgetItem(QStringLiteral("\u2014")));
        for (int c = 0; c < 6; ++c) {
          if (auto *it = carla_process_table->item(row, c))
            it->setForeground(QColor("#9E9E9E"));
        }
        ++row;
      }
      for (const QString &line : lines) {
        const QStringList parts = line.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 5) continue;

        const QString pid = parts[0];
        const QString cpu = parts[1];
        const QString mem = parts[2];
        const QString rss = parts[3];
        const QString proc = parts[4];

        auto *hostItem = new QTableWidgetItem("R");
        hostItem->setTextAlignment(Qt::AlignCenter);
        hostItem->setForeground(QColor("#00BCD4"));
        carla_process_table->setItem(row, 0, hostItem);
        auto *pidItem = new QTableWidgetItem(pid);
        pidItem->setTextAlignment(Qt::AlignCenter);
        carla_process_table->setItem(row, 1, pidItem);
        carla_process_table->setItem(row, 2, new QTableWidgetItem(proc));
        carla_process_table->setItem(row, 3, new QTableWidgetItem(QString("%1%").arg(cpu)));
        carla_process_table->setItem(row, 4, new QTableWidgetItem(QString("%1% (%2 MiB)")
          .arg(mem)
          .arg(QString::number(rss.toDouble() / 1024.0, 'f', 0))));
        carla_process_table->setItem(row, 5, new QTableWidgetItem("remote"));
        carla_process_table->setItem(row, 6, new QTableWidgetItem(QStringLiteral("\u2014")));
        ++row;
      }
      carla_process_table->setRowCount(row);

      // ── Aggregate remote stat cards from SSH ps output ──────────────────
      {
        double remTotalCpu = 0.0, remTotalMem = 0.0;
        qint64 remTotalRss = 0;
        for (const QString &line2 : lines) {
          const QStringList p = line2.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
          if (p.size() < 5) continue;
          remTotalCpu += p[1].toDouble();
          remTotalMem += p[2].toDouble();
          remTotalRss += p[3].toLongLong();
        }
        const double remTotalRssMiB = static_cast<double>(remTotalRss) / 1024.0;
        const double cpuAgg = std::max(0.0, std::min(100.0, remTotalCpu / 100.0 * (100.0 / QThread::idealThreadCount())));

        totalCpuBar->setValue(static_cast<int>(std::round(cpuAgg)));
        cpuValueLabel->setText(QString("%1%").arg(remTotalCpu, 0, 'f', 1));
        cpuSubLabel->setText(QString("≈ %1 cores").arg(remTotalCpu / 100.0, 0, 'f', 1));
        cpuSparkline->addSample(remTotalCpu);

        totalMemBar->setValue(static_cast<int>(std::round(remTotalMem)));
        const QString remRssStr = remTotalRssMiB < 1024.0
          ? QString("%1 MB").arg(remTotalRssMiB, 0, 'f', 0)
          : QString("%1 GB").arg(remTotalRssMiB / 1024.0, 0, 'f', 2);
        memValueLabel->setText(remRssStr);
        memSubLabel->setText(QString("%1% proc rss").arg(remTotalMem, 0, 'f', 1));
        memSparkline->addSample(remTotalMem);

        // Remote GPU via nvidia-smi (rate-limited to reduce process churn).
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        if (remoteGpuLastProbeMs <= 0 || (nowMs - remoteGpuLastProbeMs) >= 5000) {
          QString gpuProgram = program;
          QStringList gpuArgs = args;
          gpuArgs.removeLast();  // remove the ps command
          gpuArgs << "nvidia-smi --query-gpu=utilization.gpu,memory.used,memory.total --format=csv,noheader,nounits 2>/dev/null | head -1";
          QProcess gpuProc;
          gpuProc.start(gpuProgram, gpuArgs);
          if (gpuProc.waitForFinished(1500)) {
            const QString gpuOut = QString::fromLocal8Bit(gpuProc.readAllStandardOutput()).trimmed();
            const QStringList gp = gpuOut.split(',');
            if (gp.size() >= 3) {
              remoteGpuLastUtil = gp[0].trimmed().toDouble();
              remoteGpuLastMemUsedMiB = qint64(gp[1].trimmed().toDouble());
              remoteGpuLastMemTotalMiB = qint64(gp[2].trimmed().toDouble());
            }
          } else {
            gpuProc.kill();
            gpuProc.waitForFinished(500);
          }
          remoteGpuLastProbeMs = nowMs;
        }
        if (remoteGpuLastUtil >= 0.0 && remoteGpuLastMemTotalMiB > 0) {
          totalGpuBar->setValue(static_cast<int>(std::round(remoteGpuLastUtil)));
          gpuValueLabel->setText(QString("%1%").arg(remoteGpuLastUtil, 0, 'f', 1));
          gpuSubLabel->setText(QString("%1 / %2 MiB")
            .arg(remoteGpuLastMemUsedMiB).arg(remoteGpuLastMemTotalMiB));
          gpuSparkline->addSample(remoteGpuLastUtil);
          totalGpuBar->setToolTip(QString("Remote GPU: %1% util, %2/%3 MiB VRAM")
            .arg(remoteGpuLastUtil, 0, 'f', 1)
            .arg(remoteGpuLastMemUsedMiB)
            .arg(remoteGpuLastMemTotalMiB));
        } else {
          gpuValueLabel->setText(QStringLiteral("n/a"));
          gpuSubLabel->setText(QStringLiteral("remote nvidia-smi timeout"));
        }
      }

      // ── Network card ────────────────────────────────────────────────────
      {
        const QString remHostNet = selectedRemoteHost();
        auto applyPreviewBandwidthFallback = [&](const QString &reason) {
          const qint64 now = QDateTime::currentMSecsSinceEpoch();
          double totalMbps = 0.0;
          int streamCount = 0;
          for (auto it = netPreviewMbpsByName.constBegin(); it != netPreviewMbpsByName.constEnd(); ++it) {
            if (it.value() > 0.0) {
              totalMbps += it.value();
              ++streamCount;
            }
          }
          const double rxMBs = totalMbps / 8.0;
          const qint64 dtMs = (netPreviewLastMs > 0 && now > netPreviewLastMs)
            ? (now - netPreviewLastMs)
            : 0;
          if (dtMs > 0) {
            netTotalRxBytes += qint64(rxMBs * 1e6 * (double(dtMs) / 1000.0));
          }
          netPreviewLastMs = now;

          auto fmtMBs = [](double v) -> QString {
            if (v < 0.001) return QStringLiteral("0 MB/s");
            if (v < 1.0)   return QString("%1 KB/s").arg(v * 1000.0, 0, 'f', 0);
            return QString("%1 MB/s").arg(v, 0, 'f', 2);
          };
          auto fmtTotal = [](qint64 b) -> QString {
            if (b < 1024LL*1024*100)
              return QString("%1 MB").arg(b / (1024*1024));
            return QString("%1 GB").arg(static_cast<double>(b) / 1024.0 / 1024.0 / 1024.0, 0, 'f', 2);
          };

          const double rxPct = std::min(100.0, totalMbps / 10.0); // 1000 Mbps ref
          netTitleLabel->setText(streamCount > 0
            ? QString("NET (preview x%1)").arg(streamCount)
            : QStringLiteral("NET (preview)"));
          netRxBar->setValue(int(rxPct));
          netTxBar->setValue(0);
          netRxValueLabel->setText(fmtMBs(rxMBs));
          netTxValueLabel->setText(QStringLiteral("0 MB/s"));
          netSparkline->addSample(rxPct);
          cardBarColor(netRxBar, rxPct, "#00BCD4");
          cardBarColor(netTxBar, 0.0, "#26C6DA");
          netTotalLabel->setText(
            QString("↓%1  ↑%2")
              .arg(fmtTotal(netTotalRxBytes)).arg(fmtTotal(netTotalTxBytes)));
          const QString tip = QString("Preview stream fallback (%1): ↓RX=%2  ↑TX=0 MB/s")
            .arg(reason, fmtMBs(rxMBs));
          netRxBar->setToolTip(tip);
          netTxBar->setToolTip(tip);
        };
        if (netIface.isEmpty() || netIfaceForHost != remHostNet) {
          netRxPrev = -1;
          netTxPrev = -1;
          netTimePrev = -1;
          netIface = QString();
          if (!remHostNet.isEmpty()) {
            QString ifaceProgram = program;
            QStringList ifaceArgs = args;
            ifaceArgs.removeLast();
            ifaceArgs << QString(
              "ip route get %1 2>/dev/null | awk '{for(i=1;i<=NF;i++) if($i==\"dev\"){print $(i+1); exit}}'; "
              "ip route show default 2>/dev/null | awk 'NR==1 {for(i=1;i<=NF;i++) if($i==\"dev\"){print $(i+1); exit}}'")
              .arg(remHostNet);
            QProcess ifaceProc;
            ifaceProc.start(ifaceProgram, ifaceArgs);
            if (ifaceProc.waitForFinished(1500)) {
              const QStringList ifaceLines = QString::fromLocal8Bit(ifaceProc.readAllStandardOutput())
                                               .split('\n', Qt::SkipEmptyParts);
              for (const QString &ln : ifaceLines) {
                const QString cand = ln.trimmed();
                if (!cand.isEmpty()) {
                  netIface = cand;
                  break;
                }
              }
            }
          }
          netIfaceForHost = remHostNet;
        }
        if (!netIface.isEmpty()) {
          qint64 linkMbps = 1000;
          {
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            qint64 netRx = -1;
            qint64 netTx = -1;
            QString netProgram = program;
            QStringList netArgs = args;
            netArgs.removeLast();
            netArgs << QString(
              "IFACE=%1; "
              "awk -F'[: ]+' -v I=\"$IFACE\" '$1==I {print $2\" \"$10; exit}' /proc/net/dev 2>/dev/null; "
              "cat /sys/class/net/$IFACE/speed 2>/dev/null || echo 1000")
              .arg(netIface);
            QProcess netProc;
            netProc.start(netProgram, netArgs);
            if (netProc.waitForFinished(1500)) {
              const QStringList outLines = QString::fromLocal8Bit(netProc.readAllStandardOutput())
                                             .split('\n', Qt::SkipEmptyParts);
              if (!outLines.isEmpty()) {
                const QStringList bt = outLines[0].trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
                if (bt.size() >= 2) {
                  netRx = bt[0].toLongLong();
                  netTx = bt[1].toLongLong();
                }
              }
              if (outLines.size() >= 2) {
                const qint64 s = outLines[1].trimmed().toLongLong();
                if (s > 0) linkMbps = s;
              }
            }
            netTitleLabel->setText(
              linkMbps >= 1000
                ? QString("NET (%1 GbE)").arg(linkMbps / 1000)
                : QString("NET (%1M)").arg(linkMbps));
            netLinkLabel->setText(QString("%1 \u00b7 %2 Mbps").arg(netIface).arg(linkMbps));
            if (netRx < 0 || netTx < 0) {
              applyPreviewBandwidthFallback(QStringLiteral("remote net probe failed"));
              return;
            }
            if (netRxPrev >= 0 && netTimePrev > 0 && now > netTimePrev) {
              const double dt    = static_cast<double>(now - netTimePrev) / 1000.0;
              const double rxMBs = std::max(0.0, static_cast<double>(netRx - netRxPrev) / dt / 1e6);
              const double txMBs = std::max(0.0, static_cast<double>(netTx - netTxPrev) / dt / 1e6);
              double previewMbps = 0.0;
              for (auto it = netPreviewMbpsByName.constBegin(); it != netPreviewMbpsByName.constEnd(); ++it) {
                previewMbps += std::max(0.0, it.value());
              }
              if ((rxMBs + txMBs) < 0.01 && previewMbps > 0.5) {
                applyPreviewBandwidthFallback(QStringLiteral("remote iface idle, using preview Mbps"));
                netRxPrev = netRx;  netTxPrev = netTx;  netTimePrev = now;
                return;
              }
              const double totMBs = rxMBs + txMBs;
              const double linkMBs = static_cast<double>(linkMbps) / 8.0;
              const double rxPct  = std::min(100.0, rxMBs  / linkMBs * 100.0);
              const double txPct  = std::min(100.0, txMBs  / linkMBs * 100.0);
              const double totPct = std::min(100.0, totMBs / linkMBs * 100.0);
              auto fmtMBs = [](double v) -> QString {
                if (v < 0.001) return QStringLiteral("0 MB/s");
                if (v < 1.0)   return QString("%1 KB/s").arg(v * 1000.0, 0, 'f', 0);
                return QString("%1 MB/s").arg(v, 0, 'f', 2);
              };
              netRxBar->setValue(int(rxPct));  netTxBar->setValue(int(txPct));
              netRxValueLabel->setText(fmtMBs(rxMBs));
              netTxValueLabel->setText(fmtMBs(txMBs));
              netSparkline->addSample(totPct);
              cardBarColor(netRxBar, rxPct, "#00BCD4");
              cardBarColor(netTxBar, txPct, "#26C6DA");
              netTotalRxBytes += (netRx - netRxPrev);
              netTotalTxBytes += (netTx - netTxPrev);
              auto fmtTotal = [](qint64 b) -> QString {
                if (b < 1024LL*1024*100)
                  return QString("%1 MB").arg(b / (1024*1024));
                return QString("%1 GB").arg(static_cast<double>(b) / 1024.0 / 1024.0 / 1024.0, 0, 'f', 2);
              };
              netTotalLabel->setText(
                QString("\u2193%1  \u2191%2")
                  .arg(fmtTotal(netTotalRxBytes)).arg(fmtTotal(netTotalTxBytes)));
              const QString tip = QString(
                "Link to %1 (%2): \u2193RX=%3  \u2191TX=%4 \u2014 %5% of %6 Mbps")
                .arg(remHostNet).arg(netIface)
                .arg(fmtMBs(rxMBs)).arg(fmtMBs(txMBs))
                .arg(totPct, 0, 'f', 1).arg(linkMbps);
              netRxBar->setToolTip(tip);  netTxBar->setToolTip(tip);
            } else if (netRxPrev < 0) {
              netRxValueLabel->setText(QStringLiteral("measuring\u2026"));
              netTxValueLabel->setText(netIface);
            }
            netRxPrev = netRx;  netTxPrev = netTx;  netTimePrev = now;
          }
        } else {
          applyPreviewBandwidthFallback(QStringLiteral("no remote iface"));
        }
      }

      scheduleAsyncRemotePortProbe();
      return;
    }

    QStringList trackedPidStrings;
    for (qint64 pid : trackedCarlaPids) {
      if (pid > 0) {
        trackedPidStrings << QString::number(pid);
      }
    }
    trackedPidStrings.removeDuplicates();

    if (trackedPidStrings.isEmpty()) {
      setProcessAreaEnabled(false);
      refreshRememberedPidList();

      if (runtimeIsRemote()) {
        // Non-blocking: fire async SSH probe; result arrives via signal.
        // While waiting, show the last known state so the UI never freezes.
        if (g_cachedPortResult > 0 && !launchRequestedOrRunning) {
          if (portSpin && portSpin->value() != g_cachedPortResult)
            portSpin->setValue(g_cachedPortResult);
          setSimulationStatus(QString("Running (detected existing CARLA on port %1)")
                              .arg(g_cachedPortResult));
        } else if (!launchRequestedOrRunning && g_cachedPortResult <= 0) {
          setSimulationStatus("Idle");
        }
        scheduleAsyncRemotePortProbe();
      } else {
        // Local mode: quick synchronous nc probe is cheap
        const int detectedPort = scanCarlaPort();
        if (detectedPort > 0) {
          if (portSpin && portSpin->value() != detectedPort)
            portSpin->setValue(detectedPort);
          setSimulationStatus(QString("Running (detected existing CARLA on port %1)")
                              .arg(detectedPort));
        } else if (!launchRequestedOrRunning) {
          setSimulationStatus("Idle");
        }
      }

      return;
    }
    setProcessAreaEnabled(true);


    QMap<qint64, double> gpuByPid;
    QMap<qint64, double> gpuMemPctByPid;
    QMap<qint64, qint64> gpuMemMiBByPid;

#if !defined(Q_OS_MACOS) && !defined(__APPLE__)
    {
      QProcess smProbe;
      smProbe.start("/bin/bash", QStringList() << "-lc"
        << "nvidia-smi pmon -c 2 -s um 2>/dev/null "
           "| awk 'NR>2 && $2 ~ /^[0-9]+$/ { "
           "  if ($4 != \"-\" && $4 != \"N/A\") { sm[$2] += $4 + 0; c[$2] += 1; } "
           "} END { for (pid in sm) if (c[pid] > 0) printf \"%s %.1f\\n\", pid, sm[pid] / c[pid]; }'");
      smProbe.waitForFinished(2500);
      const QStringList smLines =
        QString::fromLocal8Bit(smProbe.readAllStandardOutput())
          .split('\n', Qt::SkipEmptyParts);
      for (const QString &line : smLines) {
        const QStringList parts = line.trimmed().split(
          QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 2) continue;
        bool pidOk = false, smOk = false;
        const qint64 pid = parts[0].toLongLong(&pidOk);
        const double sm = parts[1].toDouble(&smOk);
        if (pidOk && smOk) {
          gpuByPid[pid] = std::max(0.0, std::min(100.0, sm));
        }
      }

      qint64 totalVramMiB = 0;
      QProcess totalProbe;
      totalProbe.start("/bin/bash", QStringList() << "-lc"
        << "nvidia-smi --query-gpu=memory.total --format=csv,noheader,nounits 2>/dev/null | head -1");
      totalProbe.waitForFinished(1500);
      totalVramMiB = QString::fromLocal8Bit(totalProbe.readAllStandardOutput())
                       .trimmed().toLongLong();

      QProcess appsProbe;
      appsProbe.start("/bin/bash", QStringList() << "-lc"
        << "nvidia-smi --query-compute-apps=pid,used_memory --format=csv,noheader,nounits 2>/dev/null");
      appsProbe.waitForFinished(1500);
      const QStringList appLines =
        QString::fromLocal8Bit(appsProbe.readAllStandardOutput())
          .split('\n', Qt::SkipEmptyParts);
      for (const QString &line : appLines) {
        const QStringList parts = line.split(',');
        if (parts.size() < 2) continue;
        bool pidOk = false, memOk = false;
        const qint64 pid = parts[0].trimmed().toLongLong(&pidOk);
        const qint64 memMiB = parts[1].trimmed().toLongLong(&memOk);
        if (pidOk && memOk) {
          gpuMemMiBByPid[pid] = memMiB;
          if (totalVramMiB > 0) {
            const double pct = 100.0 * static_cast<double>(memMiB) / static_cast<double>(totalVramMiB);
            gpuMemPctByPid[pid] = std::max(0.0, std::min(100.0, pct));
          }
        }
      }
    }
#endif

    // Every process, read natively on macOS, Linux and Windows; the table shows the tracked ones,
    // busiest first, and each one's tree when it is expanded. One line per row: pid cpu mem rss name.
    static carla_studio_stats::ProcessTable processTable;
    static carla_studio_stats::ProcessNetSampler processNet;
    const QList<carla_studio_stats::PsRow> allProcs = processTable.sample();
    const QHash<qint64, carla_studio_stats::NetPair> netMbpsByPid = processNet.sampleMbps();
    QList<carla_studio_stats::PsRow> watchedProcs;
    for (const auto &r : allProcs)
      if (trackedPidStrings.contains(QString::number(r.pid))) watchedProcs.append(r);
    std::sort(watchedProcs.begin(), watchedProcs.end(),
              [](const auto &a, const auto &b) { return a.cpuPct > b.cpuPct; });
    QStringList lines;
    for (const auto &r : watchedProcs)
      lines << QString("%1 %2 %3 %4 %5").arg(r.pid).arg(r.cpuPct, 0, 'f', 1).arg(r.memPct, 0, 'f', 1)
                                        .arg(r.rssKib).arg(r.name);

    if (lines.isEmpty()) {
      refreshRememberedPidList();
      // Don't early-return — still render the self-row.
    }

    qint64 systemRamMiB = carla_studio_proc::system_total_ram_mib();

    auto fmtMiB = [](double mib) -> QString {
      if (mib < 1.0)     return QString("%1 MB").arg(mib, 0, 'f', 1);
      if (mib < 1024.0)  return QString("%1 MB").arg(mib, 0, 'f', 0);
      return QString("%1 GB").arg(mib / 1024.0, 0, 'f', 2);
    };

    auto makeMetricBar = [](double pct, const QString &bottomLine, bool available) {
      QProgressBar *bar = new QProgressBar();
      bar->setRange(0, 100);
      bar->setTextVisible(true);
      bar->setAlignment(Qt::AlignCenter);
      bar->setMinimumHeight(36);
      if (!available) {
        bar->setValue(0);
        bar->setFormat("n/a");
        bar->setStyleSheet("QProgressBar::chunk { background-color: #9E9E9E; }");
        return bar;
      }
      const double clamped = std::max(0.0, std::min(100.0, pct));
      bar->setValue(static_cast<int>(std::round(clamped)));
      bar->setFormat(QString("%1%\n%2").arg(pct, 0, 'f', 1).arg(bottomLine));
      return bar;
    };

    double totalCpu = 0.0;
    double totalMem = 0.0;
    double totalMemMiB = 0.0;
    double totalGpu = 0.0;
    double totalGpuMiB = 0.0;
    int gpuRows = 0;

    // ── carla-studio self-monitoring row (local branch) ──────────────────
    // From the same native process list as every other row (macOS, Linux, Windows); the /proc/self
    // reading above exists only on Linux, which left this row at "measuring" and "n/a" elsewhere.
    double selfCpuPct = selfCpuPctEarly;
    qint64 selfRssKib = selfMemRssKib;
    double selfMemPctNative = -1;
    for (const auto &r : allProcs) {
      if (r.pid != selfPidEarly) continue;
      selfCpuPct = r.cpuPct;
      selfRssKib = r.rssKib;
      selfMemPctNative = r.memPct;
      break;
    }
    // GPU usage of carla-studio itself (from local pmon).
    const bool selfHasGpu   = gpuByPid.contains(selfPidEarly) || gpuMemPctByPid.contains(selfPidEarly);
    const double selfGpuPct = gpuByPid.contains(selfPidEarly) ? gpuByPid.value(selfPidEarly)
                            : gpuMemPctByPid.contains(selfPidEarly) ? gpuMemPctByPid.value(selfPidEarly)
                            : 0.0;
    const qint64 selfGpuMib = gpuMemMiBByPid.value(selfPidEarly, 0);
    const double selfMemPct = selfMemPctNative >= 0 ? selfMemPctNative : systemRamMiB > 0
                              ? (static_cast<double>(selfRssKib) / 1024.0) / static_cast<double>(systemRamMiB) * 100.0
                              : 0.0;

    // Contribute self to aggregate totals that feed CPU(L)/MEM(L)/GPU(L) cards.
    totalCpu    += selfCpuPct;
    totalMem    += selfMemPct;
    totalMemMiB += static_cast<double>(selfRssKib) / 1024.0;
    if (selfHasGpu) {
      totalGpu    += selfGpuPct;
      totalGpuMiB += double(selfGpuMib);
      gpuRows     += 1;
    }

    // NET per process, the + / − toggle of a process that started others, and its open tree.
    auto netCellFor = [&](qint64 pid) {
      auto *cell = new QTableWidgetItem();
      cell->setTextAlignment(Qt::AlignCenter);
#ifdef Q_OS_MACOS
      // Received and sent apart: loopback traffic shows on both ends (CARLA sends what Studio gets).
      const carla_studio_stats::NetPair r = netMbpsByPid.value(pid);
      // In bytes per second with the unit that fits (KB/s, MB/s, GB/s; all four characters wide).
      // Centred as a block: both numbers padded to one width with figure spaces (a digit wide), so
      // the arrows and units line up above each other whatever the values.
      auto rate = [](double mbps) -> QPair<QString, QString> {
        const double bytesPerSec = mbps * 1e6 / 8.0;
        double v = bytesPerSec / 1e3;
        QString unit = QStringLiteral("KB/s");
        if (bytesPerSec >= 1e9) { v = bytesPerSec / 1e9; unit = QStringLiteral("GB/s"); }
        else if (bytesPerSec >= 1e6) { v = bytesPerSec / 1e6; unit = QStringLiteral("MB/s"); }
        return {QString::number(v, 'f', v < 10.0 ? 2 : 1), unit};
      };
      auto [in, inUnit] = rate(r.in);
      auto [out, outUnit] = rate(r.out);
      const qsizetype width = std::max(in.size(), out.size());
      in = in.rightJustified(width, QChar(0x2007));
      out = out.rightJustified(width, QChar(0x2007));
      cell->setText(QString("\u2193 %1 %2\n\u2191 %3 %4").arg(in, inUnit, out, outUnit));   // one direction per line
      cell->setTextAlignment(Qt::AlignCenter);
      cell->setToolTip(QStringLiteral("Received \u2193 and sent \u2191 per second"));
#else
      Q_UNUSED(pid);
      cell->setText(QStringLiteral("n/a"));
      cell->setForeground(QColor("#9E9E9E"));
      cell->setToolTip(QStringLiteral("Network traffic per process needs administrator rights on this platform"));
#endif
      return cell;
    };
    auto setTreeToggle = [&](int r, qint64 pid) {
      const bool open = expandedProcPids.contains(pid);
      auto *toggle = new QTableWidgetItem(open ? QStringLiteral("−") : QStringLiteral("+"));
      toggle->setTextAlignment(Qt::AlignCenter);
      toggle->setData(Qt::UserRole, pid);
      toggle->setToolTip(open ? QStringLiteral("Hide its processes and threads")
                              : QStringLiteral("Show the processes it started and its threads"));
      QFont bold = toggle->font();
      bold.setBold(true);
      toggle->setFont(bold);
      carla_process_table->setItem(r, 0, toggle);
    };
    auto appendTreeRows = [&](int &r, qint64 pid) {
      if (!expandedProcPids.contains(pid)) return;
      for (const auto &[child, depth] : carla_studio_stats::processTreeBelow(pid, allProcs)) {
        if (carla_process_table->rowCount() <= r) carla_process_table->setRowCount(r + 1);
        carla_process_table->setItem(r, 0, new QTableWidgetItem());
        auto *pidCell = new QTableWidgetItem(QString::number(child.pid));
        pidCell->setTextAlignment(Qt::AlignCenter);
        pidCell->setForeground(QColor("#9E9E9E"));
        carla_process_table->setItem(r, 1, pidCell);
        auto *nameCell = new QTableWidgetItem(QString(2 * (depth - 1), QLatin1Char(' ')) + "└ " + child.name);
        nameCell->setToolTip(child.name);
        nameCell->setForeground(QColor("#9E9E9E"));
        carla_process_table->setItem(r, 2, nameCell);
        carla_process_table->setCellWidget(r, 3, makeMetricBar(std::min(100.0, child.cpuPct),
            QString("%1 cores").arg(child.cpuPct / 100.0, 0, 'f', 2), true));
        carla_process_table->setCellWidget(r, 4, makeMetricBar(child.memPct,
            fmtMiB(double(child.rssKib) / 1024.0), true));
        carla_process_table->setCellWidget(r, 5, makeMetricBar(0.0, "", false));
        carla_process_table->setItem(r, 6, netCellFor(child.pid));
        ++r;
      }
      // Then its threads, busiest first; a long tail folds into one line.
      static carla_studio_stats::ThreadTable threadTable;
      const QList<carla_studio_stats::ThreadRow> threads = threadTable.sample(pid);
      constexpr int kShownThreads = 20;
      const int shown = std::min(kShownThreads, int(threads.size()));
      auto newRow = [&]() {
        if (carla_process_table->rowCount() <= r) carla_process_table->setRowCount(r + 1);
        for (int c = 0; c <= 6; ++c) carla_process_table->setItem(r, c, new QTableWidgetItem());
      };
      for (int i = 0; i < shown; ++i) {
        const carla_studio_stats::ThreadRow &t = threads[i];
        newRow();
        auto *tidCell = carla_process_table->item(r, 1);
        tidCell->setText(QString::number(t.tid));
        tidCell->setTextAlignment(Qt::AlignCenter);
        tidCell->setForeground(QColor("#9E9E9E"));
        auto *nameCell = carla_process_table->item(r, 2);
        nameCell->setText(QStringLiteral("↳ ") + (t.name.isEmpty() ? QStringLiteral("thread") : t.name));
        nameCell->setToolTip(QString("Thread %1 of process %2").arg(t.tid).arg(pid));
        nameCell->setForeground(QColor("#9E9E9E"));
        carla_process_table->setCellWidget(r, 3, makeMetricBar(std::min(100.0, t.cpuPct),
            QString("%1 cores").arg(t.cpuPct / 100.0, 0, 'f', 2), true));
        ++r;
      }
      if (threads.size() > kShownThreads) {
        newRow();
        auto *tail = carla_process_table->item(r, 2);
        tail->setText(QString("… %1 more threads").arg(threads.size() - kShownThreads));
        tail->setForeground(QColor("#9E9E9E"));
        ++r;
      }
    };

    // Reserve one extra row at the top for the self-entry.
    carla_process_table->setRowCount(static_cast<int>(lines.size()) + 1);
    carla_process_table->verticalHeader()->setDefaultSectionSize(42);
    int row = 0;
    {
      // ── self row (grey, always row 0) ───────────────────────────────────
      auto *selfHost = new QTableWidgetItem("\u25CF");
      selfHost->setTextAlignment(Qt::AlignCenter);
      selfHost->setForeground(QColor("#9E9E9E"));
      selfHost->setToolTip("carla-studio (this process)");
      carla_process_table->setItem(row, 0, selfHost);

      auto *selfPidItem = new QTableWidgetItem(QString::number(selfPidEarly));
      selfPidItem->setTextAlignment(Qt::AlignCenter);
      carla_process_table->setItem(row, 1, selfPidItem);

      auto *selfName = new QTableWidgetItem("CARLA Studio");
      selfName->setForeground(QColor("#9E9E9E"));
      selfName->setToolTip("carla-studio — monitoring itself");
      carla_process_table->setItem(row, 2, selfName);

      carla_process_table->setCellWidget(row, 3,
        makeMetricBar(selfCpuPct,
                      selfCpuPct > 0 ? QString("%1 cores").arg(selfCpuPct / 100.0, 0, 'f', 2)
                                     : QString("measuring\u2026"),
                      true));
      carla_process_table->setCellWidget(row, 4,
        makeMetricBar(selfMemPct,
                      selfRssKib > 0 ? fmtMiB(static_cast<double>(selfRssKib) / 1024.0) : QString(""),
                      selfRssKib > 0));
      carla_process_table->setCellWidget(row, 5,
        makeMetricBar(selfGpuPct,
                      selfGpuMib > 0 ? QString("%1 MiB").arg(selfGpuMib) : "",
                      selfHasGpu));
      carla_process_table->setItem(row, 6, netCellFor(selfPidEarly));
      setTreeToggle(row, selfPidEarly);
      row += 1;
      appendTreeRows(row, selfPidEarly);
    }
    for (const QString &line : lines) {
      const QStringList parts = line.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
      if (parts.size() < 5) {
        continue;
      }
      bool pidOk = false;
      bool cpuOk = false;
      bool memOk = false;
      bool rssOk = false;
      const qint64 pid     = parts[0].toLongLong(&pidOk);
      const double cpu     = parts[1].toDouble(&cpuOk);
      const double mem     = parts[2].toDouble(&memOk);
      const qint64 rssKib  = parts[3].toLongLong(&rssOk);
      const QString processName = parts.mid(4).join(QLatin1Char(' '));
      const double rssMiB  = static_cast<double>(rssKib) / 1024.0;

      static const std::array<std::pair<const char *, const char *>, 13> kPrettyProcs = {{
        {"CarlaUE4-Linux",   "Simulator (UE4)"},
        {"CarlaUE5-Linux",   "Simulator (UE5)"},
        {"CarlaUnreal",      "Simulator (Unreal)"},
        {"UnrealEditor",     "Unreal Editor"},
        {"CarlaUE4.sh",      "Launcher (.sh)"},
        {"CarlaUE5.sh",      "Launcher (.sh)"},
        {"CarlaUnreal.sh",   "Launcher (.sh)"},
        {"manual_control",   "manual_control.py"},
        {"python3",          "Python driver"},
        {"python",           "Python driver"},
        {"ros2",             "ROS2 bridge"},
        {"carla-studio",     "CARLA Studio"},
        {"bash",             "shell"},
      }};
      QString prettyName = processName;
      for (const auto &[needle, pretty] : kPrettyProcs) {
        if (processName.contains(QLatin1String(needle), Qt::CaseInsensitive)) {
          prettyName = QString::fromLatin1(pretty);
          break;
        }
      }

      auto *pidItem = new QTableWidgetItem(pidOk ? QString::number(pid) : "?");
      pidItem->setTextAlignment(Qt::AlignCenter);
      // Host indicator column (col 0)
      auto *hostItemL = new QTableWidgetItem("L");
      hostItemL->setTextAlignment(Qt::AlignCenter);
      hostItemL->setForeground(QColor("#FF9800"));
      carla_process_table->setItem(row, 0, hostItemL);
      carla_process_table->setItem(row, 1, pidItem);
      auto *nameItem = new QTableWidgetItem(prettyName);
      nameItem->setToolTip(processName);
      carla_process_table->setItem(row, 2, nameItem);

      carla_process_table->setCellWidget(row, 3,
        makeMetricBar(cpuOk ? cpu : 0.0,
                      cpuOk ? QString("%1 cores").arg(cpu / 100.0, 0, 'f', 2)
                            : QStringLiteral(""),
                      cpuOk));
      carla_process_table->setCellWidget(row, 4,
        makeMetricBar(memOk ? mem : 0.0,
                      (memOk && rssOk) ? fmtMiB(rssMiB) : QStringLiteral(""),
                      memOk));

      const bool hasSm   = pidOk && gpuByPid.contains(pid);
      const bool hasVram = pidOk && gpuMemPctByPid.contains(pid);
      const bool hasGpu  = hasSm || hasVram;
      const double gpuPct = hasSm ? gpuByPid.value(pid)
                          : hasVram ? gpuMemPctByPid.value(pid)
                          : 0.0;
      const qint64 gpuMib = pidOk ? gpuMemMiBByPid.value(pid, 0) : 0;
      if (hasGpu) {
        carla_process_table->setCellWidget(row, 5,
          makeMetricBar(gpuPct,
                        gpuMib > 0 ? QString("%1 MiB").arg(gpuMib) : QStringLiteral(""),
                        true));
      } else {
        carla_process_table->setCellWidget(row, 5, makeMetricBar(0.0, "", false));
      }

      if (cpuOk)           totalCpu    += cpu;
      if (memOk)           totalMem    += mem;
      if (memOk && rssOk)  totalMemMiB += rssMiB;
      if (hasGpu) {
        totalGpu    += gpuPct;
        totalGpuMiB += double(gpuMib);
        gpuRows     += 1;
      }
      if (pidOk) {
        carla_process_table->setItem(row, 6, netCellFor(pid));
        setTreeToggle(row, pid);
      }
      row += 1;
      if (pidOk) appendTreeRows(row, pid);
    }

    carla_process_table->setRowCount(row);

    const double cpuAggregate = std::max(0.0, std::min(100.0, totalCpu));
    const double memAggregate = std::max(0.0, std::min(100.0, totalMem));

    // ── Threshold-aware bar color (shared for all three cards) ────────────
    // ── CPU card ────────────────────────────────────────────────────────────────
    totalCpuBar->setValue(static_cast<int>(std::round(cpuAggregate)));
    cpuValueLabel->setText(QString("%1%").arg(totalCpu, 0, 'f', 1));
    cpuSubLabel->setText(QString("≈ %1 cores active")
                           .arg(totalCpu / 100.0, 0, 'f', 2));
    cpuSparkline->addSample(totalCpu);
    cardBarColor(totalCpuBar, cpuAggregate, "#2196F3");
    totalCpuBar->setToolTip(
      QString("Aggregate CPU across CARLA processes: %1% (≈ %2 cores active)")
        .arg(totalCpu, 0, 'f', 1).arg(totalCpu / 100.0, 0, 'f', 2));

    // ── Memory card ───────────────────────────────────────────────────────
    totalMemBar->setValue(static_cast<int>(std::round(memAggregate)));
    const QString memBottom = systemRamMiB > 0
      ? QString("%1 / %2").arg(fmtMiB(totalMemMiB), fmtMiB(double(systemRamMiB)))
      : fmtMiB(totalMemMiB);
    memValueLabel->setText(fmtMiB(totalMemMiB));
    memSubLabel->setText(systemRamMiB > 0
      ? QString("%1% of system RAM").arg(totalMem, 0, 'f', 1)
      : QString("%1%").arg(totalMem, 0, 'f', 1));
    memSparkline->addSample(totalMem);
    cardBarColor(totalMemBar, memAggregate, "#4CAF50");
    totalMemBar->setToolTip(
      QString("Aggregate memory across CARLA processes: %1% (%2)")
        .arg(totalMem, 0, 'f', 1).arg(memBottom));

    // ── GPU card ──────────────────────────────────────────────────────────
    if (gpuRows > 0) {
      const double gpuAggregate = std::max(0.0, std::min(100.0, totalGpu));
      totalGpuBar->setValue(static_cast<int>(std::round(gpuAggregate)));
      gpuValueLabel->setText(QString("%1%").arg(totalGpu, 0, 'f', 1));
      gpuSubLabel->setText(totalGpuMiB > 0
        ? QString("%1 MiB VRAM").arg(qint64(totalGpuMiB))
        : QString("SM util"));
      gpuSparkline->addSample(totalGpu);
      cardBarColor(totalGpuBar, gpuAggregate, "#FF9800");
      totalGpuBar->setToolTip(
        QString("Aggregate GPU across CARLA processes: %1% (%2 MiB)")
          .arg(totalGpu, 0, 'f', 1).arg(qint64(totalGpuMiB)));
    } else {
      totalGpuBar->setValue(0);
      gpuValueLabel->setText("n/a");
      gpuSubLabel->setText("no GPU telemetry");
      totalGpuBar->setStyleSheet(
        "QProgressBar { border: none; border-radius: 2px;"
        "  background: rgba(128,128,128,28); }"
        "QProgressBar::chunk { background: #9E9E9E; }");
      totalGpuBar->setToolTip(
        "No GPU usage reported (nvidia-smi not available or no NVIDIA GPU).");
    }

    refreshRememberedPidList();
  };

  auto updateEndpoint = [&]() {
    endpointLabel->setText(QString("Endpoint: %1:%2").arg(targetHost->text().trimmed()).arg(portSpin->value()));
  };

  QTimer *inAppDriveTick = new QTimer(&window);
  inAppDriveTick->setInterval(50);
  QTimer *inAppCameraTick = new QTimer(&window);
  inAppCameraTick->setInterval(80);

  [[maybe_unused]] QDockWidget *viewDock = nullptr;
  QVBoxLayout *viewGridLayout = nullptr;
  QMap<QString, QGroupBox *> viewTiles;
  std::function<void(const QString &)> openDriverPreviewInGrid;

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  QMap<QString, carla::SharedPtr<cc::Sensor>> activeViewSensors;

  std::shared_ptr<cc::Client> inAppDriveClient;
  carla::SharedPtr<cc::Vehicle> in_app_drive_vehicle;
  // The previews' client and the car their tiles ride on: Assembly's Quick preview and calibration
  // targets use it when no driver runs.
  std::function<std::pair<std::shared_ptr<cc::Client>, carla::SharedPtr<cc::Actor>>()> previewEgoNow;
  bool inAppDriveSpawnedVehicle = false;

  enum class SelfDriveMode {
    Off              = 0,
    ACC              = 1,
    LaneKeep         = 2,
    AssistNormal     = 3,
    AssistAggressive = 4,
    AutonomousLoop   = 5,
  };
#ifdef CARLA_STUDIO_HAS_NAV_AGENTS
  using SelfDriveAgent = carla::agents::navigation::BehaviorAgent;
#else
  // Stand-in for a client library without navigation agents: never instantiated (engageSelfDrive
  // refuses and the SAE buttons are disabled), it only lets the drive tick below compile unchanged.
  struct SelfDriveAgent {
    bool Done() const { return true; }
    void SetDestination(const carla::geom::Location &) {}
    carla::rpc::VehicleControl RunStep() { return {}; }
  };
#endif
  std::unique_ptr<SelfDriveAgent> selfDriveAgent;
  SelfDriveMode selfDriveMode = SelfDriveMode::Off;
  // A freshly spawned or adopted ego is held at 0 km/h (full brake, hand brake) until the driver
  // touches the throttle, brake or steering, or a self-drive mode takes over.
  bool holdEgoAtStart = false;
  bool egoInReverse = false;   // keyboard: S / Down held at a standstill backs up

  auto pickForwardDestination = [&](const cg::Transform &from,
                                     float maxDist = 400.0f,
                                     float minDot  = 0.2f)
      -> std::optional<cg::Transform> {
    if (!inAppDriveClient) return std::nullopt;
    try {
      auto world = inAppDriveClient->GetWorld();
      auto map = world.GetMap();
      if (!map) return std::nullopt;
      const auto spawnPts = map->GetRecommendedSpawnPoints();
      if (spawnPts.empty()) return std::nullopt;
      const auto fwd = from.GetForwardVector();
      cg::Transform best;
      float bestScore = -1.0f;
      for (const auto &c : spawnPts) {
        const float dx = c.location.x - from.location.x;
        const float dy = c.location.y - from.location.y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < 60.0f || dist > maxDist) continue;
        const float dotForward = (dx * fwd.x + dy * fwd.y) / dist;
        if (dotForward < minDot) continue;

        const float score = dotForward * std::min(dist, 800.0f);
        if (score > bestScore) {
          bestScore = score;
          best = c;
        }
      }
      if (bestScore < 0.0f) return std::nullopt;
      return best;
    } catch (...) {
      return std::nullopt;
    }
  };

  auto engageSelfDrive = [&](SelfDriveMode mode) -> bool {
    if (mode == SelfDriveMode::Off) {
      selfDriveAgent.reset();
      selfDriveMode = SelfDriveMode::Off;
      return true;
    }
    if (!inAppDriveClient || !in_app_drive_vehicle) return false;
#ifndef CARLA_STUDIO_HAS_NAV_AGENTS
    fprintf(stderr, "[self-drive] this CARLA client library has no navigation agents "
                    "(needs ue5-dev or the 1.0 release)\n");
    return false;
#else
    try {
      using BA = carla::agents::navigation::BehaviorAgent;
      BA::Behavior behavior = BA::Behavior::Normal;
      if (mode == SelfDriveMode::AssistAggressive ||
          mode == SelfDriveMode::AutonomousLoop) {
        behavior = BA::Behavior::Aggressive;
      }
      auto agent = std::make_unique<BA>(in_app_drive_vehicle, behavior);
      const auto vt = in_app_drive_vehicle->GetTransform();

      const bool isAuto = (mode == SelfDriveMode::AutonomousLoop);
      const float destMaxDist = isAuto ? 20000.0f : 400.0f;
      const float destMinDot  = isAuto ? -0.3f    : 0.2f;
      if (auto dest = pickForwardDestination(vt, destMaxDist, destMinDot)) {
        agent->SetDestination(dest->location);
      }
      selfDriveAgent = std::move(agent);
      selfDriveMode = mode;
      return true;
    } catch (...) {
      selfDriveAgent.reset();
      selfDriveMode = SelfDriveMode::Off;
      return false;
    }
#endif
  };

  auto stopInAppDriver = [&]() {
    inAppDriverControlActive = false;
    driveKeys = {};
    inAppDriveTick->stop();
    inAppCameraTick->stop();
    selfDriveAgent.reset();
    selfDriveMode = SelfDriveMode::Off;
    try {
      if (inAppDriveSpawnedVehicle && in_app_drive_vehicle) {
        in_app_drive_vehicle->Destroy();
      }
    } catch (...) {
    }
    in_app_drive_vehicle = nullptr;
    inAppDriveClient.reset();
    inAppDriveSpawnedVehicle = false;

    for (auto it = activeViewSensors.begin(); it != activeViewSensors.end(); ++it) {
      try { if (it.value()) { it.value()->Stop(); it.value()->Destroy(); } } catch (...) {}
    }
    activeViewSensors.clear();
    for (auto *t : viewTiles) t->deleteLater();
    viewTiles.clear();
    if (viewDock) viewDock->hide();
    { QSignalBlocker b(fpvBtn); fpvBtn->setChecked(false); }
    { QSignalBlocker b(tpvBtn); tpvBtn->setChecked(false); }
    { QSignalBlocker b(cpvBtn); cpvBtn->setChecked(false); }
    { QSignalBlocker b(bevBtn); bevBtn->setChecked(false); }
  };

  auto updateThirdPersonCamera = [&]() {
    if (!inAppDriveClient || !in_app_drive_vehicle) {
      return;
    }
    try {
      auto world = inAppDriveClient->GetWorld();
      auto spectator = world.GetSpectator();
      const auto vehicleTransform = in_app_drive_vehicle->GetTransform();
      const double yawRad = static_cast<double>(vehicleTransform.rotation.yaw) * M_PI / 180.0;

      const float cameraDistance = 6.0f;
      cg::Location cameraLocation = vehicleTransform.location;
      cameraLocation.x -= static_cast<float>(std::cos(yawRad) * static_cast<double>(cameraDistance));
      cameraLocation.y -= static_cast<float>(std::sin(yawRad) * static_cast<double>(cameraDistance));
      cameraLocation.z += 2.6f;
      cg::Rotation cameraRotation(-12.0f, vehicleTransform.rotation.yaw, 0.0f);

      spectator->SetTransform(cg::Transform(cameraLocation, cameraRotation));
    } catch (...) {
    }
  };

  auto applyInAppVehicleControl = [&]() {
    if (!in_app_drive_vehicle) {
      return;
    }
    carla::rpc::VehicleControl control;

    if (selfDriveAgent && selfDriveMode != SelfDriveMode::Off) {
      try {

        if (selfDriveMode == SelfDriveMode::AutonomousLoop &&
            selfDriveAgent->Done()) {
          const auto vt = in_app_drive_vehicle->GetTransform();
          if (auto dest = pickForwardDestination(vt, 20000.0f, -0.3f)) {
            selfDriveAgent->SetDestination(dest->location);
          }
        }
        control = selfDriveAgent->RunStep();

        if (selfDriveMode == SelfDriveMode::ACC) {
          if (driveKeys.steerLeft == driveKeys.steerRight) {
            control.steer = 0.0f;
          } else if (driveKeys.steerLeft) {
            control.steer = -0.45f;
          } else {
            control.steer = 0.45f;
          }
          if (driveKeys.handbrake) control.hand_brake = true;
        }

        else if (selfDriveMode == SelfDriveMode::LaneKeep) {
          control.throttle = driveKeys.throttle ? 0.55f : 0.0f;
          control.brake    = driveKeys.brake    ? 0.65f : 0.0f;
          control.hand_brake = driveKeys.handbrake;
        }
      } catch (...) {
        return;
      }
    } else {

      // Reverse as in most driving games: S / Down brakes while the car rolls forward and, once it
      // stands still, backs up; W / Up while backing up brakes first, then drives forward.
      double forwardSpeed = 0.0;   // m/s along the car's heading, negative when backing up
      try {
        const auto v = in_app_drive_vehicle->GetVelocity();
        const double yaw = double(in_app_drive_vehicle->GetTransform().rotation.yaw) * M_PI / 180.0;
        forwardSpeed = double(v.x) * std::cos(yaw) + double(v.y) * std::sin(yaw);
      } catch (...) {}
      constexpr double kStandstill = 0.3;   // m/s
      control.throttle = 0.0f;
      control.brake = 0.0f;
      if (driveKeys.brake && !driveKeys.throttle) {
        if (!egoInReverse && forwardSpeed > kStandstill) {
          control.brake = 0.65f;
        } else {
          egoInReverse = true;
          control.throttle = 0.45f;
        }
      } else if (driveKeys.throttle && !driveKeys.brake) {
        if (egoInReverse && forwardSpeed < -kStandstill) {
          control.brake = 0.65f;
        } else {
          egoInReverse = false;
          control.throttle = 0.55f;
        }
      } else if (driveKeys.brake && driveKeys.throttle) {
        control.brake = 0.65f;
      }
      control.hand_brake = driveKeys.handbrake;

      if (driveKeys.steerLeft == driveKeys.steerRight) {
        control.steer = 0.0f;
      } else if (driveKeys.steerLeft) {
        control.steer = -0.45f;
      } else {
        control.steer = 0.45f;
      }

      // A connected game controller or wheel drives too: right trigger throttle, left trigger brake,
      // left stick steering. It takes over only while it is being used, so the keys still work.
      if (gamepadManager->deviceCount() > 0) {
        const carla_studio::input::GamepadState pad = gamepadManager->state(0);
        if (pad.rt > 0.02 || pad.lt > 0.02 || std::fabs(pad.lx) > 0.05 || pad.b) {
          egoInReverse = false;   // the controller drives forward with RT, brakes with LT
          control.throttle = static_cast<float>(pad.rt);
          control.brake = static_cast<float>(pad.lt);
          control.steer = static_cast<float>(std::clamp(pad.lx, -1.0, 1.0));
          control.hand_brake = pad.b;
        }
      }
    }

    if (holdEgoAtStart) {
      bool driverInput = selfDriveMode != SelfDriveMode::Off || driveKeys.throttle || driveKeys.brake
                         || driveKeys.steerLeft || driveKeys.steerRight;
      if (!driverInput && gamepadManager->deviceCount() > 0) {
        const carla_studio::input::GamepadState pad = gamepadManager->state(0);
        driverInput = pad.rt > 0.1 || pad.lt > 0.1 || std::fabs(pad.lx) > 0.2;
      }
      if (driverInput) {
        holdEgoAtStart = false;
      } else {
        control.throttle = 0.0f;
        control.steer = 0.0f;
        control.brake = 1.0f;
        control.hand_brake = true;
      }
    }

    control.reverse = egoInReverse && selfDriveMode == SelfDriveMode::Off;
    control.manual_gear_shift = false;
    try {
      in_app_drive_vehicle->ApplyControl(control);
    } catch (...) {
    }
  };

  // Manual ADAS runs: the runner (testplans/adas_runner.cpp) has put a hero vehicle in the world. Take it
  // over for Studio's own controls (keys, game controller, wheel) without spawning another or loading a map.
  auto adoptHero = [&](const QString &host, int port) -> bool {
    stopInAppDriver();
    try {
      std::string hostStr = host.toStdString();
      if (hostStr == "localhost" || hostStr == "::1") hostStr = "127.0.0.1";
      inAppDriveClient = std::make_shared<cc::Client>(hostStr, static_cast<uint16_t>(port));
      inAppDriveClient->SetTimeout(std::chrono::seconds(5));
      auto vehicles = inAppDriveClient->GetWorld().GetActors()->Filter("vehicle.*");
      for (auto a : *vehicles) {
        if (!a) continue;
        for (const auto &attr : a->GetAttributes()) {
          if (attr.GetId() == "role_name" && attr.GetValue() == "hero") {
            in_app_drive_vehicle = std::static_pointer_cast<cc::Vehicle>(a);
            break;
          }
        }
        if (in_app_drive_vehicle) break;
      }
      if (!in_app_drive_vehicle) return false;
      inAppDriveSpawnedVehicle = false;
      inAppDriverControlActive = true;
      driveKeys = {};
      holdEgoAtStart = true;
      inAppDriveTick->start();
      inAppCameraTick->start();
      return true;
    } catch (...) {
      stopInAppDriver();
      return false;
    }
  };

  // Calibration targets from Assembly's Calibration View, placed around the ego in CARLA: cones
  // as props, checkerboards, April tags and colour checkers as debug cells redrawn every 0.9 s.
  // Runs at Start and again whenever the targets change while the simulation runs.
  std::vector<carla::SharedPtr<cc::Actor>> calibCones;
  std::function<void()> spawnCalibrationTargets;
  spawnCalibrationTargets = [&]() {
    std::shared_ptr<cc::Client> calClient = inAppDriveClient;   // the driver's car, else the previews' car
    carla::SharedPtr<cc::Actor> calEgo = in_app_drive_vehicle;
    if ((!calClient || !calEgo) && previewEgoNow) std::tie(calClient, calEgo) = previewEgoNow();
    if (!calClient || !calEgo) return;
#ifdef CARLA_STUDIO_WITH_QT3D
      try {
        auto wt = calClient->GetWorld();
        const cg::Transform ego = calEgo->GetTransform();
        for (auto &cone : calibCones) { try { if (cone) cone->Destroy(); } catch (...) {} }
        calibCones.clear();
        const QString scenario_id = qEnvironmentVariableIsSet("CARLA_STUDIO_SCENARIO")
          ? qEnvironmentVariable("CARLA_STUDIO_SCENARIO")
          : QStringLiteral("default");
        const QStringList sensors = carla_studio::calibration::list_persisted_sensors(scenario_id);
        if (!sensors.isEmpty()) {
          auto bps = wt.GetBlueprintLibrary();
          const auto *coneBp = bps ? bps->Find("static.prop.constructioncone") : nullptr;
          static auto sCalibCells = std::make_shared<
            std::vector<std::tuple<cg::Location, float, carla::sensor::data::Color>>>();
          sCalibCells->clear();
          int spawnedActors = 0, drawnCells = 0;
          for (const QString &sensor_name : sensors) {
            const auto targets = carla_studio::calibration::load_persisted(scenario_id, sensor_name);
            for (const auto &t : targets) {
              // Targets are placed relative to the ego (the Calibration View puts the car at the
              // origin, x forward, y right), so they land around the car, where its cameras look.
              const double egoYaw = double(ego.rotation.yaw) * M_PI / 180.0;
              const double ec = std::cos(egoYaw), es = std::sin(egoYaw);
              cg::Location base(ego.location.x + static_cast<float>(t.x * ec - t.y * es),
                                ego.location.y + static_cast<float>(t.x * es + t.y * ec),
                                ego.location.z + static_cast<float>(t.z));
              if (t.type == carla_studio::calibration::TargetType::ConeSquare
               || t.type == carla_studio::calibration::TargetType::ConeLine
               || t.type == carla_studio::calibration::TargetType::PylonWall) {
                if (!coneBp) continue;
                std::vector<std::pair<double, double>> offs;
                if (t.type == carla_studio::calibration::TargetType::ConeSquare)
                  offs = {{-0.5,-0.5},{0.5,-0.5},{-0.5,0.5},{0.5,0.5}};
                else if (t.type == carla_studio::calibration::TargetType::ConeLine)
                  for (int i = -3; i <= 4; ++i) offs.push_back({i * 0.4, 0.0});
                else
                  for (int i = -2; i <= 2; ++i)
                    for (int j = 0; j <= 1; ++j) offs.push_back({i * 0.5, j * 0.5});
                const double yawRad = (t.yaw_deg + double(ego.rotation.yaw)) * M_PI / 180.0;
                const double cy = std::cos(yawRad), sy = std::sin(yawRad);
                for (auto &o : offs) {
                  cg::Location loc(
                    base.x + static_cast<float>(o.first * cy - o.second * sy),
                    base.y + static_cast<float>(o.first * sy + o.second * cy),
                    base.z);
                  cg::Transform xf(loc, cg::Rotation(0, 0, 0));
                  try {
                    if (auto cone = wt.TrySpawnActor(*coneBp, xf)) { calibCones.push_back(cone); ++spawnedActors; }
                  } catch (...) {}
                }
              } else {
                int cols = 8, rows = 6;
                std::vector<std::tuple<int,int,uint8_t,uint8_t,uint8_t>> cells;
                if (t.type == carla_studio::calibration::TargetType::Checkerboard) {
                  cols = t.cols; rows = t.rows;
                  for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) {
                    bool w = ((r+c)%2==0);
                    cells.push_back({c, r,
                      uint8_t(w?240:20), uint8_t(w?240:20), uint8_t(w?240:20)});
                  }
                } else if (t.type == carla_studio::calibration::TargetType::AprilTag) {
                  static const int M[8][8] = {
                    {0,0,0,0,0,0,0,0},{0,1,1,0,0,1,1,0},{0,1,0,1,0,0,1,0},
                    {0,0,1,1,0,1,1,0},{0,0,0,1,1,0,1,0},{0,1,1,0,0,1,0,0},
                    {0,0,1,1,1,1,1,0},{0,0,0,0,0,0,0,0}};
                  cols = 8; rows = 8;
                  for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) {
                    bool w = M[r][c]!=0;
                    cells.push_back({c, r,
                      uint8_t(w?240:20), uint8_t(w?240:20), uint8_t(w?240:20)});
                  }
                } else {
                  static const int MB[4][6][3] = {
                    {{115,82,68},{194,150,130},{98,122,157},{87,108,67},
                     {133,128,177},{103,189,170}},
                    {{214,126,44},{80,91,166},{193,90,99},{94,60,108},
                     {157,188,64},{224,163,46}},
                    {{56,61,150},{70,148,73},{175,54,60},{231,199,31},
                     {187,86,149},{8,133,161}},
                    {{243,243,242},{200,200,200},{160,160,160},{122,122,121},
                     {85,85,85},{52,52,52}}};
                  cols = 6; rows = 4;
                  for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c)
                    cells.push_back({c, r,
                      uint8_t(MB[r][c][0]), uint8_t(MB[r][c][1]), uint8_t(MB[r][c][2])});
                }
                const double cellSize = t.size_m / cols;
                const double yawRad = (t.yaw_deg + double(ego.rotation.yaw)) * M_PI / 180.0;
                const double cy = std::cos(yawRad), sy = std::sin(yawRad);
                for (const auto &cell : cells) {
                  const double oR = (std::get<0>(cell) - cols/2.0 + 0.5) * cellSize;
                  const double oU = (rows/2.0 - 0.5 - std::get<1>(cell)) * cellSize;
                  cg::Location p(
                    base.x + static_cast<float>(oR * cy),
                    base.y + static_cast<float>(oR * sy),
                    base.z + static_cast<float>(oU));
                  carla::sensor::data::Color col{
                    std::get<2>(cell), std::get<3>(cell), std::get<4>(cell)};
                  sCalibCells->emplace_back(p, static_cast<float>(cellSize * 0.5), col);
                  ++drawnCells;
                }
              }
            }
          }
          if (!sCalibCells->empty()) {
            static QTimer *sCalibTimer = nullptr;
            if (!sCalibTimer) {
              sCalibTimer = new QTimer(&window);
              sCalibTimer->setInterval(900);
              auto clientCopy = calClient;
              QObject::connect(sCalibTimer, &QTimer::timeout, &window,
                [clientCopy]() {
                  if (!clientCopy) return;
                  try {
                    auto dh = clientCopy->GetWorld().MakeDebugHelper();
                    for (const auto &c : *sCalibCells)
                      dh.DrawPoint(std::get<0>(c), std::get<1>(c),
                                   std::get<2>(c), 1.5f, false);
                  } catch (...) {}
                });
            }
            sCalibTimer->start();
          }
          std::cerr << "[calibration] spawned " << spawnedActors
                    << " actors, drawing " << drawnCells << " debug cells\n";
        }
      } catch (const std::exception &e) {
        std::cerr << "[calibration] auto-spawn failed: " << e.what() << '\n';
      } catch (...) {}
#endif
  };

  auto startInAppDriver = [&](const QString &host, int port, const QString &scenarioName) -> bool {
    stopInAppDriver();
    try {

      std::string hostStr = host.toStdString();
      if (hostStr == "localhost" || hostStr == "::1") {
        hostStr = "127.0.0.1";
      }
      std::cerr << "[in-app driver] connecting to " << hostStr
                << ":" << port << " (scenario=\"" << scenarioName.toStdString()
                << "\")\n";

      auto tcpOpen = [&hostStr, port]() -> bool {
        QTcpSocket socket;
        socket.connectToHost(QString::fromStdString(hostStr),
                             static_cast<quint16>(port));
        const bool open = socket.waitForConnected(100);
        socket.abort();
        return open;
      };

      auto rpcReadyProbe = [&, last_err = std::string()]() mutable -> bool {
        if (!tcpOpen()) return false;
        auto candidate = std::make_shared<cc::Client>(hostStr, static_cast<uint16_t>(port));
        candidate->SetTimeout(std::chrono::seconds(2));
        try {
          (void)candidate->GetServerVersion();
          inAppDriveClient = std::move(candidate);
          inAppDriveClient->SetTimeout(std::chrono::seconds(30));
          return true;
        } catch (const std::exception &e) {
          const std::string msg = e.what();
          if (msg != last_err) {
            std::cerr << "[in-app driver] rpcReady probe: " << msg << '\n';
            last_err = msg;
          }
          candidate.reset();
          return false;
        } catch (...) {
          candidate.reset();
          return false;
        }
      };

      auto waitFor = [&](const char *label,
                         const std::function<bool()> &probe,
                         int max_seconds = 0) -> bool {
        const auto start = std::chrono::steady_clock::now();
        int attempt = 0;
        while (launchRequestedOrRunning) {
          if (probe()) {
            const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start).count();
            std::cerr << "[in-app driver] " << label
                      << " READY after " << attempt
                      << " probes (" << elapsed_ms << " ms)\n";
            setSimulationStatus(QString("Running (%1 ready, %2 ms)")
                                  .arg(QString::fromLatin1(label))
                                  .arg(qint64(elapsed_ms)));
            return true;
          }
          ++attempt;
          const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
              std::chrono::steady_clock::now() - start).count();
          if (max_seconds > 0 && elapsed >= max_seconds) {
            std::cerr << "[in-app driver] " << label << " TIMED OUT after "
                      << elapsed << " s (" << attempt << " probes)\n";
            return false;
          }
          if (attempt % 4 == 0) {
            setSimulationStatus(QString("Running (connecting… %1 s)")
                                  .arg(qint64(elapsed)));
          }

          for (int i = 0; i < 5 && launchRequestedOrRunning; ++i) {
            QApplication::processEvents(QEventLoop::AllEvents, 50);
          }
        }
        std::cerr << "[in-app driver] " << label << " aborted (STOP)\n";
        return false;
      };

      if (!waitFor("rpc-ready", rpcReadyProbe)) {
        setSimulationStatus("Idle");
        return false;
      }

      auto worldQueryable = [&]() -> bool {
        try {
          auto world = inAppDriveClient->GetWorld();
          return true;
        } catch (...) { return false; }
      };

      const QString chosenMap = scenarioName.trimmed();
      const bool wantMinimal = false;
      if (wantMinimal) {
        QFile xodrFile(":/maps/two_lane_10mi.xodr");
        if (xodrFile.open(QIODevice::ReadOnly)) {
          const QByteArray xml = xodrFile.readAll();
          xodrFile.close();
          inAppDriveClient->SetTimeout(std::chrono::seconds(120));
          bool generated = false;
          for (int attempt = 0; attempt < 4 && !generated; ++attempt) {
            try {
              carla::rpc::OpendriveGenerationParameters params;
              params.vertex_distance = 5.0;
              params.max_road_length = 500.0;

              params.wall_height = 1.5;

              params.additional_width = 50.0;
              params.smooth_junctions = true;
              params.enable_mesh_visibility = true;
              setSimulationStatus(QString("Running (loading Basic map, attempt %1/4)")
                                    .arg(attempt + 1));
              inAppDriveClient->GenerateOpenDriveWorld(xml.toStdString(), params);
              generated = true;
            } catch (const std::exception &e) {
              std::cerr << "[in-app driver] GenerateOpenDriveWorld attempt "
                        << (attempt + 1) << "/4 failed: " << e.what() << '\n';
              std::this_thread::sleep_for(std::chrono::seconds(5));
            }
          }
          inAppDriveClient->SetTimeout(std::chrono::seconds(30));
          if (generated) {
            waitFor("post-load world", worldQueryable, 60);
          } else {
            std::cerr << "[in-app driver] GenerateOpenDriveWorld gave up; "
                         "continuing on boot map\n";
          }
        }
      } else if (!chosenMap.isEmpty()) {

        inAppDriveClient->SetTimeout(std::chrono::seconds(120));
        QStringList mapCandidates;
        mapCandidates << chosenMap;
        const QString mapLower = chosenMap.toLower();
        if (mapLower == QStringLiteral("mcity") || mapLower == QStringLiteral("mcitymap_main")) {
          mapCandidates << QStringLiteral("McityMap_Main")
                        << QStringLiteral("/Game/McityMap/Maps/McityMap_Main")
                        << QStringLiteral("McityMap/Maps/McityMap_Main");
        }
        mapCandidates.removeDuplicates();

        bool mapLoaded = false;
        for (const QString &candidateMap : mapCandidates) {
          try {
            setSimulationStatus(QString("Running (loading %1)").arg(candidateMap));
            inAppDriveClient->LoadWorld(candidateMap.toStdString());
            waitFor("post-load world", worldQueryable, 60);
            mapLoaded = true;
            break;
          } catch (const std::exception &e) {
            std::cerr << "[in-app driver] LoadWorld(" << candidateMap.toStdString()
                      << ") failed: " << e.what() << '\n';
          }
        }
        if (!mapLoaded) {
          std::cerr << "[in-app driver] all LoadWorld candidates failed; continuing on current world\n";
        }
        inAppDriveClient->SetTimeout(std::chrono::seconds(30));
      }

      auto world = inAppDriveClient->GetWorld();

      carla::SharedPtr<cc::ActorList> actors;
      try {
        std::cerr << "[in-app driver] step: GetActors\n";
        actors = world.GetActors();
      } catch (const std::exception &e) {
        std::cerr << "[in-app driver] GetActors threw: " << e.what() << '\n';
      }
      carla::SharedPtr<cc::ActorList> vehicles =
          actors ? actors->Filter("vehicle.*") : nullptr;
      const QString configuredBlueprint = QSettings()
        .value("vehicle/blueprint", "vehicle.lincoln.mkz_2017")
        .toString()
        .trimmed();
      auto mkzBlueprintCandidates = [&](const QString &requested) {
        QString req = requested.trimmed();
        if (req.isEmpty()) req = QStringLiteral("vehicle.lincoln.mkz_2017");
        QStringList cands;
        cands << req;
        if (req == QLatin1String("vehicle.lincoln.mkz_2017")) {
          cands << QStringLiteral("vehicle.lincoln.mkz")
                << QStringLiteral("vehicle.lincoln.mkz_2020");
        } else if (req == QLatin1String("vehicle.lincoln.mkz")) {
          cands << QStringLiteral("vehicle.lincoln.mkz_2017")
                << QStringLiteral("vehicle.lincoln.mkz_2020");
        } else if (req == QLatin1String("vehicle.lincoln.mkz_2020")) {
          cands << QStringLiteral("vehicle.lincoln.mkz_2017")
                << QStringLiteral("vehicle.lincoln.mkz");
        }
        cands.removeDuplicates();
        return cands;
      };
      QString requiredBlueprint = configuredBlueprint.isEmpty()
        ? QStringLiteral("vehicle.lincoln.mkz_2017")
        : configuredBlueprint;

      // Reuse an existing hero of the configured model or one of its fallbacks (the preview spawns
      // vehicle.lincoln.mkz when mkz_2017 is missing), so there is only ever one ego.
      if (vehicles && !vehicles->empty()) {
        for (auto a : *vehicles) {
          if (!a) continue;
          const QString tid = QString::fromStdString(a->GetTypeId());
          if (!mkzBlueprintCandidates(requiredBlueprint).contains(tid)) continue;
          bool isHero = false;
          for (const auto &attr : a->GetAttributes()) {
            if (attr.GetId() == "role_name" && attr.GetValue() == "hero") {
              isHero = true;
              break;
            }
          }
          if (!isHero) continue;
          in_app_drive_vehicle = std::static_pointer_cast<cc::Vehicle>(a);
          inAppDriveSpawnedVehicle = false;
          std::cerr << "[in-app driver] reused existing hero ("
                    << requiredBlueprint.toStdString() << ") id="
                    << in_app_drive_vehicle->GetId() << '\n';
          break;
        }
      }

      if (!in_app_drive_vehicle) {
        carla::SharedPtr<cc::BlueprintLibrary> blueprints;
        try {
          std::cerr << "[in-app driver] step: GetBlueprintLibrary\n";
          blueprints = world.GetBlueprintLibrary();
        } catch (const std::exception &e) {
          std::cerr << "[in-app driver] GetBlueprintLibrary threw: " << e.what() << '\n';
        }
        if (!blueprints) {
          setSimulationStatus("Running (in-app driver failed: no blueprint library)");
          return false;
        }
        const carla::client::ActorBlueprint *mkzBpPtr = nullptr;
        for (const QString &cand : mkzBlueprintCandidates(requiredBlueprint)) {
          mkzBpPtr = blueprints->Find(cand.toStdString());
          if (mkzBpPtr) {
            requiredBlueprint = cand;
            break;
          }
        }
        if (!mkzBpPtr) {
          setSimulationStatus(
            QString("Running (in-app driver failed: blueprint unavailable: %1)")
              .arg(configuredBlueprint));
          return false;
        }
        auto bp = *mkzBpPtr;
        if (bp.ContainsAttribute("role_name")) {
          bp.SetAttribute("role_name", "hero");
        }

        cg::Transform spawn;
        if (wantMinimal) {
          spawn = cg::Transform(cg::Location(50.0f, -1.75f, 0.5f),
                                cg::Rotation(0.0f, 0.0f, 0.0f));
          std::cerr << "[in-app driver] using hardcoded Basic spawn (50, -1.75, 0.5)\n";
        } else {
          try {
            std::cerr << "[in-app driver] step: GetMap + GetRecommendedSpawnPoints\n";
            auto map = world.GetMap();
            auto spawnPoints = map ? map->GetRecommendedSpawnPoints()
                                   : std::vector<cg::Transform>{};
            if (spawnPoints.empty()) {
              setSimulationStatus("Running (in-app driver failed: no spawn points)");
              return false;
            }
            spawn = spawnPoints.front();
          } catch (const std::exception &e) {
            std::cerr << "[in-app driver] spawn-point lookup threw: " << e.what() << '\n';
            setSimulationStatus("Running (in-app driver failed: spawn-point lookup)");
            return false;
          }
        }
        try {
          std::cerr << "[in-app driver] step: TrySpawnActor "
                    << requiredBlueprint.toStdString() << "\n";
          auto map = world.GetMap();
          const auto spawnPoints = map ? map->GetRecommendedSpawnPoints()
                                       : std::vector<cg::Transform>{};

          // Try preferred spawn first, then all recommended spawn points.
          auto actor = world.TrySpawnActor(bp, spawn);
          if (!actor) {
            for (const auto &sp : spawnPoints) {
              actor = world.TrySpawnActor(bp, sp);
              if (actor) break;
            }
          }

          in_app_drive_vehicle = actor ? std::static_pointer_cast<cc::Vehicle>(actor) : nullptr;
          inAppDriveSpawnedVehicle = (in_app_drive_vehicle != nullptr);
          std::cerr << "[in-app driver] spawn result: "
                    << (in_app_drive_vehicle ? "OK id=" : "FAILED ")
                    << (in_app_drive_vehicle ? in_app_drive_vehicle->GetId() : 0u) << '\n';
        } catch (const std::exception &e) {
          std::cerr << "[in-app driver] TrySpawnActor threw: " << e.what() << '\n';
        }
      }

      if (!in_app_drive_vehicle) {
        setSimulationStatus("Running (in-app driver failed: vehicle unavailable)");
        return false;
      }

      in_app_drive_vehicle->SetAutopilot(false);
      holdEgoAtStart = true;
      try {
        in_app_drive_vehicle->SetTargetVelocity(cg::Vector3D(0.0f, 0.0f, 0.0f));
        in_app_drive_vehicle->SetTargetAngularVelocity(cg::Vector3D(0.0f, 0.0f, 0.0f));
      } catch (...) {}

      try {
        auto wt = inAppDriveClient->GetWorld();
        carla::rpc::WeatherParameters weather;
        weather.cloudiness             = 8.0f;
        weather.precipitation          = 0.0f;
        weather.precipitation_deposits = 0.0f;
        weather.wind_intensity         = 5.0f;
        weather.sun_azimuth_angle      = 270.0f;
        weather.sun_altitude_angle     = 40.0f;
        weather.fog_density            = 0.0f;
        weather.fog_distance           = 0.0f;
        weather.wetness                = 0.0f;
        wt.SetWeather(weather);
      } catch (...) {}

      spawnCalibrationTargets();

      try {
        auto wt = inAppDriveClient->GetWorld();
        auto lib = wt.GetBlueprintLibrary();
        if (lib) {

          auto bpContainsWord = [](const std::string &lc, const std::string &word) {
            size_t pos = lc.find(word);
            while (pos != std::string::npos) {
              const bool leftOk  = (pos == 0 || lc[pos - 1] == '.' || lc[pos - 1] == '_');
              const bool rightOk = (pos + word.size() >= lc.size()
                                    || lc[pos + word.size()] == '.'
                                    || lc[pos + word.size()] == '_');
              if (leftOk && rightOk) return true;
              pos = lc.find(word, pos + 1);
            }
            return false;
          };

          std::string palmBpId, cherryBpId, fallbackTreeId;
          for (const auto &bp : *lib) {
            const std::string id = bp.GetId();
            auto lc = id;
            std::transform(lc.begin(), lc.end(), lc.begin(), ::tolower);
            if (palmBpId.empty() && (bpContainsWord(lc, "palm")
                                     || bpContainsWord(lc, "date"))) {
              palmBpId = id;
            }
            if (cherryBpId.empty() && (bpContainsWord(lc, "cherry")
                                       || bpContainsWord(lc, "jacaranda")
                                       || bpContainsWord(lc, "japanese")
                                       || bpContainsWord(lc, "orchard"))) {
              cherryBpId = id;
            }

            if (fallbackTreeId.empty() && !bpContainsWord(lc, "palm")
                && (bpContainsWord(lc, "tree") || bpContainsWord(lc, "bush")
                    || bpContainsWord(lc, "pine") || bpContainsWord(lc, "oak")
                    || bpContainsWord(lc, "vegetation"))) {
              fallbackTreeId = id;
            }
          }
          if (cherryBpId.empty()) cherryBpId = fallbackTreeId;

          std::cerr << "[in-app driver] tree blueprints: palm=\"" << palmBpId
                    << "\" cherry=\"" << cherryBpId << "\"\n";

          const float interval  = 804.0f;
          const float roadLen   = 16093.0f;
          const float offsetY   = 10.0f;
          int spawned = 0;
          for (float s = 250.0f; s < roadLen && spawned < 60; s += interval) {

            if (!palmBpId.empty()) {
              auto bp = lib->Find(palmBpId);
              if (bp) {
                float yaw = std::fmod(s * 37.1f, 360.0f);
                cg::Transform t(cg::Location(s, offsetY, 0.0f),
                                cg::Rotation(0.0f, yaw, 0.0f));
                wt.TrySpawnActor(*bp, t);
                ++spawned;
              }
            }

            if (!cherryBpId.empty()) {
              auto bp = lib->Find(cherryBpId);
              if (bp) {
                float yaw = std::fmod(s * 53.7f, 360.0f);
                cg::Transform t(cg::Location(s, -offsetY, 0.0f),
                                cg::Rotation(0.0f, yaw, 0.0f));
                wt.TrySpawnActor(*bp, t);
                ++spawned;
              }
            }
          }
          std::cerr << "[in-app driver] spawned " << spawned << " roadside trees\n";
        }
      } catch (const std::exception &e) {
        std::cerr << "[in-app driver] tree spawn: " << e.what() << '\n';
      } catch (...) {}

      try {
        auto wt = inAppDriveClient->GetWorld();
        auto dbg = wt.MakeDebugHelper();
        using C = cc::DebugHelper::Color;
        const C white{255, 255, 255, 255};
        const C yellow{255, 210, 0,   255};

        dbg.DrawString(cg::Location(125.0f,  0.0f, 1.8f), "CARLA",
                       true, yellow, -1.0f, true);

        dbg.DrawString(cg::Location(98.0f,   0.0f, 0.8f), "START",
                       true, white, -1.0f, true);

        const float rHW = 5.5f;
        dbg.DrawLine(cg::Location(92.0f, -rHW, 0.12f),
                     cg::Location(92.0f,  rHW, 0.12f),
                     0.30f, white, -1.0f, true);

        for (int xi = 0; xi < 4; ++xi) {
          for (int yi = 0; yi < 11; ++yi) {
            if ((xi + yi) % 2 != 0) continue;
            const float x0 = 88.0f + static_cast<float>(xi);
            const float y0 = -5.5f + static_cast<float>(yi);
            for (float dy = 0.0f; dy <= 1.0f; dy += 0.12f) {
              dbg.DrawLine(cg::Location(x0,        y0 + dy, 0.12f),
                           cg::Location(x0 + 1.0f, y0 + dy, 0.12f),
                           0.07f, white, -1.0f, true);
            }
          }
        }
        std::cerr << "[in-app driver] start-line decoration drawn\n";
      } catch (...) {}

      try {
        auto wt = inAppDriveClient->GetWorld();
        auto spec = wt.GetSpectator();
        const auto vt = in_app_drive_vehicle->GetTransform();
        const auto fwd = vt.GetForwardVector();
        cg::Location camLoc(vt.location.x - 6.0f * fwd.x,
                            vt.location.y - 6.0f * fwd.y,
                            vt.location.z + 2.5f);
        cg::Rotation camRot(-12.0f, vt.rotation.yaw, 0.0f);
        spec->SetTransform(cg::Transform(camLoc, camRot));
      } catch (...) {
      }

      inAppDriverControlActive = true;
      driveKeys = {};
      inAppDriveTick->start();
      inAppCameraTick->start();
      updateThirdPersonCamera();
      setSimulationStatus(QString("Running (in-app LibCarla driver active, %1)")
                          .arg(driverViewMode->currentText().toLower()));
      return true;
    } catch (const std::exception &e) {
      setSimulationStatus(QString("Running (in-app driver error: %1)").arg(QString::fromLocal8Bit(e.what())));
      stopInAppDriver();
      return false;
    }
  };

  QObject::connect(inAppDriveTick, &QTimer::timeout, &window, [&]() {
    try {
      applyInAppVehicleControl();
    } catch (const std::exception &e) {
      std::cerr << "[in-app driver tick] " << e.what() << '\n';
    } catch (...) {
      std::cerr << "[in-app driver tick] unknown exception\n";
    }
  });
  QObject::connect(inAppCameraTick, &QTimer::timeout, &window, [&]() {
    try {
      updateThirdPersonCamera();
    } catch (const std::exception &e) {
      std::cerr << "[in-app camera tick] " << e.what() << '\n';
    } catch (...) {
      std::cerr << "[in-app camera tick] unknown exception\n";
    }
  });
#else
  auto stopInAppDriver = [&]() {
    inAppDriverControlActive = false;
    driveKeys = {};
    inAppDriveTick->stop();
    inAppCameraTick->stop();
  };
#endif

  QObject::connect(driverViewMode, &QComboBox::currentTextChanged, &window,
    [&, fpvBtn, tpvBtn, bevBtn](const QString &mode) {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
      if (inAppDriverControlActive) {
        updateThirdPersonCamera();
      }
#endif
      if      (mode == "First Person") { QSignalBlocker b(fpvBtn); fpvBtn->setChecked(true); }
      else if (mode == "Cockpit")      { QSignalBlocker b(cpvBtn); cpvBtn->setChecked(true); }
      else if (mode == "Bird Eye")     { QSignalBlocker b(bevBtn); bevBtn->setChecked(true); }
      else                             { QSignalBlocker b(tpvBtn); tpvBtn->setChecked(true); }
    });

  std::function<void(const QString &)> openViewTile;
  QObject::connect(fpvBtn, &QPushButton::clicked, &window, [&]() {
    if (openViewTile) openViewTile("FPV");
  });
  QObject::connect(tpvBtn, &QPushButton::clicked, &window, [&]() {
    if (openViewTile) openViewTile("TPV");
  });
  QObject::connect(cpvBtn, &QPushButton::clicked, &window, [&]() {
    if (openViewTile) openViewTile("CPV");
  });
  QObject::connect(bevBtn, &QPushButton::clicked, &window, [&]() {
    if (openViewTile) openViewTile("BEV");
  });

  openViewTile = [&](const QString &mode) {
    if (!openDriverPreviewInGrid) {
      setSimulationStatus("Preparing preview backend... please retry");
      return;
    }
    openDriverPreviewInGrid(mode);
  };

  openDefaultRunView = [&]() {
    if (!openDriverPreviewInGrid) return;
    { QSignalBlocker b(tpvBtn); tpvBtn->setChecked(true); }
    openDriverPreviewInGrid("TPV");
    if (offerToDrive) offerToDrive();
  };

  auto launchPythonDriverClient = [&](const QString &rootPath, const QString &host, int port, const QString &scenarioName) {
    const QString manualControlPath = rootPath + "/PythonAPI/examples/manual_control.py";
    if (!QFileInfo(manualControlPath).isFile()) {
      setSimulationStatus("Running (manual_control.py not found)");
      return;
    }

    const QString configPath = rootPath + "/PythonAPI/util/config.py";
    if (QFileInfo(configPath).isFile() && !scenarioName.isEmpty()) {
      QProcess configureWorld;
      configureWorld.start(
        "/bin/bash",
        QStringList() << "-lc"
                      << QString("python3 \"%1\" --host=%2 --port=%3 --map=%4")
                            .arg(configPath)
                            .arg(host)
                            .arg(port)
                            .arg(scenarioName));
      configureWorld.waitForFinished(7000);
    }

    QProcess manual;
    manual.start(
      "/bin/bash",
      QStringList() << "-lc"
                    << QString("python3 \"%1\" --host=%2 --port=%3 >/tmp/carla_studio_manual_control.log 2>&1 & echo $!")
                          .arg(manualControlPath)
                          .arg(host)
                          .arg(port));
    manual.waitForFinished(8000);
    bool ok = false;
    const qint64 manualPid = QString::fromLocal8Bit(manual.readAllStandardOutput()).trimmed().toLongLong(&ok);
    if (ok) {
      rememberStartedPid(manualPid);
      setSimulationStatus("Running (python manual_control started)");
    } else {
      setSimulationStatus("Running (failed to start python manual_control)");
    }
  };

  auto launchSelectedDriverMode = [&](const QString &rootPath, const QString &host, int port, const QString &scenarioName) {
    // The Python driver needs CARLA's PythonAPI next to the simulator; a packaged simulator (for
    // example the macOS .app) has none. Then, and whenever the in-app driver is chosen, Studio's own
    // LibCarla driver takes the ego, so the keys, controllers and SAE levels always work.
    const bool pythonAvailable = QFileInfo(rootPath + "/PythonAPI/examples/manual_control.py").isFile();
    if (optDriverPython->isChecked() && pythonAvailable) {
      launchPythonDriverClient(rootPath, host, port, scenarioName);
      return;
    }
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    if (startInAppDriver(host, port, scenarioName)) return;
#endif
    setSimulationStatus(optDriverPython->isChecked()
                          ? QStringLiteral("Running (manual_control.py not found)")
                          : QStringLiteral("Running (no driver mode selected)"));
  };

  QObject::connect(targetHost, &QLineEdit::textChanged, &window, [&]() { updateEndpoint(); });
  QObject::connect(portSpin, qOverload<int>(&QSpinBox::valueChanged), &window, [&](int) { updateEndpoint(); });
  QObject::connect(refreshScenarioBtn, &QPushButton::clicked, &window, [&]() {
    populateScenarios();
  });

  QObject::connect(runtimeTarget, &QComboBox::currentTextChanged, &window, [&](const QString &text) {
    if (text == "Local") {
      targetHost->setText("localhost");
    } else if (text.endsWith("(remote)")) {
      targetHost->setText(text.left(text.size() - QString(" (remote)").size()));
    }
    // Persist runtime selection so next GUI-only open remembers it.
    if (!text.isEmpty() && text != "remotehost - Please configure in settings")
      QSettings().setValue("carla/last_runtime", text);
    updateEndpoint();
    validateCarlaRoot();
  });
  QObject::connect(targetHost, &QLineEdit::editingFinished, &window, [&]() {
    const QString h = targetHost->text().trimmed();
    if (!h.isEmpty()) {
      QSettings().setValue("carla/last_host", h);
      // Reload stored credentials whenever the host changes,
      // but only override if not already set from CLI/env.
      if (guiOverrides.remoteUser.isEmpty())
        remoteRuntimeUser = QSettings().value(QString("remote/cred/%1/user").arg(h)).toString().trimmed();
      if (guiOverrides.remotePass.isEmpty())
        remoteRuntimePass = QSettings().value(QString("remote/cred/%1/pass").arg(h)).toString().trimmed();
    }
  });

  QObject::connect(carla_root_path, &QLineEdit::editingFinished, &window, [&]() {
    const QString p = carla_root_path->text().trimmed();
    if (!p.isEmpty()) QSettings().setValue("carla/last_root", p);
    validateCarlaRoot();
  });

  QObject::connect(refreshProcBtn, &QPushButton::clicked, &window, [&]() {
    discoverCarlaSimPids();
    refreshProcessList();
  });

  QObject::connect(scenarioSelect, &QComboBox::currentTextChanged, &window,
    [&](const QString &mapName) {
      if (!launchRequestedOrRunning || mapName.isEmpty()) {
        return;
      }
      const QString rootPath = carla_root_path->text().trimmed();
      if (rootPath.isEmpty()) {
        return;
      }
      const QString configPath = rootPath + "/PythonAPI/util/config.py";
      if (!QFileInfo(configPath).isFile()) {
        const QString host = targetHost->text().trimmed().isEmpty()
                               ? QStringLiteral("localhost")
                               : targetHost->text().trimmed();
        [[maybe_unused]] const int port = portSpin->value();
#ifdef CARLA_STUDIO_WITH_LIBCARLA
        // In remote mode, config.py may be absent locally; try direct RPC map switch.
        setSimulationStatus(QString("Running (loading %1 via RPC...)").arg(mapName));
        try {
          cc::Client client(host.toStdString(), static_cast<uint16_t>(port));
          client.SetTimeout(carla::time_duration::seconds(5));
          client.LoadWorld(mapName.toStdString());
          setSimulationStatus(QString("Running (%1 loaded)").arg(mapName));
        } catch (...) {
          setSimulationStatus(QString("Running (failed to load %1)").arg(mapName));
        }
#else
        setSimulationStatus(QString("Running (map switch skipped: config.py missing for %1)").arg(mapName));
#endif
        return;
      }
      const QString host = targetHost->text().trimmed().isEmpty()
                             ? QStringLiteral("localhost")
                             : targetHost->text().trimmed();
      const int port = portSpin->value();
      setSimulationStatus(QString("Running (loading %1...)").arg(mapName));

      auto *switcher = new QProcess(&window);
      switcher->setProgram("/bin/bash");
      switcher->setArguments(QStringList() << "-lc"
        << QString("python3 \"%1\" --host=%2 --port=%3 --map=%4")
            .arg(configPath).arg(host).arg(port).arg(mapName));
      QObject::connect(switcher,
        QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
        &window, [&, switcher, mapName](int exit_code, QProcess::ExitStatus status) {
          const bool ok = status == QProcess::NormalExit && exit_code == 0;
          setSimulationStatus(ok
            ? QString("Running (%1 loaded)").arg(mapName)
            : QString("Running (failed to load %1)").arg(mapName));
          switcher->deleteLater();
        });
      switcher->start();
    });

  QObject::connect(stopBtn, &QPushButton::clicked, &window, [&]() {
    stopInAppDriver();

    if (runtimeIsRemote()) {
      const QString host = selectedRemoteHost();
      const QString sshTarget = remoteRuntimeUser.isEmpty()
                                  ? host
                                  : QString("%1@%2").arg(remoteRuntimeUser, host);

      if (!host.isEmpty()) {
        setSimulationStatus("Stopping remote CARLA...");

        // Build the same kill script as stop_cli.cpp's remote branch.
        QStringList script;
        script << "PIDS=\"\"";
        script << "PIDFILE=\"$HOME/.config/carla-studio/carla-pids.txt\"";
        script << "if [ -f \"$PIDFILE\" ]; then";
        script << "  while IFS= read -r line; do";
        script << "    case \"$line\" in ''|*[!0-9]*) continue;; esac";
        script << "    [ \"$line\" -gt 1 ] && PIDS=\"$PIDS $line\"";
        script << "  done < \"$PIDFILE\"";
        script << "fi";
        script << "for p in $(pgrep -f 'CarlaUE[45]-Linux|CarlaUnreal-Linux-Shipping|CarlaUnreal\\.sh|CarlaUE[45]\\.sh|UnrealEditor.*Carla' 2>/dev/null || true); do";
        script << "  PIDS=\"$PIDS $p\"";
        script << "done";
        script << "if [ -z \"$PIDS\" ]; then echo '[stop] No CARLA processes found on remote.'; exit 0; fi";
        script << "echo '[stop] Sending SIGTERM to remote CARLA...'";
        script << "for p in $PIDS; do kill -TERM \"$p\" 2>/dev/null && echo \"[stop]   SIGTERM -> PID $p\" || true; done";
        script << "for _ in $(seq 1 15); do";
        script << "  alive=0";
        script << "  for p in $PIDS; do kill -0 \"$p\" 2>/dev/null && alive=1; done";
        script << "  [ \"$alive\" -eq 0 ] && break; sleep 2";
        script << "done";
        script << "for p in $PIDS; do kill -0 \"$p\" 2>/dev/null && kill -KILL \"$p\" 2>/dev/null && echo \"[stop]   SIGKILL -> PID $p\" || true; done";
        script << "rm -f \"$PIDFILE\"";
        script << "echo '[stop] Remote CARLA stopped.'";

        auto *killProc = new QProcess(&window);
        if (!g_sshpassCheckDone) {
          QProcess chk; chk.start("/bin/sh", {"-c", "command -v sshpass"});
          chk.waitForFinished(1000);
          g_sshpassOk = (chk.exitCode() == 0);
          g_sshpassCheckDone = true;
        }
        QString program = "ssh";
        QStringList sshArgs;
        if (!remoteRuntimePass.isEmpty() && g_sshpassOk) {
          program = "sshpass";
          sshArgs << "-p" << remoteRuntimePass << "ssh";
        }
        if (!remoteRuntimeBindAddress.isEmpty())
          sshArgs << "-o" << QString("BindAddress=%1").arg(remoteRuntimeBindAddress);
        sshArgs << "-o" << "StrictHostKeyChecking=accept-new"
                << "-o" << "ConnectTimeout=5"
                << sshTarget
                << script.join("\n");

        killProc->setProcessChannelMode(QProcess::MergedChannels);
        QObject::connect(killProc,
          QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
          &window, [killProc, &setSimulationStatus, &refreshProcessList]
                   (int, QProcess::ExitStatus) {
            const QString out = QString::fromLocal8Bit(killProc->readAllStandardOutput()).trimmed();
            if (!out.isEmpty())
              fprintf(stderr, "%s\n", out.toUtf8().constData());
            killProc->deleteLater();
            setSimulationStatus("Stopped");
            refreshProcessList();
          });
        killProc->start(program, sshArgs);
      } else {
        setSimulationStatus("Stopped");
        refreshProcessList();
      }
    } else {
      killTrackedPids();
      killAllCarlaProcesses();

      if (!g_dockerContainerId.isEmpty()) {
        QProcess::startDetached("docker",
          QStringList() << "stop" << g_dockerContainerId.left(12));
        g_dockerContainerId.clear();
      }

      forceStopTimer->start(5000);
      refreshProcessList();
      setSimulationStatus("Stopped");
    }
  });

  struct LaunchableBinary {
    QString path;
    bool    clearEngineIni = false;
  };

  auto findLaunchable = [](const QString &rootPath) -> LaunchableBinary {
    // macOS: CARLA_ROOT pointing straight at the .app bundle.
    if (const QString appExe = studio::utils::macAppExecutable(rootPath); !appExe.isEmpty())
      return {appExe, false};
    struct Candidate { const char *rel; bool clearIni; };
#if defined(Q_OS_WIN)
    static const Candidate kCandidates[] = {
      {"CarlaUnreal.exe",                false},
      {"CarlaUE5.exe",                   false},
      {"CarlaUE4.exe",                   false},
      {"WindowsNoEditor/CarlaUE4.exe",   false},
    };
#elif defined(Q_OS_MACOS)
    static const Candidate kCandidates[] = {
      {"CarlaUnreal.app/Contents/MacOS/CarlaUnreal", false},
      {"CarlaUnreal-Mac-Shipping.app/Contents/MacOS/CarlaUnreal-Mac-Shipping", false},
      {"Mac/CarlaUnreal-Mac-Shipping.app/Contents/MacOS/CarlaUnreal-Mac-Shipping", false},
      {"CarlaUE4.app/Contents/MacOS/CarlaUE4", false},
      {"CarlaUE5.app/Contents/MacOS/CarlaUE5", false},
      {"CarlaUnreal.sh",                 true},
      {"CarlaUE5.sh",                    false},
      {"CarlaUE4.sh",                    false},
    };
#else
    static const Candidate kCandidates[] = {
      {"CarlaUnreal-Linux-Shipping",            false},
      {"CarlaUnreal.sh",                        true},
      {"CarlaUE5.sh",                           false},
      {"CarlaUE4.sh",                           false},
      {"LinuxNoEditor/CarlaUE4.sh",             false},
      {"LinuxNoEditor/CarlaUE4-Linux-Shipping", false},
      {"Binaries/Linux/CarlaUnreal",            false},
      {"Binaries/Linux/CarlaUE4-Linux-Shipping",false},
    };
#endif
    const int nCandidates = static_cast<int>(sizeof(kCandidates)/sizeof(kCandidates[0]));

    for (int i = 0; i < nCandidates; ++i) {
      const QString abs = rootPath + "/" + kCandidates[i].rel;
      if (QFileInfo(abs).isFile()) return {abs, kCandidates[i].clearIni};
    }

    // search one level of subdirectories (versioned extracts: Carla-0.10.0/, CARLA_0.9.15/, etc.)
    const QStringList subdirs = QDir(rootPath).entryList(
      QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed);
    for (const QString &sub : subdirs) {
      const QString subRoot = rootPath + "/" + sub;
      for (int i = 0; i < nCandidates; ++i) {
        const QString abs = subRoot + "/" + kCandidates[i].rel;
        if (QFileInfo(abs).isFile()) return {abs, kCandidates[i].clearIni};
      }
    }

    return {};
  };

  QObject::connect(startBtn, &QPushButton::clicked, &window, [&]() {
    if (launchRequestedOrRunning) {
      return;
    }
    driverViewMode->setCurrentText("Third Person");
    setSimulationStatus("Initializing");

    const QString target = runtimeIsRemote()
      ? selectedRemoteHost()
      : (targetHost->text().trimmed().isEmpty() ? QStringLiteral("localhost") : targetHost->text().trimmed());
    const QString scenarioName = scenarioSelect->currentText();
    const QString runtimeName = runtimeTarget->currentText();
    const int launchPort = portSpin->value();
    updateEndpoint();

    auto waitForCarlaReadyThenLaunch = [&](const QString &rootPath,
                                           const QString &launchHost,
                                           const QString &scenarioToLaunch,
                                           int portToCheck,
                                           int timeoutMs) {
      auto *probeTimer = new QTimer(&window);
      probeTimer->setInterval(1000);
      auto elapsedMs = std::make_shared<int>(0);
      QObject::connect(probeTimer, &QTimer::timeout, &window,
        [&, probeTimer, elapsedMs, rootPath, launchHost, scenarioToLaunch, portToCheck, timeoutMs]() {
          *elapsedMs += probeTimer->interval();
          if (isCarlaPortReachable(portToCheck)) {
            probeTimer->stop();
            probeTimer->deleteLater();

            setSimulationStatus("Running");
            updateEndpoint();
            discoverCarlaSimPids();
            refreshProcessList();
            launchSelectedDriverMode(rootPath, launchHost, portToCheck, scenarioToLaunch);
            return;
          }
          if (timeoutMs > 0 && *elapsedMs >= timeoutMs) {
            probeTimer->stop();
            probeTimer->deleteLater();
            setSimulationStatus("Idle");
            QMessageBox::warning(&window, "CARLA not reachable",
              QString("CARLA RPC did not become reachable at %1:%2 within %3 seconds.")
                .arg(launchHost).arg(portToCheck).arg(timeoutMs / 1000));
          }
        });
      probeTimer->start();
    };

    if (runtimeName == "localhost" || runtimeName == "Local") {
      if (!validateCarlaRoot()) {
        setSimulationStatus("Idle");
        return;
      }
      const QString rootPath = carla_root_path->text().trimmed();

      const LaunchableBinary launchable = findLaunchable(rootPath);
      if (launchable.path.isEmpty()) {
        QMessageBox::warning(&window, "CARLA binary not found",
          QString("No launchable binary found in:\n  %1\n\n"
                  "Expected CarlaUnreal.sh, CarlaUE5.sh, CarlaUE4.sh, "
                  "CarlaUnreal-Linux-Shipping, or a versioned sub-directory "
                  "(e.g. Carla-0.10.0/).")
              .arg(rootPath));
        setSimulationStatus("Idle");
        return;
      }
      const QString scriptPath = launchable.path;

      bool carlaAlreadyRunning = false;
      {
        // Portable (ss is Linux-only): a TCP connect to the RPC port.
        carlaAlreadyRunning = isCarlaPortReachable(launchPort);
      }

      qint64 launchDelayMs = 1500;
      if (carlaAlreadyRunning) {
        setSimulationStatus(QString("Running (attaching to existing CARLA on port %1)")
                              .arg(launchPort));
        launchDelayMs = 0;
      } else {
        QStringList modeArgs;

        if (launchable.clearEngineIni) {
          QFile::remove(QDir::homePath() +
                        "/.config/Epic/CarlaUnreal/Saved/Config/Linux/Engine.ini");
        }
        modeArgs << getSelectedLaunchArgs();

        modeArgs << QString("-carla-rpc-port=%1").arg(launchPort)
                 << QString("-carla-streaming-port=%1").arg(launchPort + 1);

        const QString cmd = QString("\"%1\" %2 >/tmp/carla_studio_launch.log 2>&1 & echo $!")
                              .arg(scriptPath)
                              .arg(modeArgs.join(' '));
        QProcess shell;
        shell.start("/bin/bash", QStringList() << "-lc" << cmd);
        if (!shell.waitForFinished(15000)) {
          shell.terminate();
          if (!shell.waitForFinished(1500)) {
            shell.kill();
            shell.waitForFinished(-1);
          }
        }
        const QString pidText = QString::fromLocal8Bit(shell.readAllStandardOutput()).trimmed();
        bool ok = false;
        const qint64 pid = pidText.toLongLong(&ok);
        if (ok) {
          rememberStartedPid(pid);

          QTimer::singleShot(30000, &window, [pid, &window, &setSimulationStatus]() {
            if (carla_studio_proc::pid_is_alive(pid)) return;
            QProcess tailProc;
            tailProc.start("/bin/bash", QStringList() << "-lc"
                << "tail -n 25 /tmp/carla_studio_launch.log 2>/dev/null");
            tailProc.waitForFinished(2000);
            const QString tail = QString::fromLocal8Bit(
                tailProc.readAllStandardOutput()).trimmed();

            setSimulationStatus("Idle");
            QMessageBox box(QMessageBox::Critical, "CARLA simulator crashed at startup",
                QString("Process %1 exited within 30 s of START.\n"
                        "Tail of /tmp/carla_studio_launch.log:").arg(pid),
                QMessageBox::Ok, &window);
            box.setDetailedText(tail.isEmpty() ? "(launch log empty)" : tail);
            box.exec();
          });
        }
      }

      if (launchDelayMs <= 0) {
        waitForCarlaReadyThenLaunch(rootPath, target, scenarioName, launchPort, 30000);
      } else {
        // Capture the handler's locals by value: this timer fires after the click handler
        // has returned, so reference captures would dangle (the port probe then polls garbage).
        QTimer::singleShot(launchDelayMs, &window,
            [&, rootPath, target, scenarioName, launchPort, waitForCarlaReadyThenLaunch]() {
        waitForCarlaReadyThenLaunch(rootPath, target, scenarioName, launchPort, 0);
        });
      }

      if (!optRenderOffscreen->isChecked()) {
        fitCarlaWindowToSafeSize();
      }
    } else if (runtimeName.startsWith("container") || runtimeName.startsWith("Docker")) {
      QSettings s;
      const QString image    = s.value("docker/image", "carlasim/carla:0.9.16").toString();
      const bool    gpuMode  = s.value("docker/gpu", true).toBool();
      const QString network  = s.value("docker/network", "host").toString();
      const QString extraArgs = s.value("docker/extra_args", "").toString();
      const QString cName    = s.value("docker/container_name", "carla-studio-sim").toString();

      QStringList args;
      args << "run" << "-d" << "--rm";
      if (gpuMode) args << "--gpus" << "all";
      args << QString("--network=%1").arg(network);
      const QByteArray displayEnv = qgetenv("DISPLAY");
      if (!displayEnv.isEmpty()) {
        args << "-e" << QString("DISPLAY=%1").arg(QString::fromLocal8Bit(displayEnv));
        args << "-v" << "/tmp/.X11-unix:/tmp/.X11-unix";
      }
      if (network != "host") {
        args << "-p" << QString("%1:%1").arg(launchPort);
      }
      args << "--name" << cName;
      const QStringList extraParts = QProcess::splitCommand(extraArgs);
      args << extraParts;
      args << image;
      args << "/bin/bash" << "-lc"
           << QString("if [ -f ./CarlaUnreal.sh ]; then ./CarlaUnreal.sh %1 -carla-world-port=%2; "
                      "elif [ -f ./CarlaUE5.sh ]; then ./CarlaUE5.sh %1 -carla-world-port=%2; "
                      "else ./CarlaUE4.sh %1 -carla-world-port=%2; fi")
                .arg(getSelectedLaunchArgs().join(' '))
                .arg(launchPort);

      QProcess docker;
      docker.start("docker", args);
      docker.waitForFinished(20000);
      if (docker.exitStatus() != QProcess::NormalExit || docker.exitCode() != 0) {
        const QString err = QString::fromLocal8Bit(docker.readAllStandardError()).trimmed();
        QMessageBox::warning(&window, "Docker launch failed",
          QString("docker run exited %1.\n\n%2\n\nCheck Cfg → Docker Settings.")
            .arg(docker.exitCode()).arg(err));
        setSimulationStatus("Idle");
        return;
      }
      g_dockerContainerId = QString::fromLocal8Bit(docker.readAllStandardOutput()).trimmed();
      const QString shortId = g_dockerContainerId.left(12);
      QFile log("/tmp/carla_studio_launch.log");
      if (log.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream(&log) << "docker run -> " << g_dockerContainerId << "\n";
      }
      setSimulationStatus(QString("Initializing (docker %1)").arg(shortId));
      waitForCarlaReadyThenLaunch(carla_root_path->text().trimmed(), target, scenarioName, launchPort, 0);
    } else {
      // Remote runtime: SSH-launch CARLA on the remote host if it is not already
      // reachable, then poll until the RPC port answers (up to 120 s).
      // Reuses the same launch logic as `carla-studio start --remote-host …`.
      setSimulationStatus(QString("Launching remote CARLA at %1:%2…").arg(target).arg(launchPort));
      refreshProcessList();

      if (!isCarlaPortReachable(launchPort)) {
        // Build the argument list for `carla-studio start`.
        // Remote launches should not blindly forward the local CARLA root path.
        // Use an explicit remote-root override only when the user configured it.
        const QString remoteRootOverride =
          QSettings().value("runtime/remote_carla_root").toString().trimmed();
        QStringList startArgs;
        startArgs << QStringLiteral("start")
                  << QStringLiteral("--remote-host") << target
                  << QStringLiteral("--port")         << QString::number(launchPort);
        const QString defaultRes = QSettings().value("render/default_resolution", "3840x2160").toString().trimmed();
        const QString defaultQuality = QSettings().value("render/default_quality", "ultra").toString().trimmed().toLower();
        if (!defaultRes.isEmpty())
          startArgs << QStringLiteral("--res") << defaultRes;
        if (defaultQuality == "low" || defaultQuality == "medium"
            || defaultQuality == "high" || defaultQuality == "ultra") {
          startArgs << QStringLiteral("--quality") << defaultQuality;
        }
        if (!remoteRuntimeUser.isEmpty())
          startArgs << QStringLiteral("--remote-user") << remoteRuntimeUser;
        if (!remoteRuntimePass.isEmpty())
          startArgs << QStringLiteral("--remote-pass") << remoteRuntimePass;
        if (!remoteRuntimeBindAddress.isEmpty())
          startArgs << QStringLiteral("--remote-bind-address") << remoteRuntimeBindAddress;
        if (!remoteRootOverride.isEmpty())
          startArgs << QStringLiteral("--directory") << remoteRootOverride;
        // Run built-in start command from the current runtime selection and
        // keep process lifecycle managed so launch failures are not silent.
        auto *remoteStartProc = new QProcess(&window);
        remoteStartProc->setProgram(QCoreApplication::applicationFilePath());
        remoteStartProc->setArguments(startArgs);
        remoteStartProc->setProcessChannelMode(QProcess::MergedChannels);
        QObject::connect(remoteStartProc,
          QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
          &window, [remoteStartProc](int, QProcess::ExitStatus) {
            const QString out = QString::fromLocal8Bit(remoteStartProc->readAllStandardOutput()).trimmed();
            if (!out.isEmpty()) fprintf(stderr, "%s\n", out.toUtf8().constData());
            remoteStartProc->deleteLater();
          });
        remoteStartProc->start();
        setSimulationStatus(QString("Waiting for remote CARLA at %1:%2…").arg(target).arg(launchPort));
      }

      waitForCarlaReadyThenLaunch("", target, scenarioName, launchPort, 120000);
    }
  });

  enum class InstallerMode { InstallSdk, InstallAdditionalMaps };

  struct ReleaseAsset {
    QString name;
    QString downloadUrl;
    qint64  size = 0;
  };
  struct ReleaseInfo {
    QString tag;
    QString name;
    QString publishedAt;
    QString body;
    QList<ReleaseAsset> assets;
  };
  static QList<ReleaseInfo> g_cachedReleases;

  auto detectInstalledCarlaVersion = [&]() -> QString {
    const QString root = carla_root_path->text().trimmed();
    if (root.isEmpty() || !rootConfiguredOk) return QString();
    const QStringList probes = {root + "/VERSION", root + "/version.txt"};
    for (const QString &p : probes) {
      QFile f(p);
      if (f.open(QIODevice::ReadOnly)) {
        const QString v = QString::fromLocal8Bit(f.readLine()).trimmed();
        if (!v.isEmpty()) return v;
      }
    }
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    return QString::fromLatin1(carla::version());
#else
    return QString();
#endif
  };

  auto fetchCarlaReleases = [&](QPlainTextEdit *log) -> bool {
    if (!g_cachedReleases.isEmpty()) {
      if (log) log->appendPlainText("Using cached release list.");
      return true;
    }
    if (log) log->appendPlainText("Fetching CARLA release index from GitHub…");
    QStringList args;
    args << "-fsSL"
         << "-H" << "Accept: application/vnd.github+json";
    const QString gh_token = carla_studio::integrations::auth::github_token();
    if (!gh_token.isEmpty()) {
      args << "-H" << QStringLiteral("Authorization: Bearer %1").arg(gh_token);
    }
    args << "https://api.github.com/repos/carla-simulator/carla/releases?per_page=60";
    QProcess curl;
    curl.start("curl", args);
    if (!curl.waitForFinished(20000)) {
      curl.kill();
      curl.waitForFinished(1500);
      if (log) log->appendPlainText("✗ Release fetch timed out.");
      return false;
    }
    if (curl.exitStatus() != QProcess::NormalExit || curl.exitCode() != 0) {
      if (log) log->appendPlainText(QString("✗ Release fetch failed (exit=%1). %2")
                                      .arg(curl.exitCode())
                                      .arg(QString::fromLocal8Bit(curl.readAllStandardError())));
      return false;
    }
    QJsonParseError err;
    const auto doc = QJsonDocument::fromJson(curl.readAllStandardOutput(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray()) {
      if (log) log->appendPlainText(QString("✗ Release JSON parse failed: %1").arg(err.errorString()));
      return false;
    }
    g_cachedReleases.clear();
    for (const QJsonValue &v : doc.array()) {
      if (!v.isObject()) continue;
      const auto o = v.toObject();
      ReleaseInfo r;
      r.tag         = o.value("tag_name").toString();
      r.name        = o.value("name").toString();
      if (r.name.isEmpty()) r.name = r.tag;
      r.publishedAt = o.value("published_at").toString().left(10);
      r.body        = o.value("body").toString();
      for (const QJsonValue &av : o.value("assets").toArray()) {
        if (!av.isObject()) continue;
        const auto ao = av.toObject();
        ReleaseAsset a;
        a.name        = ao.value("name").toString();
        a.downloadUrl = ao.value("browser_download_url").toString();
        a.size        = qint64(ao.value("size").toDouble());
        if (!a.downloadUrl.isEmpty()) r.assets.append(a);
      }
      QSet<QString> seen;
      for (const auto &a : r.assets) seen.insert(a.name.toLower());
      static const QRegularExpression kMdLink(
        QStringLiteral("\\[([^\\]]+)\\]\\(([^)\\s]+)\\)"));
      auto linkIt = kMdLink.globalMatch(r.body);
      while (linkIt.hasNext()) {
        auto m = linkIt.next();
        const QString name = m.captured(1).trimmed();
        const QString url  = m.captured(2).trimmed();
        const QString lower = name.toLower();
        const bool archiveLike =
          lower.endsWith(".tar.gz") || lower.endsWith(".tgz") ||
          lower.endsWith(".zip")    || lower.endsWith(".tar.xz");
        if (!archiveLike) continue;
        if (seen.contains(lower)) continue;
        seen.insert(lower);
        ReleaseAsset a;
        a.name = name;
        a.downloadUrl = url;
        a.size = 0;
        r.assets.append(a);
      }
      if (!r.tag.isEmpty()) g_cachedReleases.append(r);
    }
    if (log) log->appendPlainText(QString("✓ Found %1 releases.").arg(g_cachedReleases.size()));
    return !g_cachedReleases.isEmpty();
  };

  auto pickAssetForMode = [&](const ReleaseInfo &r, InstallerMode mode) -> ReleaseAsset {
    const bool wantMaps = (mode == InstallerMode::InstallAdditionalMaps);
#if defined(Q_OS_WIN)
    const QString nativeExt = QStringLiteral(".zip");
    const QString otherExt  = QStringLiteral(".tar.gz");
#else
    const QString nativeExt = QStringLiteral(".tar.gz");
    const QString otherExt  = QStringLiteral(".zip");
#endif
    auto nameMatchesMode = [&](const QString &lower) -> bool {
      if (wantMaps) {
        if (lower.startsWith("additionalmaps")) return true;
        static const QRegularExpression kTown(
          QStringLiteral("^town\\d+_.*"));
        return kTown.match(lower).hasMatch();
      }
      return lower.startsWith("carla_") && !lower.startsWith("additionalmaps");
    };
    for (const auto &a : r.assets) {
      const QString lower = a.name.toLower();
      if (nameMatchesMode(lower) && lower.endsWith(nativeExt)) return a;
    }
    for (const auto &a : r.assets) {
      const QString lower = a.name.toLower();
      if (nameMatchesMode(lower) && lower.endsWith(otherExt)) return a;
    }
    return {};
  };

  auto isSourceBuild = [&]() -> bool {
    const QString root = carla_root_path->text().trimmed();
    if (root.isEmpty()) return false;
    return QFileInfo(root + "/Unreal/CarlaUnreal/Source").isDir()
        || QFileInfo(root + "/Unreal/CarlaUE4/Source").isDir()
        || QFileInfo(root + "/Unreal/CarlaUE5/Source").isDir();
  };

  std::function<void(InstallerMode)> openInstallerDialog;
  std::function<void()> switchToScenarioBuilderTab;
  std::function<void()> openCleanupDialog;
  std::function<void()> openDockerSettingsDialog;
  openInstallerDialog = [&](InstallerMode mode) {
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle(mode == InstallerMode::InstallSdk
                          ? "CARLA · Setup Wizard"
                          : "CARLA · Load Additional Maps");
    dlg->resize(720, 560);
    QVBoxLayout *root = new QVBoxLayout(dlg);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    QLabel *intro = new QLabel();
    intro->setWordWrap(true);
    if (mode == InstallerMode::InstallSdk) {
      intro->setText(
        "<b>Install CARLA</b><br>"
        "Pick a release below and choose where to extract it. The Studio will "
        "point <code>CARLA_ROOT</code> at the chosen directory after a "
        "successful install. Click <i>Show changelog</i> to view release "
        "notes before you commit to a download.");
    } else {
      const QString detectedVer = detectInstalledCarlaVersion();
      intro->setText(QString(
        "<b>Load Additional Maps</b><br>"
        "Detected CARLA version in <code>%1</code>: <b>%2</b>. The matching "
        "<code>AdditionalMaps_%2.tar.gz</code> asset (when available) will "
        "be extracted on top of your existing root, exactly as the "
        "<a href='https://carla.readthedocs.io/en/latest/tuto_M_add_map_source/#map-ingestion'>"
        "map ingestion docs</a> describe.%3")
        .arg(carla_root_path->text().trimmed().toHtmlEscaped(),
             detectedVer.isEmpty() ? "unknown" : detectedVer.toHtmlEscaped(),
             isSourceBuild()
               ? "<br><span style='color:#B26A00;'>This looks like a "
                 "source build - for non-stock maps you may also need to "
                 "follow the digestion / cooking steps in the docs.</span>"
               : ""));
    }
    intro->setTextInteractionFlags(Qt::TextBrowserInteraction);
    intro->setOpenExternalLinks(true);
    root->addWidget(intro);

    QHBoxLayout *targetRow = new QHBoxLayout();
    QLineEdit *targetPath = new QLineEdit();
    if (mode == InstallerMode::InstallSdk) {
      targetPath->setPlaceholderText("/path/to/install/CARLA_<version>");
      const QString fallback = QDir::homePath() + "/carla";
      targetPath->setText(fallback);
    } else {
      targetPath->setText(carla_root_path->text().trimmed());
      targetPath->setReadOnly(true);
    }
    QPushButton *browseBtn = new QPushButton("Browse…");
    QObject::connect(browseBtn, &QPushButton::clicked, dlg, [=]() {
      const QString chosen = QFileDialog::getExistingDirectory(
        dlg, "Choose CARLA install directory", targetPath->text());
      if (!chosen.isEmpty()) targetPath->setText(chosen);
    });
    targetRow->addWidget(new QLabel(mode == InstallerMode::InstallSdk
                                      ? "Install to:"
                                      : "Target root:"));
    targetRow->addWidget(targetPath, 1);
    if (mode == InstallerMode::InstallSdk) targetRow->addWidget(browseBtn);
    root->addLayout(targetRow);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, dlg);
    QListWidget *releasesList = new QListWidget(splitter);
    releasesList->setMinimumWidth(200);
    QTextBrowser *changelogView = new QTextBrowser(splitter);
    changelogView->setOpenExternalLinks(true);
    changelogView->setPlaceholderText("Select a release to view its changelog.");
    splitter->addWidget(releasesList);
    splitter->addWidget(changelogView);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    root->addWidget(splitter, 1);

    QPlainTextEdit *log = new QPlainTextEdit(dlg);
    log->setReadOnly(true);
    log->setMaximumBlockCount(2000);
    log->setMaximumHeight(140);
    log->setStyleSheet("QPlainTextEdit { font-family: monospace; font-size: 9pt; }");
    root->addWidget(log);

    QHBoxLayout *btn_row = new QHBoxLayout();
    QPushButton *refreshBtn  = new QPushButton("Refresh list");
    QPushButton *changelogBtn = new QPushButton("Show changelog");
    QPushButton *installBtn  = new QPushButton(mode == InstallerMode::InstallSdk
                                                 ? "Download && Install"
                                                 : "Download && Extract maps");
    installBtn->setEnabled(false);
    QPushButton *manageMapsBtn = nullptr;
    if (mode == InstallerMode::InstallAdditionalMaps) {
      manageMapsBtn = new QPushButton("Manage installed maps…");
      manageMapsBtn->setToolTip(
        "Switch to the Scenario Builder tab - its Map Browser lists every "
        "map currently in the running CARLA, with Load / Reload buttons.");
    }
    QPushButton *closeBtn    = new QPushButton("Close");
    QPushButton *cleanupBtn  = new QPushButton(QStringLiteral("🗑"));
    cleanupBtn->setToolTip("Cleanup / Uninstall - delete installed CARLA, "
                            "maps, Docker images, app caches, or PythonAPI "
                            "eggs (preview before delete).");
    cleanupBtn->setFixedWidth(36);
    QObject::connect(cleanupBtn, &QPushButton::clicked, dlg,
                      [&]() { openCleanupDialog(); });
    btn_row->addWidget(refreshBtn);
    btn_row->addWidget(changelogBtn);
    if (manageMapsBtn) btn_row->addWidget(manageMapsBtn);
    btn_row->addStretch();
    btn_row->addWidget(installBtn);
    btn_row->addWidget(cleanupBtn);
    btn_row->addWidget(closeBtn);
    root->addLayout(btn_row);
    QObject::connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::close);
    if (manageMapsBtn) {
      QObject::connect(manageMapsBtn, &QPushButton::clicked, dlg, [&, dlg]() {
        if (switchToScenarioBuilderTab) switchToScenarioBuilderTab();
        QTimer::singleShot(0, dlg, &QDialog::close);
      });
    }

    auto repopulateList = [=, &pickAssetForMode, &detectInstalledCarlaVersion]() {
      releasesList->clear();
      const QString detected = detectInstalledCarlaVersion();
      for (int i = 0; i < g_cachedReleases.size(); ++i) {
        const ReleaseInfo &r = g_cachedReleases[i];
        const ReleaseAsset a = pickAssetForMode(r, mode);
        const QString tagPretty = (r.tag.startsWith('v') || r.tag.startsWith('V'))
                                    ? r.tag
                                    : ("v" + r.tag);
        QString label = QString("%1  (%2)").arg(r.publishedAt, tagPretty);
        bool hasMaps = true;
        if (mode == InstallerMode::InstallAdditionalMaps && a.downloadUrl.isEmpty()) {
          label += "   - no AdditionalMaps archive found in release";
          hasMaps = false;
        }
        if (!detected.isEmpty() && r.tag.contains(detected)) {
          label = "▶ " + label + "   ← installed";
        }
        QListWidgetItem *item = new QListWidgetItem(label, releasesList);
        item->setData(Qt::UserRole, i);
        if (!hasMaps) {
          item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
          item->setForeground(Qt::gray);
        }
      }
      if (mode == InstallerMode::InstallAdditionalMaps && !detected.isEmpty()) {
        for (int i = 0; i < releasesList->count(); ++i) {
          if (releasesList->item(i)->text().contains("← installed")) {
            releasesList->setCurrentRow(i);
            break;
          }
        }
      }
    };

    auto refreshAction = [=, &fetchCarlaReleases]() {
      installBtn->setEnabled(false);
      refreshBtn->setEnabled(false);
      log->appendPlainText("");
      const bool ok = fetchCarlaReleases(log);
      refreshBtn->setEnabled(true);
      if (ok) repopulateList();
    };
    QObject::connect(refreshBtn, &QPushButton::clicked, dlg, refreshAction);

    QObject::connect(releasesList, &QListWidget::currentItemChanged, dlg,
      [=](QListWidgetItem *cur, QListWidgetItem *) {
        installBtn->setEnabled(cur != nullptr);
        if (!cur) return;
        const int idx = cur->data(Qt::UserRole).toInt();
        if (idx < 0 || idx >= g_cachedReleases.size()) return;
        const ReleaseInfo &r = g_cachedReleases[idx];
        QString html = QString("<h3>%1</h3><p><i>Published %2</i></p>")
                         .arg(r.name.toHtmlEscaped(), r.publishedAt.toHtmlEscaped());
        QString body = r.body.toHtmlEscaped()
                          .replace("\n", "<br>")
                          .replace("**", "");
        html += "<div>" + body + "</div>";
        if (!r.assets.isEmpty()) {
          html += "<h4>Assets</h4><ul>";
          for (const auto &a : r.assets) {
            html += QString("<li>%1 (%2 MB)</li>")
                      .arg(a.name.toHtmlEscaped())
                      .arg(QString::number(static_cast<double>(a.size) / 1024.0 / 1024.0, 'f', 1));
          }
          html += "</ul>";
        }
        changelogView->setHtml(html);
      });

    QObject::connect(changelogBtn, &QPushButton::clicked, dlg, [=]() {
      QListWidgetItem *cur = releasesList->currentItem();
      if (!cur) return;
      const int idx = cur->data(Qt::UserRole).toInt();
      if (idx < 0 || idx >= g_cachedReleases.size()) return;
      QMessageBox::information(dlg, g_cachedReleases[idx].name,
                               g_cachedReleases[idx].body);
    });

    auto promptAddCarlaRootToShellRc = [dlg, log](const QString &rootPath) {
      const QString home = QDir::homePath();
      const QString shell = QString::fromLocal8Bit(qgetenv("SHELL"));
      QString rc = home + "/.bashrc";
      QString rcLabel = "~/.bashrc";
      if (shell.contains("zsh")) { rc = home + "/.zshrc"; rcLabel = "~/.zshrc"; }
      else if (shell.contains("fish")) { rc = home + "/.config/fish/config.fish"; rcLabel = "~/.config/fish/config.fish"; }
      const auto reply = QMessageBox::question(
        dlg,
        "Add CARLA_ROOT to your shell?",
        QString("Append <code>export CARLA_ROOT=%1</code> to <b>%2</b>?<br><br>"
                "Adds the line idempotently - if CARLA_ROOT is already set in "
                "the file, the value is updated in place.")
          .arg(rootPath.toHtmlEscaped(), rcLabel),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::Yes);
      if (reply != QMessageBox::Yes) return;
      QFile f(rc);
      QString existing;
      if (f.exists() && f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        existing = QString::fromLocal8Bit(f.readAll());
        f.close();
      }
      const QString useExport = rc.endsWith("config.fish")
        ? QString("set -gx CARLA_ROOT %1").arg(rootPath)
        : QString("export CARLA_ROOT=\"%1\"").arg(rootPath);
      QRegularExpression re(rc.endsWith("config.fish")
        ? "^[ \\t]*set[ \\t]+-gx[ \\t]+CARLA_ROOT[ \\t].*$"
        : "^[ \\t]*export[ \\t]+CARLA_ROOT=.*$",
        QRegularExpression::MultilineOption);
      QString updated;
      if (re.match(existing).hasMatch()) {
        updated = existing;
        updated.replace(re, useExport);
      } else {
        updated = existing;
        if (!updated.isEmpty() && !updated.endsWith('\n')) updated += '\n';
        updated += "\n# Added by CARLA Studio\n" + useExport + "\n";
      }
      QDir().mkpath(QFileInfo(rc).absolutePath());
      if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        log->appendPlainText(QString("✗ Could not write %1").arg(rcLabel));
        return;
      }
      f.write(updated.toLocal8Bit());
      f.close();
      log->appendPlainText(QString("✓ Wrote CARLA_ROOT into %1 (open a new shell to pick it up).")
                             .arg(rcLabel));
    };

    auto isExtractedCarlaInstall = [](const QString &dir) -> bool {
      if (dir.isEmpty() || !QDir(dir).exists()) return false;
      static const QStringList markers = {
        "CarlaUE4.sh", "CarlaUE5.sh", "CarlaUnreal.sh",
        "LinuxNoEditor/CarlaUE4.sh", "PythonAPI", "Engine"
      };
      for (const QString &m : markers) {
        if (QFileInfo::exists(dir + "/" + m)) return true;
      }
      return false;
    };

    QObject::connect(installBtn, &QPushButton::clicked, dlg,
      [=, &validateCarlaRoot, &populateScenarios]() {
        QListWidgetItem *cur = releasesList->currentItem();
        if (!cur) return;
        const int idx = cur->data(Qt::UserRole).toInt();
        if (idx < 0 || idx >= g_cachedReleases.size()) return;
        const ReleaseInfo r = g_cachedReleases[idx];
        const ReleaseAsset asset = pickAssetForMode(r, mode);
        if (asset.downloadUrl.isEmpty()) {
          QMessageBox::warning(dlg, "No matching asset",
                               QString("Release %1 has no %2 tarball published.")
                                 .arg(r.tag, mode == InstallerMode::InstallSdk
                                               ? "CARLA install" : "AdditionalMaps"));
          return;
        }

        const QString target = targetPath->text().trimmed();
        if (target.isEmpty()) {
          QMessageBox::warning(dlg, "No target path",
                               "Please choose where to install / extract.");
          return;
        }
        QDir().mkpath(target);
        const QString tarPath = target + "/" + asset.name;
        const QString plannedExtractDir = (mode == InstallerMode::InstallSdk)
                                            ? QString("%1/CARLA_%2").arg(target, r.tag)
                                            : target;

        if (mode == InstallerMode::InstallSdk
            && isExtractedCarlaInstall(plannedExtractDir)) {
          const auto pick = QMessageBox::question(
            dlg,
            "Existing install found",
            QString("<b>%1</b> already contains an extracted CARLA install.<br><br>"
                    "<b>Yes</b> - point CARLA_ROOT at it (no download).<br>"
                    "<b>No</b> - re-download and overwrite.<br>"
                    "<b>Cancel</b> - abort.").arg(plannedExtractDir.toHtmlEscaped()),
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
            QMessageBox::Yes);
          if (pick == QMessageBox::Cancel) return;
          if (pick == QMessageBox::Yes) {
            log->appendPlainText(QString("→ Reusing existing install at %1").arg(plannedExtractDir));
            carla_root_path->setText(plannedExtractDir);
            qputenv("CARLA_ROOT", plannedExtractDir.toLocal8Bit());
            validateCarlaRoot();
            populateScenarios();
            log->appendPlainText("✓ CARLA configured. You can now START the simulator.");
            promptAddCarlaRootToShellRc(plannedExtractDir);
            return;
          }
        }

        installBtn->setEnabled(false);
        refreshBtn->setEnabled(false);
        log->appendPlainText("");
        log->appendPlainText(QString("→ Downloading %1 (%2 MB)…")
                               .arg(asset.name)
                               .arg(QString::number(static_cast<double>(asset.size) / 1024.0 / 1024.0, 'f', 1)));

        QProcess *dl = new QProcess(dlg);
        dl->setProcessChannelMode(QProcess::MergedChannels);
        QObject::connect(dl, &QProcess::readyReadStandardOutput, dlg, [dl, log]() {
          const QByteArray chunk = dl->readAllStandardOutput();
          if (!chunk.isEmpty()) log->appendPlainText(QString::fromLocal8Bit(chunk).trimmed());
        });
        QObject::connect(dl,
          QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), dlg,
          [=, &validateCarlaRoot, &populateScenarios](int ec, QProcess::ExitStatus es) {
            dl->deleteLater();
            if (es != QProcess::NormalExit || ec != 0) {
              log->appendPlainText(QString("✗ Download failed (exit=%1).").arg(ec));
              installBtn->setEnabled(true);
              refreshBtn->setEnabled(true);
              return;
            }
            log->appendPlainText("✓ Download complete. Extracting…");

            const QString extractDir = (mode == InstallerMode::InstallSdk)
                                         ? QString("%1/CARLA_%2").arg(target, r.tag)
                                         : target;
            QDir().mkpath(extractDir);
            QProcess *tar = new QProcess(dlg);
            tar->setProcessChannelMode(QProcess::MergedChannels);
            QObject::connect(tar, &QProcess::readyReadStandardOutput, dlg, [tar, log]() {
              const QByteArray chunk = tar->readAllStandardOutput();
              if (!chunk.isEmpty()) log->appendPlainText(QString::fromLocal8Bit(chunk).trimmed());
            });
            QObject::connect(tar,
              QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), dlg,
              [=, &validateCarlaRoot, &populateScenarios](int tec, QProcess::ExitStatus tes) {
                tar->deleteLater();
                if (tes != QProcess::NormalExit || tec != 0) {
                  log->appendPlainText(QString("✗ Extract failed (exit=%1).").arg(tec));
                  installBtn->setEnabled(true);
                  refreshBtn->setEnabled(true);
                  return;
                }
                log->appendPlainText("✓ Extract complete.");
                QFile::remove(tarPath);

                if (mode == InstallerMode::InstallSdk) {
                  log->appendPlainText(QString("→ Pointing CARLA_ROOT at %1").arg(extractDir));
                  carla_root_path->setText(extractDir);
                  qputenv("CARLA_ROOT", extractDir.toLocal8Bit());
                  validateCarlaRoot();
                  populateScenarios();
                  log->appendPlainText("✓ CARLA configured. You can now START the simulator.");
                  promptAddCarlaRootToShellRc(extractDir);
                } else {
                  populateScenarios();
                  log->appendPlainText("✓ Maps installed. Refreshed scenario list.");
                }
                installBtn->setEnabled(true);
                refreshBtn->setEnabled(true);
              });
            tar->start("tar", QStringList() << "-xzf" << tarPath << "-C" << extractDir);
          });
        dl->start("curl", QStringList()
          << "-L" << "--fail" << "--progress-bar"
          << "-o" << tarPath
          << asset.downloadUrl);
      });

    refreshAction();
    dlg->show();
    dlg->raise();
  };

  struct CommunityMapEntry {
    const char *key;
    const char *name;
    const char *summary;
    const char *source;
    const char *gitUrl;
    bool useLfs;
    bool recurseSubmodules;
    const char *srcSubdir;
    const char *destSubdir;
    const char *compatNote;
    const char *postInstall;
  };

  static const std::array<CommunityMapEntry, 2> kCommunityMaps = {{
    { "mcity",
      "Mcity Digital Twin",
      "Digital twin of the University of Michigan Mcity test facility "
      "(200-acre AV proving ground). Ships a full Unreal asset pack "
      "(McityMap_Main.umap) plus an OpenDRIVE (.xodr) counterpart.",
      "https://github.com/mcity/mcity-digital-twin",
      "https://github.com/mcity/mcity-digital-twin.git",
       true,
       false,
      "CARLA/packaged_version/linux",
      "CarlaUE4/Content/McityMap",
      "CARLA 0.9.12+ (UE4.26) - not formally verified against 0.10.0",
      "Then edit CarlaUE4/Config/DefaultGame.ini and add, under\n"
      "[/Script/UnrealEd.ProjectPackagingSettings]:\n"
      "  +MapsToCook=(FilePath=\"/Game/McityMap/Maps/McityMap_Main\")\n"
      "  +DirectoriesToAlwaysCook=(Path=\"McityMap\")\n\n"
      "Then spawn the map via:\n"
      "  python PythonAPI/examples/load_mcity_digital_twin.py"
    },
    { "apollo-hd",
      "Apollo HD Maps (Town01-05)",
      "HD-Map overlays (in Apollo bin/txt format) for the stock CARLA "
      "towns 1 through 5. Useful if you're running Baidu Apollo with "
      "CARLA as the sim backend - not a standalone CARLA world.",
      "https://github.com/MaisJamal/Carla_apollo_maps",
      "https://github.com/MaisJamal/Carla_apollo_maps.git",
       false,
       false,
      ".",
      "CommunityMaps/Apollo",
      "CARLA 0.9.10+ stock towns - Apollo-specific",
      "Point your Apollo stack at:\n"
      "  <CARLA_ROOT>/CommunityMaps/Apollo/<Town>/\n"
      "Each Town folder contains base_map.bin, routing_map.bin, and "
      "sim_map.bin alongside the raw txt sources."
    }
  }};

  std::function<void()> openCommunityMapsDialog;
  openCommunityMapsDialog = [&]() {
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle("CARLA · Community Maps");
    dlg->resize(760, 580);
    QVBoxLayout *root = new QVBoxLayout(dlg);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    QLabel *intro = new QLabel(
      "<b>Community Maps</b><br>"
      "A short catalogue of well-known third-party CARLA maps that ship as "
      "downloadable asset packs. The app will clone the source repository "
      "and copy the map folder into your <code>CARLA_ROOT</code>. Any "
      "residual manual steps (DefaultGame.ini edits, cook scripts) are "
      "surfaced in the log pane - the app will not edit engine configs.");
    intro->setWordWrap(true);
    intro->setTextInteractionFlags(Qt::TextBrowserInteraction);
    intro->setOpenExternalLinks(true);
    root->addWidget(intro);

    QHBoxLayout *targetRow = new QHBoxLayout();
    QLineEdit *targetPath = new QLineEdit();
    targetPath->setText(carla_root_path->text().trimmed());
    targetPath->setReadOnly(true);
    targetRow->addWidget(new QLabel("Target root:"));
    targetRow->addWidget(targetPath, 1);
    root->addLayout(targetRow);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, dlg);
    QListWidget *mapsList = new QListWidget();
    splitter->addWidget(mapsList);

    QTextBrowser *detailView = new QTextBrowser();
    detailView->setOpenExternalLinks(true);
    splitter->addWidget(detailView);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    root->addWidget(splitter, 1);

    QPlainTextEdit *log = new QPlainTextEdit();
    log->setReadOnly(true);
    log->setMaximumBlockCount(500);
    log->setPlaceholderText("Install log will appear here.");
    log->setMaximumHeight(140);
    root->addWidget(log);

    QHBoxLayout *btn_row = new QHBoxLayout();
    QPushButton *openSourceBtn = new QPushButton("Open source page");
    QPushButton *installBtn    = new QPushButton("Clone & Install");
    QPushButton *closeBtn      = new QPushButton("Close");
    btn_row->addWidget(openSourceBtn);
    btn_row->addStretch(1);
    btn_row->addWidget(installBtn);
    btn_row->addWidget(closeBtn);
    root->addLayout(btn_row);
    QObject::connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::close);

    for (const auto &e : kCommunityMaps) {
      auto *item = new QListWidgetItem(QString::fromUtf8(e.name));
      item->setData(Qt::UserRole, QString::fromUtf8(e.key));
      mapsList->addItem(item);
    }

    auto findEntry = [](const QString &key) -> const CommunityMapEntry * {
      for (const auto &e : kCommunityMaps) {
        if (QString::fromUtf8(e.key) == key) return &e;
      }
      return nullptr;
    };

    auto renderDetail = [&](const CommunityMapEntry *e) {
      if (!e) { detailView->clear(); return; }
      const QString html = QString(
        "<h3>%1</h3>"
        "<p>%2</p>"
        "<p><b>Source:</b> <a href=\"%3\">%3</a></p>"
        "<p><b>Git clone:</b> <code>%4</code>%5</p>"
        "<p><b>Target:</b> <code>&lt;CARLA_ROOT&gt;/%6</code></p>"
        "<p><b>Compatibility:</b> %7</p>"
        "<hr>"
        "<p><b>After Clone &amp; Install, manual steps:</b></p>"
        "<pre>%8</pre>")
        .arg(QString::fromUtf8(e->name).toHtmlEscaped(),
             QString::fromUtf8(e->summary).toHtmlEscaped(),
             QString::fromUtf8(e->source),
             QString::fromUtf8(e->gitUrl).toHtmlEscaped(),
             e->useLfs ? QStringLiteral(" <i>(requires git-lfs)</i>") : QString(),
             QString::fromUtf8(e->destSubdir).toHtmlEscaped(),
             QString::fromUtf8(e->compatNote).toHtmlEscaped(),
             QString::fromUtf8(e->postInstall).toHtmlEscaped());
      detailView->setHtml(html);
    };

    QObject::connect(mapsList, &QListWidget::currentRowChanged, dlg,
      [&, findEntry, renderDetail](int r) {
        if (r < 0) return;
        renderDetail(findEntry(mapsList->item(r)->data(Qt::UserRole).toString()));
      });
    mapsList->setCurrentRow(0);

    QObject::connect(openSourceBtn, &QPushButton::clicked, dlg,
      [&, findEntry]() {
        QListWidgetItem *it = mapsList->currentItem();
        if (!it) return;
        const CommunityMapEntry *e = findEntry(it->data(Qt::UserRole).toString());
        if (e) QDesktopServices::openUrl(QUrl(QString::fromUtf8(e->source)));
      });

    QObject::connect(installBtn, &QPushButton::clicked, dlg,
      [&, findEntry]() {
        QListWidgetItem *it = mapsList->currentItem();
        if (!it) return;
        const CommunityMapEntry *e = findEntry(it->data(Qt::UserRole).toString());
        if (!e) return;

        const QString carla_root = targetPath->text().trimmed();
        if (carla_root.isEmpty() || !QDir(carla_root).exists()) {
          log->appendPlainText("✗ CARLA_ROOT is not configured - install CARLA first.");
          return;
        }

        const QString tmpBase = QDir::tempPath() + "/carla-studio-community-maps";
        QDir().mkpath(tmpBase);
        const QString workDir = tmpBase + "/" + QString::fromUtf8(e->key);
        QDir(workDir).removeRecursively();

        installBtn->setEnabled(false);
        log->clear();
        log->appendPlainText(QString("→ Cloning %1 …").arg(QString::fromUtf8(e->gitUrl)));

        auto *git = new QProcess(dlg);
        git->setProcessChannelMode(QProcess::MergedChannels);
        QObject::connect(git, &QProcess::readyReadStandardOutput, dlg, [git, log]() {
          log->appendPlainText(QString::fromUtf8(git->readAllStandardOutput()).trimmed());
        });
        QObject::connect(git, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), dlg,
          [=, &window, destKey = QString::fromUtf8(e->key),
           useLfs = e->useLfs, srcSub = QString::fromUtf8(e->srcSubdir),
           destSub = QString::fromUtf8(e->destSubdir),
           postInstall = QString::fromUtf8(e->postInstall)](int rc, QProcess::ExitStatus) {
            Q_UNUSED(&window);
            Q_UNUSED(destKey);
            if (rc != 0) {
              log->appendPlainText(QString("✗ git clone failed (rc=%1). Is git installed and can you reach GitHub?").arg(rc));
              installBtn->setEnabled(true);
              return;
            }
            log->appendPlainText("✓ Cloned.");

            auto runCopyAndHints = [=]() {
              const QString src = workDir + "/" + srcSub;
              const QString dst = carla_root + "/" + destSub;
              if (!QFileInfo(src).exists()) {
                log->appendPlainText(QString("✗ Expected source folder %1 not in clone.").arg(src));
                installBtn->setEnabled(true);
                return;
              }
              QDir().mkpath(QFileInfo(dst).absolutePath());
              log->appendPlainText(QString("→ Copying %1 → %2 …").arg(src, dst));
              auto *cp = new QProcess(dlg);
              cp->setProcessChannelMode(QProcess::MergedChannels);
              QObject::connect(cp, &QProcess::readyReadStandardOutput, dlg, [cp, log]() {
                log->appendPlainText(QString::fromUtf8(cp->readAllStandardOutput()).trimmed());
              });
              QObject::connect(cp, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), dlg,
                [=](int rc2, QProcess::ExitStatus) {
                  if (rc2 != 0) {
                    log->appendPlainText(QString("✗ Copy failed (rc=%1).").arg(rc2));
                  } else {
                    log->appendPlainText("✓ Copy complete.");
                    log->appendPlainText("");
                    log->appendPlainText("── Post-install manual steps ──");
                    log->appendPlainText(postInstall);
                  }
                  installBtn->setEnabled(true);
                });
              cp->start("cp", QStringList() << "-r" << src << dst);
            };

            if (useLfs) {
              log->appendPlainText("→ Pulling LFS objects (this can take a while) …");
              auto *lfs = new QProcess(dlg);
              lfs->setProcessChannelMode(QProcess::MergedChannels);
              lfs->setWorkingDirectory(workDir);
              QObject::connect(lfs, &QProcess::readyReadStandardOutput, dlg, [lfs, log]() {
                log->appendPlainText(QString::fromUtf8(lfs->readAllStandardOutput()).trimmed());
              });
              QObject::connect(lfs, static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished), dlg,
                [=](int rc2, QProcess::ExitStatus) {
                  if (rc2 != 0) {
                    log->appendPlainText(QString("✗ git lfs pull failed (rc=%1). Is git-lfs installed?").arg(rc2));
                    installBtn->setEnabled(true);
                    return;
                  }
                  log->appendPlainText("✓ LFS objects pulled.");
                  runCopyAndHints();
                });
              lfs->start("git", QStringList() << "lfs" << "pull");
            } else {
              runCopyAndHints();
            }
          });

        QStringList cloneArgs;
        cloneArgs << "clone";
        if (e->recurseSubmodules) cloneArgs << "--recurse-submodules";
        cloneArgs << "--depth" << "1";
        cloneArgs << QString::fromUtf8(e->gitUrl) << workDir;
        git->start("git", cloneArgs);
      });

    dlg->show();
    dlg->raise();
  };

  struct CleanupCandidate {
    QString id;
    QString category;
    QString display;
    QString detail;
    qint64  sizeBytes = -1;
    enum class Kind { Path, DockerImage };
    Kind    kind = Kind::Path;
    QString target;
  };

  auto human_bytes = [](qint64 b) -> QString {
    if (b < 0) return QStringLiteral("?");
    const double kB = 1024.0, MB = kB * 1024, GB = MB * 1024;
    if (static_cast<double>(b) >= GB) return QString::number(static_cast<double>(b) / GB, 'f', 2) + " GB";
    if (static_cast<double>(b) >= MB) return QString::number(static_cast<double>(b) / MB, 'f', 1) + " MB";
    if (static_cast<double>(b) >= kB) return QString::number(static_cast<double>(b) / kB, 'f', 1) + " KB";
    return QString::number(b) + " B";
  };

  auto duSize = [](const QString &path) -> qint64 {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
              << QString("du -sb -- %1 2>/dev/null | cut -f1")
                   .arg(QString("'") + QString(path).replace("'", "'\\''") + "'"));
    p.waitForFinished(5000);
    bool ok = false;
    const qint64 v =
      QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed().toLongLong(&ok);
    return ok ? v : -1;
  };

  auto parseDockerSize = [](const QString &s) -> qint64 {
    QString t = s.trimmed();
    if (t.isEmpty()) return -1;
    qint64 mult = 1;
    if (t.endsWith("GB", Qt::CaseInsensitive))      { mult = 1024LL*1024*1024; t.chop(2); }
    else if (t.endsWith("MB", Qt::CaseInsensitive)) { mult = 1024LL*1024;       t.chop(2); }
    else if (t.endsWith("kB", Qt::CaseInsensitive)) { mult = 1024;              t.chop(2); }
    else if (t.endsWith("B",  Qt::CaseInsensitive)) { mult = 1;                 t.chop(1); }
    bool ok = false;
    const double v = t.toDouble(&ok);
    return ok ? qint64(v * static_cast<double>(mult)) : -1;
  };

  auto detectCleanupCandidates = [&]() -> QList<CleanupCandidate> {
    QList<CleanupCandidate> out;
    const QString root = carla_root_path->text().trimmed();

    if (!root.isEmpty() && QDir(root).exists()) {
      out.append({"carla_root_full", "CARLA install",
                  "CARLA root (entire directory)", root, duSize(root),
                  CleanupCandidate::Kind::Path, root});
      for (const QString &sub :
           { QStringLiteral("CarlaUE4/Saved"),
             QStringLiteral("CarlaUE5/Saved"),
             QStringLiteral("CarlaUnreal/Saved") }) {
        const QString p = root + "/" + sub;
        if (QDir(p).exists()) {
          QString idTail = sub;
          idTail.replace('/', '_');
          out.append({"carla_soft_" + idTail,
                      "CARLA install (soft cleanup)",
                      "Saved/Logs: " + sub, p, duSize(p),
                      CleanupCandidate::Kind::Path, p});
        }
      }
    }

    if (!root.isEmpty()) {
      for (const QString &contentDir : { QStringLiteral("CarlaUE4/Content"),
                                          QStringLiteral("CarlaUE5/Content") }) {
        QDir cd(root + "/" + contentDir);
        if (!cd.exists()) continue;
        for (const QString &mapName :
             { QStringLiteral("McityMap"), QStringLiteral("CommunityMaps") }) {
          const QString p = cd.absoluteFilePath(mapName);
          if (QFileInfo(p).isDir()) {
            out.append({"community_" + mapName + "_" + contentDir.section('/', 0, 0),
                        "Community maps", mapName + " (" + contentDir + ")", p,
                        duSize(p), CleanupCandidate::Kind::Path, p});
          }
        }
      }
    }

    {
      QProcess docker;
      docker.start("docker", QStringList()
        << "images" << "--format"
        << "{{.Repository}}:{{.Tag}}|{{.Size}}" << "carlasim/carla");
      if (docker.waitForFinished(5000) && docker.exitCode() == 0) {
        const QString s = QString::fromLocal8Bit(docker.readAllStandardOutput());
        for (const QString &line : s.split('\n', Qt::SkipEmptyParts)) {
          const auto parts = line.split('|');
          if (parts.size() < 2) continue;
          const QString tag  = parts[0].trimmed();
          const QString sStr = parts[1].trimmed();
          out.append({"docker_" + tag, "Docker images", tag, "size: " + sStr,
                      parseDockerSize(sStr),
                      CleanupCandidate::Kind::DockerImage, tag});
        }
      }
    }

    for (const QString &cache : {
           QDir::tempPath() + "/carla-studio-examples",
           QDir::tempPath() + "/carla-studio-osm",
           QDir::tempPath() + "/carla-studio-community-maps",
           QDir::homePath() + "/.carla-studio/scenarios" }) {
      if (QDir(cache).exists()) {
        out.append({"cache_" + QFileInfo(cache).fileName(), "App caches",
                    QFileInfo(cache).fileName(), cache, duSize(cache),
                    CleanupCandidate::Kind::Path, cache});
      }
    }

    if (!root.isEmpty()) {
      QDir distDir(root + "/PythonAPI/carla/dist");
      if (distDir.exists()) {
        const QStringList eggs = distDir.entryList(
          QStringList() << "carla-*.egg" << "carla-*.whl", QDir::Files);
        for (const QString &egg : eggs) {
          const QString p = distDir.absoluteFilePath(egg);
          out.append({"egg_" + egg, "PythonAPI", egg, p,
                      QFileInfo(p).size(),
                      CleanupCandidate::Kind::Path, p});
        }
      }
    }
    return out;
  };

  openCleanupDialog = [&, human_bytes, detectCleanupCandidates]() {
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle("CARLA Studio · Cleanup / Uninstall");
    dlg->resize(760, 600);
    QVBoxLayout *root = new QVBoxLayout(dlg);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    QLabel *intro = new QLabel(
      "<b>Cleanup / Uninstall</b><br>"
      "Detects installed components and caches, lets you preview what would "
      "be removed, and only deletes after a second click. "
      "<i>Preview</i> never modifies anything; <i>Confirm delete</i> is "
      "irreversible.");
    intro->setWordWrap(true);
    root->addWidget(intro);

    QTreeWidget *tree = new QTreeWidget();
    tree->setColumnCount(3);
    tree->setHeaderLabels(QStringList() << "Component" << "Path / Detail" << "Size");
    tree->setColumnWidth(0, 250);
    tree->setColumnWidth(1, 340);
    tree->setSelectionMode(QAbstractItemView::NoSelection);
    tree->setRootIsDecorated(true);
    root->addWidget(tree, 1);

    QLabel *totalLabel = new QLabel("Total selected: 0 B");
    totalLabel->setStyleSheet("font-weight: 600; padding-top: 4px;");
    root->addWidget(totalLabel);

    QPlainTextEdit *log = new QPlainTextEdit();
    log->setReadOnly(true);
    log->setMaximumBlockCount(500);
    log->setMaximumHeight(110);
    log->setPlaceholderText("Preview / delete log will appear here.");
    root->addWidget(log);

    QHBoxLayout *btn_row = new QHBoxLayout();
    QPushButton *detectBtn  = new QPushButton("⟳ Detect");
    QPushButton *previewBtn = new QPushButton("Preview");
    QPushButton *deleteBtn  = new QPushButton("Confirm delete");
    QPushButton *closeBtn   = new QPushButton("Close");
    previewBtn->setEnabled(false);
    deleteBtn->setEnabled(false);
    deleteBtn->setStyleSheet(
      "QPushButton:enabled { background: #C62828; color: white; font-weight: 600;"
      "  border: 1px solid #8E1B1B; border-radius: 4px; padding: 6px 12px; }"
      "QPushButton:disabled { background: #E8E8E8; color: #999;"
      "  border: 1px solid #CCC; border-radius: 4px; padding: 6px 12px; }");
    btn_row->addWidget(detectBtn);
    btn_row->addWidget(previewBtn);
    btn_row->addStretch();
    btn_row->addWidget(deleteBtn);
    btn_row->addWidget(closeBtn);
    root->addLayout(btn_row);
    QObject::connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::close);

    auto state = std::make_shared<QHash<QTreeWidgetItem *, CleanupCandidate>>();
    auto previewedSinceLastChange = std::make_shared<bool>(false);

    auto refreshTotal = [=]() {
      qint64 total = 0;
      int picked = 0;
      for (auto it = state->constBegin(); it != state->constEnd(); ++it) {
        if (it.key()->checkState(0) == Qt::Checked && it.value().sizeBytes > 0) {
          total += it.value().sizeBytes;
          ++picked;
        } else if (it.key()->checkState(0) == Qt::Checked) {
          ++picked;
        }
      }
      totalLabel->setText(QString("Total selected: %1 across %2 item%3")
                            .arg(human_bytes(total))
                            .arg(picked)
                            .arg(picked == 1 ? "" : "s"));
      previewBtn->setEnabled(picked > 0);
      *previewedSinceLastChange = false;
      deleteBtn->setEnabled(false);
    };

    QObject::connect(tree, &QTreeWidget::itemChanged, dlg,
      [refreshTotal](QTreeWidgetItem *, int col) {
        if (col == 0) refreshTotal();
      });

    auto runDetect = [=]() {
      tree->blockSignals(true);
      tree->clear();
      state->clear();
      const auto candidates = detectCleanupCandidates();
      QHash<QString, QTreeWidgetItem *> categoryNode;
      for (const auto &c : candidates) {
        QTreeWidgetItem *parent = categoryNode.value(c.category, nullptr);
        if (!parent) {
          parent = new QTreeWidgetItem(tree);
          parent->setText(0, c.category);
          parent->setExpanded(true);
          QFont f = parent->font(0); f.setBold(true); parent->setFont(0, f);
          categoryNode.insert(c.category, parent);
        }
        auto *child = new QTreeWidgetItem(parent);
        child->setText(0, c.display);
        child->setText(1, c.detail);
        child->setText(2, human_bytes(c.sizeBytes));
        child->setFlags(child->flags() | Qt::ItemIsUserCheckable);
        child->setCheckState(0, Qt::Unchecked);
        state->insert(child, c);
      }
      tree->blockSignals(false);
      log->appendPlainText(QString("✓ detected %1 component%2")
                            .arg(candidates.size())
                            .arg(candidates.size() == 1 ? "" : "s"));
      refreshTotal();
    };

    QObject::connect(detectBtn, &QPushButton::clicked, dlg, [=]() { runDetect(); });

    QObject::connect(previewBtn, &QPushButton::clicked, dlg, [=]() {
      log->appendPlainText("--- PREVIEW ---");
      qint64 total = 0;
      int picked = 0;
      for (auto it = state->constBegin(); it != state->constEnd(); ++it) {
        if (it.key()->checkState(0) != Qt::Checked) continue;
        const auto &c = it.value();
        ++picked;
        if (c.sizeBytes > 0) total += c.sizeBytes;
        if (c.kind == CleanupCandidate::Kind::Path) {
          log->appendPlainText(
            QString("  would rm -rf  %1   (%2)").arg(c.target, human_bytes(c.sizeBytes)));
        } else {
          log->appendPlainText(
            QString("  would docker rmi  %1   (%2)").arg(c.target, human_bytes(c.sizeBytes)));
        }
      }
      log->appendPlainText(QString("--- %1 item%2, %3 total ---")
                            .arg(picked).arg(picked == 1 ? "" : "s")
                            .arg(human_bytes(total)));
      *previewedSinceLastChange = (picked > 0);
      deleteBtn->setEnabled(*previewedSinceLastChange);
    });

    QObject::connect(deleteBtn, &QPushButton::clicked, dlg, [=, &window]() {
      if (!*previewedSinceLastChange) return;

      qint64 total = 0;
      int picked = 0;
      for (auto it = state->constBegin(); it != state->constEnd(); ++it) {
        if (it.key()->checkState(0) != Qt::Checked) continue;
        ++picked;
        if (it.value().sizeBytes > 0) total += it.value().sizeBytes;
      }
      QMessageBox box(&window);
      box.setIcon(QMessageBox::Warning);
      box.setWindowTitle("Confirm delete");
      box.setText(QString("This will permanently delete %1 item%2 (%3 total).")
                    .arg(picked).arg(picked == 1 ? "" : "s").arg(human_bytes(total)));
      box.setInformativeText("This action cannot be undone. Proceed?");
      box.setStandardButtons(QMessageBox::Yes | QMessageBox::Cancel);
      box.setDefaultButton(QMessageBox::Cancel);
      if (box.exec() != QMessageBox::Yes) {
        log->appendPlainText("✗ delete cancelled by user");
        return;
      }

      log->appendPlainText("--- DELETING ---");
      int ok = 0, fail = 0;
      for (auto it = state->begin(); it != state->end(); ++it) {
        if (it.key()->checkState(0) != Qt::Checked) continue;
        const auto &c = it.value();
        if (c.kind == CleanupCandidate::Kind::Path) {
          QFileInfo fi(c.target);
          bool removed = false;
          if (fi.isFile()) {
            removed = QFile::remove(c.target);
          } else if (fi.isDir()) {
            removed = QDir(c.target).removeRecursively();
          }
          if (removed) {
            log->appendPlainText("  ✓ removed " + c.target);
            it.key()->setText(2, "deleted");
            ++ok;
          } else {
            log->appendPlainText("  ✗ failed   " + c.target);
            ++fail;
          }
        } else {
          QProcess p;
          p.start("docker", QStringList() << "rmi" << c.target);
          p.waitForFinished(20000);
          if (p.exitCode() == 0) {
            log->appendPlainText("  ✓ docker rmi " + c.target);
            it.key()->setText(2, "deleted");
            ++ok;
          } else {
            log->appendPlainText(
              "  ✗ docker rmi " + c.target + " - " +
              QString::fromLocal8Bit(p.readAllStandardError()).trimmed());
            ++fail;
          }
        }
      }
      log->appendPlainText(QString("--- done: %1 succeeded, %2 failed ---")
                             .arg(ok).arg(fail));
      *previewedSinceLastChange = false;
      deleteBtn->setEnabled(false);
    });

    dlg->show();
    dlg->raise();
    runDetect();
  };

  openDockerSettingsDialog = [&]() {
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle("CARLA Studio · Docker Settings");
    dlg->resize(600, 520);
    QVBoxLayout *root = new QVBoxLayout(dlg);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    QLabel *intro = new QLabel(
      "<b>Docker Runtime</b><br>"
      "Configures the <code>docker run</code> command used when the Home "
      "tab's <i>Runtime</i> is set to Docker. Saved under <code>QSettings</code>; "
      "applied on the next <b>START</b>.");
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::RichText);
    root->addWidget(intro);

    QFormLayout *form = new QFormLayout();
    QSettings s;

    QComboBox *imageCombo = new QComboBox();
    imageCombo->setEditable(true);
    imageCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    imageCombo->setMinimumContentsLength(28);
    imageCombo->addItem("carlasim/carla:0.9.16");
    {
      QProcess p;
      p.start("docker", QStringList()
        << "images" << "--format" << "{{.Repository}}:{{.Tag}}"
        << "carlasim/carla");
      if (p.waitForFinished(3000) && p.exitCode() == 0) {
        const QString out = QString::fromLocal8Bit(p.readAllStandardOutput());
        for (const QString &line : out.split('\n', Qt::SkipEmptyParts)) {
          const QString trimmed = line.trimmed();
          if (!trimmed.isEmpty() && imageCombo->findText(trimmed) < 0) {
            imageCombo->addItem(trimmed);
          }
        }
      }
    }
    const QString savedImage = s.value("docker/image", "carlasim/carla:0.9.16").toString();
    if (imageCombo->findText(savedImage) < 0) imageCombo->addItem(savedImage);
    imageCombo->setCurrentText(savedImage);
    form->addRow("Image:", imageCombo);

    QCheckBox *gpuCheck = new QCheckBox("--gpus all (NVIDIA Container Toolkit)");
    gpuCheck->setChecked(s.value("docker/gpu", true).toBool());
    gpuCheck->setToolTip("Forwards the host GPU to the container. Requires "
                          "nvidia-container-toolkit installed and the Docker "
                          "daemon configured for it.");
    form->addRow(QString(), gpuCheck);

    QComboBox *netCombo = new QComboBox();
    netCombo->addItems(QStringList() << "host" << "bridge");
    netCombo->setEditable(true);
    netCombo->setCurrentText(s.value("docker/network", "host").toString());
    netCombo->setToolTip("'host' lets the sim share the host's network "
                          "(simplest, Linux only). 'bridge' isolates and "
                          "requires --publish for the world port.");
    form->addRow("Network:", netCombo);

    QLineEdit *extraArgs = new QLineEdit();
    extraArgs->setText(s.value("docker/extra_args", "").toString());
    extraArgs->setPlaceholderText("--shm-size=2g --ulimit nofile=1024:1024 …");
    form->addRow("Extra docker args:", extraArgs);

    QLineEdit *containerName = new QLineEdit();
    containerName->setText(s.value("docker/container_name", "carla-studio-sim").toString());
    form->addRow("Container name:", containerName);

    root->addLayout(form);

    QPlainTextEdit *log = new QPlainTextEdit();
    log->setReadOnly(true);
    log->setMaximumBlockCount(500);
    log->setMaximumHeight(160);
    log->setPlaceholderText("docker pull / status output appears here.");
    root->addWidget(log);

    QHBoxLayout *btn_row = new QHBoxLayout();
    QPushButton *pullBtn  = new QPushButton("⇩ Pull image");
    QPushButton *checkBtn = new QPushButton("⟳ Re-check docker");
    QPushButton *saveBtn  = new QPushButton("Save");
    QPushButton *closeBtn = new QPushButton("Close");
    btn_row->addWidget(pullBtn);
    btn_row->addWidget(checkBtn);
    btn_row->addStretch();
    btn_row->addWidget(saveBtn);
    btn_row->addWidget(closeBtn);
    root->addLayout(btn_row);

    QObject::connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::close);
    QObject::connect(saveBtn, &QPushButton::clicked, dlg, [=]() {
      QSettings s2;
      s2.setValue("docker/image",          imageCombo->currentText().trimmed());
      s2.setValue("docker/gpu",            gpuCheck->isChecked());
      s2.setValue("docker/network",        netCombo->currentText().trimmed());
      s2.setValue("docker/extra_args",     extraArgs->text());
      s2.setValue("docker/container_name", containerName->text().trimmed());
      log->appendPlainText("✓ Saved.");
    });

    QObject::connect(checkBtn, &QPushButton::clicked, dlg, [log]() {
      QProcess p;
      p.start("docker", QStringList() << "info" << "--format" << "{{.ServerVersion}}");
      if (!p.waitForFinished(3000) || p.exitCode() != 0) {
        log->appendPlainText("✗ docker info failed - daemon not running or no perms");
        log->appendPlainText(QString::fromLocal8Bit(p.readAllStandardError()).trimmed());
      } else {
        log->appendPlainText("✓ docker " + QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed());
      }
    });

    QObject::connect(pullBtn, &QPushButton::clicked, dlg,
                      [imageCombo, log, pullBtn, dlg]() {
      const QString image = imageCombo->currentText().trimmed();
      if (image.isEmpty()) { log->appendPlainText("✗ image tag empty"); return; }
      pullBtn->setEnabled(false);
      log->appendPlainText("→ docker pull " + image + " …");
      auto *p = new QProcess(dlg);
      p->setProcessChannelMode(QProcess::MergedChannels);
      QObject::connect(p, &QProcess::readyReadStandardOutput, dlg, [p, log]() {
        log->appendPlainText(QString::fromLocal8Bit(p->readAllStandardOutput()).trimmed());
      });
      QObject::connect(p,
        static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        dlg, [p, log, pullBtn](int rc, QProcess::ExitStatus) {
          log->appendPlainText(rc == 0 ? "✓ pull complete" :
            QString("✗ pull failed (rc=%1)").arg(rc));
          pullBtn->setEnabled(true);
          p->deleteLater();
        });
      p->start("docker", QStringList() << "pull" << image);
    });

    dlg->show();
    dlg->raise();
  };

  QObject::connect(loadMapsBtn, &QPushButton::clicked, &window, [&]() {
    openInstallerDialog(InstallerMode::InstallAdditionalMaps);
  });

  class ApiBadgeClickFilter : public QObject {
   public:
    std::function<bool()> isConfigured;
    std::function<void()> openInstaller;
    std::function<void()> openLog;
    bool eventFilter(QObject *, QEvent *ev) override {
      if (ev->type() == QEvent::MouseButtonRelease) {
        if (isConfigured && !isConfigured()) {
          if (openInstaller) openInstaller();
        } else {
          if (openLog) openLog();
        }
        return true;
      }
      return false;
    }
  };
  auto *badgeFilter = new ApiBadgeClickFilter();
  badgeFilter->setParent(apiWarningLabel);
  badgeFilter->isConfigured  = [&]() { return rootConfiguredOk; };
  badgeFilter->openInstaller = [&]() { openInstallerDialog(InstallerMode::InstallSdk); };
  badgeFilter->openLog       = [lines = libcarlaLogLinesPtr, owner = &window]() {
    QMessageBox box(owner);
    box.setWindowTitle("CARLA runtime log");
    box.setIcon(QMessageBox::Information);
    box.setText(lines && !lines->isEmpty() ? lines->join('\n')
                                           : QStringLiteral("No warnings recorded."));
    box.setStandardButtons(QMessageBox::Close);
    box.exec();
  };
  apiWarningLabel->installEventFilter(badgeFilter);

  enum class HealthStatus { Ok, Warn, Err, Info };
  struct HealthResult {
    HealthStatus status = HealthStatus::Info;
    QString detail;
    QString actionText;
    std::function<void()> action;
  };
  struct HealthRow {
    QLabel *dot = nullptr;
    QLabel *detail = nullptr;
    QPushButton *action = nullptr;
  };

  {
    QVBoxLayout *healthLayout = new QVBoxLayout(healthCheckPage);
    healthLayout->setContentsMargins(10, 10, 10, 10);
    healthLayout->setSpacing(6);
    healthCheckPageOuterLayout = healthLayout;

    QLabel *healthIntro = new QLabel(
      "Detects whether CARLA and the most common ecosystem tools are "
      "available on this machine.");
    healthIntro->setWordWrap(true);
    healthLayout->addWidget(healthIntro);

    QLabel *healthLastRun = new QLabel("Last checked: never");
    healthLastRun->setStyleSheet("color: #888; font-size: 10px;");
    QPushButton *healthRefreshBtn = new QPushButton("↻ Re-run checks");

    auto makeRow = [&](const QString &labelText) -> HealthRow {
      QFrame *frame = new QFrame();
      frame->setFrameShape(QFrame::StyledPanel);
      QHBoxLayout *rowLayout = new QHBoxLayout(frame);
      rowLayout->setContentsMargins(8, 4, 8, 4);
      rowLayout->setSpacing(8);

      QLabel *dot = new QLabel();
      dot->setFixedSize(12, 12);
      dot->setStyleSheet("background-color: #888; border-radius: 6px;");
      rowLayout->addWidget(dot);

      QLabel *label = new QLabel(labelText);
      label->setStyleSheet("font-weight: 600;");
      label->setFixedWidth(140);
      rowLayout->addWidget(label);

      QLabel *detail = new QLabel("-");
      detail->setStyleSheet("color: #666;");
      detail->setTextInteractionFlags(Qt::TextSelectableByMouse);
      detail->setWordWrap(false);
      rowLayout->addWidget(detail, 1);

      QPushButton *action = new QPushButton();
      action->setVisible(false);
      rowLayout->addWidget(action);

      healthLayout->addWidget(frame);
      return {dot, detail, action};
    };

    auto makePairedRow = [&](const QString &labelA, const QString &labelB)
        -> std::pair<HealthRow, HealthRow> {
      QFrame *frame = new QFrame();
      frame->setFrameShape(QFrame::StyledPanel);
      QHBoxLayout *rowLayout = new QHBoxLayout(frame);
      rowLayout->setContentsMargins(8, 4, 8, 4);
      rowLayout->setSpacing(8);

      auto buildCell = [&](const QString &labelText) -> HealthRow {
        QLabel *dot = new QLabel();
        dot->setFixedSize(12, 12);
        dot->setStyleSheet("background-color: #888; border-radius: 6px;");
        rowLayout->addWidget(dot);

        QLabel *label = new QLabel(labelText);
        label->setStyleSheet("font-weight: 600;");
        label->setFixedWidth(110);
        rowLayout->addWidget(label);

        QLabel *detail = new QLabel("-");
        detail->setStyleSheet("color: #666;");
        detail->setTextInteractionFlags(Qt::TextSelectableByMouse);
        detail->setWordWrap(false);
        rowLayout->addWidget(detail, 1);

        QPushButton *action = new QPushButton();
        action->setVisible(false);
        action->setMaximumWidth(60);
        rowLayout->addWidget(action);

        return { dot, detail, action };
      };

      HealthRow rowA = buildCell(labelA);
      QFrame *vline = new QFrame();
      vline->setFrameShape(QFrame::VLine);
      vline->setStyleSheet("color: rgba(0,0,0,40);");
      rowLayout->addWidget(vline);
      HealthRow rowB = buildCell(labelB);

      healthLayout->addWidget(frame);
      return { rowA, rowB };
    };

    HealthRow rowCarlaRoot = makeRow("CARLA root");
    HealthRow rowEngineVer = makeRow("Engine");
    HealthRow rowVersionCompat = makeRow("SDK ↔ Sim version");
    HealthRow rowPythonApi, rowCppApi;
    std::tie(rowPythonApi, rowCppApi) = makePairedRow("PythonAPI", "C++ API");
    HealthRow rowDiskFree  = makeRow("Disk free");
    HealthRow rowNvidia    = makeRow("NVIDIA driver");
    HealthRow rowRos2, rowRosBridge;
    std::tie(rowRos2, rowRosBridge) = makePairedRow("ROS 2 (native)", "ROS-bridge");
    HealthRow rowScenarioR = makeRow("Scenario Runner");
    HealthRow rowLeaderbrd = makeRow("Leaderboard");

    {
      auto *tpDivider = new QFrame();
      tpDivider->setFrameShape(QFrame::HLine);
      tpDivider->setStyleSheet("color: rgba(0,0,0,40); margin-top: 4px;");
      healthLayout->addWidget(tpDivider);
      auto *tpHeader = new QLabel("Third Party");
      tpHeader->setStyleSheet("font-weight: 700; color: #555; padding: 2px 0 0 2px;");
      healthLayout->addWidget(tpHeader);
    }
    HealthRow rowAutoware  = makeRow("Autoware");

    HealthRow rowPlugins   = makeRow("Plugins");

    healthLayout->addStretch();

    {
      auto *footerLine = new QFrame();
      footerLine->setFrameShape(QFrame::HLine);
      footerLine->setStyleSheet("color: rgba(0,0,0,40);");
      healthLayout->addWidget(footerLine);

      healthRefreshBtn->setText(QStringLiteral("↻ Re-check"));

      auto makeLegendChip = [](const char *color, const QString &text) -> QWidget * {
        auto *w = new QWidget();
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(4);
        QLabel *dot = new QLabel();
        dot->setFixedSize(10, 10);
        dot->setStyleSheet(QString("background-color: %1; border-radius: 5px;").arg(color));
        h->addWidget(dot);
        QLabel *lbl = new QLabel(text);
        lbl->setStyleSheet("color: #888; font-size: 10px;");
        h->addWidget(lbl);
        return w;
      };

      auto *footerRow = new QHBoxLayout();
      footerRow->setContentsMargins(0, 4, 0, 0);
      footerRow->setSpacing(10);
      footerRow->addWidget(healthRefreshBtn);
      footerRow->addSpacing(6);
      footerRow->addWidget(healthLastRun, 0, Qt::AlignVCenter);
      footerRow->addStretch(1);
      footerRow->addWidget(makeLegendChip("#2FA66B", "OK"));
      footerRow->addWidget(makeLegendChip("#D9A13A", "optional / not found"));
      footerRow->addWidget(makeLegendChip("#C64545", "blocks launch"));
      healthLayout->addLayout(footerRow);
    }

    auto setDot = [](QLabel *dot, HealthStatus s) {
      const char *color = "#888";
      switch (s) {
        case HealthStatus::Ok:   color = "#2FA66B"; break;
        case HealthStatus::Warn: color = "#D9A13A"; break;
        case HealthStatus::Err:  color = "#C64545"; break;
        case HealthStatus::Info: color = "#7A869A"; break;
      }
      dot->setStyleSheet(QString("background-color: %1; border-radius: 6px;").arg(color));
    };

    auto applyResult = [setDot](HealthRow &row, const HealthResult &r) {
      setDot(row.dot, r.status);
      row.detail->setText(r.detail.isEmpty() ? QStringLiteral("-") : r.detail);
      row.detail->setToolTip(r.detail);
      row.action->disconnect();
      if (r.actionText.isEmpty()) {
        row.action->setVisible(false);
      } else {
        row.action->setText(r.actionText);
        if (r.action) {
          auto cb = r.action;
          QObject::connect(row.action, &QPushButton::clicked, row.action, [cb]() { cb(); });
        }
        row.action->setVisible(true);
      }
    };

    auto probeCarlaRoot = [&]() -> HealthResult {
      const QString path = carla_root_path->text().trimmed();
      if (path.isEmpty()) {
        return { HealthStatus::Err, "not set", "Install…",
                 [&]() { openInstallerDialog(InstallerMode::InstallSdk); } };
      }
      if (!QDir(path).exists()) {
        return { HealthStatus::Err, path + " (missing)", "Install…",
                 [&]() { openInstallerDialog(InstallerMode::InstallSdk); } };
      }
      if (!rootConfiguredOk) {
        return { HealthStatus::Warn, path + " (no UE4/UE5 layout)", "Install…",
                 [&]() { openInstallerDialog(InstallerMode::InstallSdk); } };
      }
      return { HealthStatus::Ok, path, {}, {} };
    };

    auto probeEngineVer = [&]() -> HealthResult {
      const QString detected = detectInstalledCarlaVersion();
      const QString ue = detectedEngineLabel.isEmpty()
                           ? QStringLiteral("Unreal ?")
                           : detectedEngineLabel;
      if (g_sdkVersionMismatch) {
        const QString sim = g_reportedSimVersion.isEmpty() ? QStringLiteral("?") : g_reportedSimVersion;
        const QString det = detected.isEmpty() ? QStringLiteral("?") : detected;
        return { HealthStatus::Err,
                 QString("%1 · version mismatch (sim %2, client %3)").arg(ue, sim, det), {}, {} };
      }
      if (!detected.isEmpty())
        return { HealthStatus::Ok, QString("%1 · CARLA %2").arg(ue, detected), {}, {} };
      if (!g_reportedSimVersion.isEmpty())
        return { HealthStatus::Warn, QString("%1 · sim %2").arg(ue, g_reportedSimVersion), {}, {} };
      return { HealthStatus::Warn, QString("%1 · CARLA version not detected").arg(ue), {}, {} };
    };

    auto probePythonApi = [&]() -> HealthResult {
      const QString root = carla_root_path->text().trimmed();
      if (root.isEmpty()) return { HealthStatus::Info, "needs CARLA root", {}, {} };
      QDir dist(root + "/PythonAPI/carla/dist");
      if (!dist.exists()) return { HealthStatus::Warn, "dist/ missing", {}, {} };
      const QStringList eggs = dist.entryList(
        QStringList() << "carla-*.egg" << "carla-*.whl", QDir::Files);
      if (eggs.isEmpty()) return { HealthStatus::Warn, "no egg/wheel", {}, {} };
      return { HealthStatus::Ok, eggs.first(), {}, {} };
    };

    auto probeCppApi = [&]() -> HealthResult {
      const QString root = carla_root_path->text().trimmed();
      if (root.isEmpty()) return { HealthStatus::Info, "needs CARLA root", {}, {} };
      const QString header = root + "/LibCarla/source/carla/client/Client.h";
      if (QFileInfo(header).isFile())
        return { HealthStatus::Ok, "LibCarla source", {}, {} };
      QDir buildDir(root + "/Build");
      if (buildDir.exists()) {
        const QStringList prebuilt = buildDir.entryList(
          QStringList() << "libcarla-client-build.*", QDir::Dirs | QDir::NoDotAndDotDot);
        if (!prebuilt.isEmpty())
          return { HealthStatus::Ok, "prebuilt client lib", {}, {} };
      }
      return { HealthStatus::Warn, "headers not found", {}, {} };
    };

    auto probePlugins = [&]() -> HealthResult {
      const QString primary = pluginSearchDirs.isEmpty()
                                ? QStringLiteral("(none)")
                                : pluginSearchDirs.first();
      const QString allDirs = pluginSearchDirs.join("\n  ");
      if (pluginsLoadedCount > 0) {
        return { HealthStatus::Ok,
                 QString("%1 loaded · %2").arg(pluginsLoadedCount).arg(primary),
                 {}, {} };
      }
      return { HealthStatus::Info,
               QString("0 loaded - drop qt-*.{so,dylib,dll} into: %1").arg(primary)
                 + (pluginSearchDirs.size() > 1
                     ? QString(" (or %1 others)").arg(pluginSearchDirs.size() - 1)
                     : QString()),
               {}, {} };
    };

    auto probeDiskFree = [&]() -> HealthResult {
      const QString probePath = carla_root_path->text().trimmed().isEmpty()
                                  ? QDir::homePath()
                                  : carla_root_path->text().trimmed();
      QStorageInfo storage(probePath);
      if (!storage.isValid() || !storage.isReady()) {
        return { HealthStatus::Warn, "couldn't query " + probePath, {}, {} };
      }
      const qint64 freeGB = storage.bytesAvailable() / (1024LL * 1024 * 1024);
      const QString detail = QString("%1 GB free on %2").arg(freeGB).arg(storage.rootPath());
      if (freeGB < 2)  return { HealthStatus::Err,  detail, {}, {} };
      if (freeGB < 10) return { HealthStatus::Warn, detail, {}, {} };
      return { HealthStatus::Ok, detail, {}, {} };
    };

    auto probeNvidia = [&]() -> HealthResult {
      auto runNvidia = [](const QStringList &args) -> std::pair<int, QString> {
        QProcess p;
        p.setProcessChannelMode(QProcess::MergedChannels);
        p.start("nvidia-smi", args);
        if (!p.waitForStarted(1000)) return {-1, {}};
        if (!p.waitForFinished(3500)) { p.kill(); p.waitForFinished(500); return {-2, {}}; }
        return { p.exitCode(), QString::fromUtf8(p.readAll()).trimmed() };
      };

      auto [rc1, out1] = runNvidia(QStringList() << "--query-gpu=driver_version" << "--format=csv,noheader");
      if (rc1 == 0 && !out1.isEmpty()) {
        return { HealthStatus::Ok, "driver " + out1.split('\n').first().trimmed(), {}, {} };
      }

      auto [rc2, out2] = runNvidia(QStringList());
      if (rc2 == 0 && !out2.isEmpty()) {
        QRegularExpression re(QStringLiteral("Driver Version:\\s*(\\S+)"));
        auto m = re.match(out2);
        if (m.hasMatch()) {
          return { HealthStatus::Ok, "driver " + m.captured(1), {}, {} };
        }
        return { HealthStatus::Ok, "nvidia-smi ok (version not parsed)", {}, {} };
      }

      if (rc1 == -1 && rc2 == -1) {
        return { HealthStatus::Warn, "nvidia-smi not found (ok on non-NVIDIA hosts)", {}, {} };
      }
      if (rc1 == -2 || rc2 == -2) {
        return { HealthStatus::Warn, "nvidia-smi timed out (driver slow to respond)", {}, {} };
      }
      const QString tail = (out2.isEmpty() ? out1 : out2).left(100).replace('\n', ' ');
      return { HealthStatus::Warn,
               QString("nvidia-smi failed (rc=%1): %2").arg(rc1).arg(tail), {}, {} };
    };

    auto probeRos2 = [&]() -> HealthResult {
      QProcess p;
      p.start("/bin/bash", QStringList() << "-lc"
        << "if [ -n \"$CARLA_STUDIO_ROS_PATH\" ] && [ -f \"$CARLA_STUDIO_ROS_PATH/setup.bash\" ]; then "
             "source \"$CARLA_STUDIO_ROS_PATH/setup.bash\" 2>/dev/null; fi; "
           "if command -v ros2 >/dev/null 2>&1; then "
             "echo \"path:${ROS_DISTRO:-?}\"; "
           "elif [ -n \"$ROS_DISTRO\" ]; then "
             "echo \"env:$ROS_DISTRO\"; "
           "elif ls /opt/ros/*/setup.bash >/dev/null 2>&1; then "
             "for d in /opt/ros/*/setup.bash; do echo \"sysprefix:$(basename $(dirname $d))\"; break; done; "
           "else echo missing; fi");
      p.waitForFinished(1500);
      const QString out = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
      if (out == "missing" || out.isEmpty()) {
        return { HealthStatus::Warn,
                 "not detected (set $CARLA_STUDIO_ROS_PATH for source builds)", {}, {} };
      }
      const qsizetype colon = out.indexOf(':');
      const QString kind   = colon >= 0 ? out.left(static_cast<int>(colon)) : out;
      const QString distro = colon >= 0 ? out.mid(static_cast<int>(colon + 1)) : QString();
      QString detail;
      if (kind == "path")      detail = distro + " (ros2 on PATH)";
      else if (kind == "env")  detail = distro + " (env only - source setup.bash)";
      else if (kind == "sysprefix") detail = distro + " (/opt/ros - not sourced)";
      else                     detail = out;
      return { HealthStatus::Ok, detail, {}, {} };
    };

    auto probeScenarioRunner = [&]() -> HealthResult {
      const QString env = QString::fromLocal8Bit(qgetenv("SCENARIO_RUNNER_ROOT"));
      if (!env.isEmpty() && QDir(env).exists()) {
        return { HealthStatus::Ok, env, {}, {} };
      }
      const QString root = carla_root_path->text().trimmed();
      if (!root.isEmpty()) {
        const QString sibling = QDir::cleanPath(QDir(root).absoluteFilePath("../scenario_runner"));
        if (QFileInfo(sibling + "/scenario_runner.py").exists()) {
          return { HealthStatus::Ok, sibling, {}, {} };
        }
      }
      return { HealthStatus::Warn, "not detected (set $SCENARIO_RUNNER_ROOT)", "Docs",
               []() { QDesktopServices::openUrl(
                  QUrl("https://github.com/carla-simulator/scenario_runner")); } };
    };

    auto probeLeaderboard = [&]() -> HealthResult {
      const QString env = QString::fromLocal8Bit(qgetenv("LEADERBOARD_ROOT"));
      if (!env.isEmpty() && QDir(env).exists()) {
        return { HealthStatus::Ok, env, {}, {} };
      }
      const QString root = carla_root_path->text().trimmed();
      if (!root.isEmpty()) {
        const QString sibling = QDir::cleanPath(QDir(root).absoluteFilePath("../leaderboard"));
        if (QDir(sibling).exists()) {
          return { HealthStatus::Ok, sibling, {}, {} };
        }
      }
      return { HealthStatus::Warn, "not detected (set $LEADERBOARD_ROOT)", "Docs",
               []() { QDesktopServices::openUrl(
                  QUrl("https://leaderboard.carla.org/")); } };
    };

    auto probeRosBridge = [&]() -> HealthResult {
      auto ros2OnPath = []() {
        QProcess q; q.start("ros2", QStringList() << "--help");
        return q.waitForStarted(600) && q.waitForFinished(1500);
      };
      const bool nativeAvailable = ros2OnPath();

      bool bridgeInstalled = false;
      QString bridgePath;
      {
        QProcess p;
        p.start("ros2", QStringList() << "pkg" << "list");
        if (p.waitForStarted(600) && p.waitForFinished(1500)) {
          const QString out = QString::fromUtf8(p.readAllStandardOutput());
          if (out.contains("carla_ros_bridge")) {
            bridgeInstalled = true;
            bridgePath = QStringLiteral("carla_ros_bridge (ROS 2 pkg)");
          }
        }
      }
      if (!bridgeInstalled) {
        const QString root = carla_root_path->text().trimmed();
        if (!root.isEmpty()) {
          for (const QString &name : { QStringLiteral("../ros-bridge"),
                                       QStringLiteral("../carla-ros-bridge") }) {
            const QString sibling = QDir::cleanPath(QDir(root).absoluteFilePath(name));
            if (QDir(sibling).exists()) {
              bridgeInstalled = true;
              bridgePath = sibling;
              break;
            }
          }
        }
      }

      if (nativeAvailable) {
        if (bridgeInstalled) {
          return { HealthStatus::Info,
                   QString("installed (%1) - superseded by native ROS 2, pick one").arg(bridgePath),
                   "Docs", []() { QDesktopServices::openUrl(
                      QUrl("https://carla.org/2025/09/16/release-0.9.16/")); } };
        }
        return { HealthStatus::Info, "not needed - native ROS 2 available", {}, {} };
      }
      if (bridgeInstalled) {
        return { HealthStatus::Ok, bridgePath, {}, {} };
      }
      return { HealthStatus::Warn, "not detected", "Docs",
               []() { QDesktopServices::openUrl(
                  QUrl("https://github.com/carla-simulator/ros-bridge")); } };
    };

    auto probeAutoware = [&]() -> HealthResult {
      const QStringList candidates = {
        QStringLiteral("/opt/autoware"),
        QDir::homePath() + "/autoware",
        QDir::homePath() + "/autoware_universe",
      };
      for (const QString &c : candidates) {
        if (QDir(c).exists()) return { HealthStatus::Ok, c, {}, {} };
      }
      QProcess p;
      p.start("which", QStringList() << "autoware");
      if (p.waitForStarted(400) && p.waitForFinished(1000) && p.exitCode() == 0) {
        const QString line = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
        if (!line.isEmpty()) return { HealthStatus::Ok, line, {}, {} };
      }
      return { HealthStatus::Warn, "not detected", "Docs",
               []() { QDesktopServices::openUrl(QUrl("https://autoware.org/")); } };
    };

    auto probeSdkVsSim = [&]() -> HealthResult {
      if (g_sdkVersionMismatch) {
        const QString simVer = g_reportedSimVersion.isEmpty()
                                 ? QStringLiteral("?")
                                 : g_reportedSimVersion;
#ifdef CARLA_STUDIO_WITH_LIBCARLA
        const QString cliVer = QString::fromLatin1(carla::version());
#else
        const QString cliVer = QStringLiteral("(unlinked)");
#endif
        return { HealthStatus::Err,
                 QString("client %1 vs sim %2 - incompatible RPC").arg(cliVer, simVer),
                 "Install / Update CARLA",
                 [&]() { openInstallerDialog(InstallerMode::InstallSdk); } };
      }
      return { HealthStatus::Ok, "client matches running sim (or not probed yet)",
               QString(), nullptr };
    };

    auto runHealthChecks = [=, &window]() mutable {
      applyResult(rowCarlaRoot, probeCarlaRoot());
      applyResult(rowEngineVer, probeEngineVer());
      applyResult(rowVersionCompat, probeSdkVsSim());
      applyResult(rowPythonApi, probePythonApi());
      applyResult(rowCppApi,    probeCppApi());
      applyResult(rowDiskFree,  probeDiskFree());
      applyResult(rowNvidia,    probeNvidia());
      applyResult(rowRos2,      probeRos2());
      applyResult(rowRosBridge, probeRosBridge());
      applyResult(rowScenarioR, probeScenarioRunner());
      applyResult(rowLeaderbrd, probeLeaderboard());
      applyResult(rowAutoware,  probeAutoware());
      applyResult(rowPlugins,   probePlugins());
      healthLastRun->setText(
        "Last checked: " + QDateTime::currentDateTime().toString("hh:mm:ss"));
      Q_UNUSED(&window);
    };

    QObject::connect(healthRefreshBtn, &QPushButton::clicked, healthCheckPage,
                     [runHealthChecks]() mutable { runHealthChecks(); });

    class FirstShowProbeFilter : public QObject {
     public:
      std::function<void()> runOnce;
      bool done = false;
      bool eventFilter(QObject *, QEvent *ev) override {
        if (!done && ev->type() == QEvent::Show) {
          done = true;
          if (runOnce) QTimer::singleShot(0, [fn = runOnce]() { fn(); });
        }
        return false;
      }
    };
    auto *showFilter = new FirstShowProbeFilter();
    showFilter->setParent(healthCheckPage);
    showFilter->runOnce = [runHealthChecks]() mutable { runHealthChecks(); };
    healthCheckPage->installEventFilter(showFilter);
  }

  validateCarlaRoot();
  populateScenarios();
  refreshRuntimeOptions();
  updateEndpoint();

  // If starting in remote mode, resolve the outbound interface and display
  // link speed in the NET card title immediately — no need to wait for the
  // first refresh cycle.
  if (runtimeIsRemote() && targetHost) {
    const QString h = targetHost->text().trimmed();
    if (!h.isEmpty()) {
      auto ipToLE = [](const QString &ip) -> quint32 {
        const QStringList p = ip.split('.');
        if (p.size() != 4) return 0u;
        bool ok; quint32 r = 0;
        r  = p[0].toUInt(&ok); if (!ok) return 0u;
        r |= p[1].toUInt(&ok) << 8;  if (!ok) return 0u;
        r |= p[2].toUInt(&ok) << 16; if (!ok) return 0u;
        r |= p[3].toUInt(&ok) << 24; if (!ok) return 0u;
        return r;
      };
      const quint32 targetLE = ipToLE(h);
      if (targetLE) {
        QFile rf(QStringLiteral("/proc/net/route"));
        if (rf.open(QIODevice::ReadOnly)) {
          rf.readLine();
          quint32 bestMask = 0;
          while (!rf.atEnd()) {
            const QByteArray raw = rf.readLine();
            const QList<QByteArray> cols = raw.split('\t');
            if (cols.size() < 8) continue;
            const quint32 dest = cols[1].trimmed().toUInt(nullptr, 16);
            const quint32 mask = cols[7].trimmed().toUInt(nullptr, 16);
            if ((targetLE & mask) == (dest & mask)) {
              if (netIface.isEmpty() || mask > bestMask) {
                netIface = QString::fromLatin1(cols[0].trimmed());
                bestMask = mask;
              }
            }
          }
        }
      }
      if (!netIface.isEmpty()) {
        netIfaceForHost = h;
        qint64 linkMbps = 1000;
        QFile sf(QString("/sys/class/net/%1/speed").arg(netIface));
        if (sf.open(QIODevice::ReadOnly)) {
          const qint64 s = sf.readAll().trimmed().toLongLong();
          if (s > 0) linkMbps = s;
        }
        netTitleLabel->setText(
          linkMbps >= 1000
            ? QString("NET (%1 GbE)").arg(linkMbps / 1000)
            : QString("NET (%1M)").arg(linkMbps));
      }
    }
  }

  refreshProcessList();

  {
    QTimer *procPoll = new QTimer(&window);
    procPoll->setInterval(2000);
    QObject::connect(procPoll, &QTimer::timeout, &window,
                     [refreshProcessList]() { refreshProcessList(); });
    procPoll->start();
  }

  if (!trackedCarlaPids.isEmpty()) {
    setSimulationStatus("Initializing");
    killAllCarlaProcesses();
    forceStopTimer->start(60000);
    QTimer::singleShot(1500, &window, [&]() {
      refreshProcessList();
      if (trackedCarlaPids.isEmpty()) {
        forceStopTimer->stop();
        setSimulationStatus("Idle");
      }
    });
  } else {
    setSimulationStatus("Idle");
  }

  {
    // Centred bold heading above the box, as Sense and Actuate have theirs.
    QWidget *consoleColumn = new QWidget();
    QVBoxLayout *consoleColumnLayout = new QVBoxLayout(consoleColumn);
    consoleColumnLayout->setContentsMargins(0, 0, 0, 0);
    consoleColumnLayout->setSpacing(4);
    QLabel *consoleHeading = new QLabel(QStringLiteral("Console"));
    consoleHeading->setAlignment(Qt::AlignCenter);
    consoleHeading->setStyleSheet("font-weight: 700;");
    consoleColumnLayout->addWidget(consoleHeading);
    consoleColumnLayout->addWidget(launchGroup);
    l1->addWidget(consoleColumn, 0, 0);
  }
  l1->addWidget(integrationsGroup, 1, 0);
  l1->addWidget(perfGroup,         2, 0);
  {
    QWidget *statusRow = new QWidget();
    QHBoxLayout *statusRowLayout = new QHBoxLayout(statusRow);
    statusRowLayout->setContentsMargins(0, 0, 0, 0);
    statusRowLayout->addWidget(statusLabel, 0, Qt::AlignLeft | Qt::AlignVCenter);
    statusRowLayout->addStretch(1);
    statusRowLayout->addWidget(apiWarningLabel, 0, Qt::AlignRight | Qt::AlignVCenter);
    l1->addWidget(statusRow, 3, 0);
  }
  l1->setColumnStretch(0, 1);
  l1->setRowStretch(0, 2);
  l1->setRowStretch(1, 3);
  l1->setRowStretch(2, 3);
  l1->setRowStretch(3, 0);
  w1->setLayout(l1);

  QWidget *leftPane = new QWidget();
  QVBoxLayout *leftPaneLayout = new QVBoxLayout();
  leftPaneLayout->setContentsMargins(0, 0, 0, 0);
  QLabel *senseHeading = new QLabel("Sense");
  senseHeading->setAlignment(Qt::AlignCenter);
  senseHeading->setStyleSheet("font-weight: 700;");
  // Cfg at the top left of Sense: the sensor presets (sets of sensors such as BEV + four fisheyes).
  QToolButton *senseCfgBtn = new QToolButton();
  senseCfgBtn->setText(QStringLiteral("Cfg"));
  senseCfgBtn->setPopupMode(QToolButton::InstantPopup);
  QMenu *senseCfgMenu = new QMenu(senseCfgBtn);
  senseCfgBtn->setMenu(senseCfgMenu);
  auto *senseHeadingRow = new QHBoxLayout();
  senseHeadingRow->setContentsMargins(4, 0, 4, 0);
  senseHeadingRow->addWidget(senseCfgBtn, 0, Qt::AlignLeft | Qt::AlignVCenter);
  senseHeadingRow->addWidget(senseHeading, 1);
  senseHeadingRow->addSpacing(senseCfgBtn->sizeHint().width());   // keeps the heading centred
  leftPaneLayout->addLayout(senseHeadingRow);

  QGroupBox *vehicleGroup = new QGroupBox("Vehicle");
  vehicleGroup->setToolTip(
    "Default ego-vehicle settings. Per-POV overrides live on the Actuate "
    "pane (each player can pin its own colour + finish).");
  QFormLayout *vehicleForm = new QFormLayout();
  vehicleForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
  vehicleForm->setHorizontalSpacing(8);
  vehicleForm->setVerticalSpacing(4);
  vehicleForm->setContentsMargins(8, 4, 8, 4);

  QComboBox *vehicleBlueprintCombo = new QComboBox();
  vehicleBlueprintCombo->setToolTip(
    "CARLA blueprint ID (vehicle.* family). Spawns this model as the "
    "ego at simulation start. Refresh from the live BlueprintLibrary "
    "via Apply on the Sense pane.");
  const QStringList kDefaultVehicleBlueprints = {}; // unused — see kCfgVehicles below
  using CfgVehiclePair = QPair<QString, QString>;
  static const QList<CfgVehiclePair> kCfgVehicles = {
    {"Lincoln MKZ 2017",       "vehicle.lincoln.mkz_2017"},
    {"Lincoln MKZ 2020",       "vehicle.lincoln.mkz_2020"},
    {"Mini Cooper S",          "vehicle.mini.cooper_s"},
    {"Dodge Charger",          "vehicle.dodge.charger"},
    {"Dodge Charger (Police)", "vehicle.dodgecop.charger"},
    {"Nissan Patrol",          "vehicle.nissan.patrol"},
    {"Ford Mustang",           "vehicle.ue4.ford.mustang"},
    {"Ford Crown Victoria",    "vehicle.ue4.ford.crown"},
    {"BMW Gran Tourer",        "vehicle.ue4.bmw.grantourer"},
    {"Audi TT",                "vehicle.ue4.audi.tt"},
    {"Mercedes CCC",           "vehicle.ue4.mercedes.ccc"},
    {"Chevrolet Impala",       "vehicle.ue4.chevrolet.impala"},
    {"Ford Ambulance",         "vehicle.ambulance.ford"},
    {"Mercedes Sprinter",      "vehicle.sprinter.mercedes"},
    {"Mitsubishi Fuso",        "vehicle.fuso.mitsubishi"},
    {"Fire Truck",             "vehicle.firetruck.actors"},
    {"Carla Cola",             "vehicle.carlacola.actors"},
    {"Ford Taxi",              "vehicle.taxi.ford"},
  };
  for (const auto &v : kCfgVehicles)
    vehicleBlueprintCombo->addItem(v.first, v.second);
  {
    const QString saved = QSettings().value(
      "vehicle/blueprint", "vehicle.lincoln.mkz_2017").toString();
    bool found = false;
    for (int i = 0; i < vehicleBlueprintCombo->count(); ++i) {
      if (vehicleBlueprintCombo->itemData(i).toString() == saved) {
        vehicleBlueprintCombo->setCurrentIndex(i); found = true; break;
      }
    }
    if (!found) vehicleBlueprintCombo->setCurrentIndex(0);
  }
  QObject::connect(vehicleBlueprintCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
    &window, [vehicleBlueprintCombo](int) {
      QSettings().setValue("vehicle/blueprint",
                           vehicleBlueprintCombo->currentData().toString());
    });
  vehicleForm->addRow("Blueprint:", vehicleBlueprintCombo);

  QHBoxLayout *colorRow = new QHBoxLayout();
  colorRow->setContentsMargins(0, 0, 0, 0);
  QPushButton *colorSwatch = new QPushButton();
  colorSwatch->setFixedSize(60, 22);
  colorSwatch->setToolTip(
    "Click to pick a body colour. Drives CARLA's <code>color</code> "
    "blueprint attribute when spawning the ego.");
  QLabel *colorHexLabel = new QLabel();
  colorHexLabel->setStyleSheet("font-family: monospace; color: #555;");
  auto applyVehicleColor = [colorSwatch, colorHexLabel](const QColor &c) {
    colorSwatch->setStyleSheet(
      QString("QPushButton { background:%1; border:1px solid #888; "
              "border-radius:3px; }").arg(c.name()));
    colorHexLabel->setText(c.name(QColor::HexRgb).toUpper());
  };
  {
    const QString savedHex = QSettings().value("vehicle/color", "#1E1E1E").toString();
    const QColor c(savedHex);
    applyVehicleColor(c.isValid() ? c : QColor("#1E1E1E"));
  }
  QObject::connect(colorSwatch, &QPushButton::clicked, &window,
    [applyVehicleColor]() {
      const QString cur = QSettings().value("vehicle/color", "#1E1E1E").toString();
      QColor picked = QColorDialog::getColor(
        QColor(cur), nullptr, "Vehicle body colour");
      if (picked.isValid()) {
        applyVehicleColor(picked);
        QSettings().setValue("vehicle/color", picked.name(QColor::HexRgb));
      }
    });
  colorRow->addWidget(colorSwatch);
  colorRow->addWidget(colorHexLabel);
  colorRow->addStretch();
  QWidget *colorHost = new QWidget();
  colorHost->setLayout(colorRow);
  vehicleForm->addRow("Colour:", colorHost);

  QComboBox *vehicleFinishCombo = new QComboBox();
  vehicleFinishCombo->addItem("Standard (universal)", "standard");
  vehicleFinishCombo->addItem("Clear-Coat",            "clearcoat");
  vehicleFinishCombo->addItem("Matte",                 "matte");
  vehicleFinishCombo->addItem("Metallic Pearlescent",  "pearl");
  vehicleFinishCombo->addItem("Triple-Coat Show Car",  "triplecoat");
  {
    const QString saved = QSettings().value("vehicle/finish", "standard").toString();
    const int idx = vehicleFinishCombo->findData(saved);
    vehicleFinishCombo->setCurrentIndex(idx >= 0 ? idx : 0);
  }
  auto detectUe5Available = [&]() -> bool {
    const QString root = carla_root_path->text().trimmed();
    if (root.isEmpty()) return false;
    return QFileInfo(root + "/CarlaUE5.sh").exists() ||
           QDir(root + "/CarlaUE5").exists() ||
           QFileInfo(root + "/CarlaUnreal.sh").exists() ||
           QDir(root + "/CarlaUnreal").exists();
  };
  if (!detectUe5Available()) {
    QStandardItemModel *finishModel =
      qobject_cast<QStandardItemModel *>(vehicleFinishCombo->model());
    if (finishModel) {
      for (int i = 1; i < vehicleFinishCombo->count(); ++i) {
        QStandardItem *it = finishModel->item(i);
        if (it) {
          it->setFlags(it->flags() & ~Qt::ItemIsEnabled);
          it->setToolTip(
            "Substrate-only finish. Requires CARLA UE5 + Epic's "
            "Automotive Substrate Materials pack imported. Switch to "
            "the UE5 build of CARLA via Cfg → Install / Update CARLA.");
        }
      }
    }
    if (vehicleFinishCombo->currentData().toString() != "standard") {
      vehicleFinishCombo->setCurrentIndex(0);
    }
  }
  vehicleFinishCombo->setToolTip(
    "Paint finish. Standard works on every CARLA build. The Substrate-"
    "based finishes (Clear-Coat / Matte / Pearlescent / Triple-Coat) "
    "need CARLA's UE5 build with Epic's free Automotive Substrate pack "
    "from Fab.");
  QObject::connect(vehicleFinishCombo,
    QOverload<int>::of(&QComboBox::currentIndexChanged), &window,
    [vehicleFinishCombo](int) {
      QSettings().setValue("vehicle/finish",
                           vehicleFinishCombo->currentData().toString());
    });
  vehicleForm->addRow("Finish:", vehicleFinishCombo);

  QLabel *vehicleFooter = new QLabel(
    "<small style='color:#777'>Per-POV overrides on the Actuate pane.</small>");
  vehicleFooter->setTextFormat(Qt::RichText);
  vehicleForm->addRow("", vehicleFooter);

  vehicleGroup->setLayout(vehicleForm);

  QGroupBox *sensorGroup = new QGroupBox();
  QVBoxLayout *sensorLayout = new QVBoxLayout();

  std::function<void(const QString &)> openSensorConfigDialog;
  // Pauses or resumes every open preview while Assembly (a sensor's configuration) is open.
  std::function<void(bool)> setPreviewsPaused;
  std::function<void()> syncSenseNow;   // the Sense panel and instance mounts follow the previews
  std::function<void(const QString &)> restartTilesForSensor;   // respawn its tiles with new settings
  std::function<void(const QString &)> startSensorPreview;

  struct SensorMountConfig {
    QString framePreset;
    double tx;
    double ty;
    double tz;
    double rx;
    double ry;
    double rz;
  };

  const double vehicleLengthM = 4.90648;
  const double frontCenterXRearBaselinkM = 3.792;
  const double frontCenterYRearBaselinkM = 0.0;
  const double frontCenterZRearBaselinkM = 0.365;

  auto frameOriginRearBaselink = [&](const QString &framePreset) -> std::pair<double, double> {
    if (framePreset == "Rear Baselink") {
      return {0.0, 0.0};
    }
    if (framePreset == "Front Baselink") {
      return {2.776, 0.0};
    }
    if (framePreset == "Vehicle Center") {
      return {1.38724, 0.358};
    }
    if (framePreset == "Rear Center") {
      return {-1.066, 0.0};
    }
    if (framePreset == "Front Center") {
      return {vehicleLengthM - 1.066, 0.0};
    }
    return {0.0, 0.0};
  };

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  // A mount given in one of the frames above, in CARLA's actor frame, whose origin is the "Vehicle
  // Center" frame (the preview tiles mount there): x and z relative to it, y unchanged.
  auto mountInActorFrame = [&](const QString &framePreset, double tx, double ty, double tz) -> cg::Location {
    const auto origin = frameOriginRearBaselink(framePreset);
    const auto centre = frameOriginRearBaselink(QStringLiteral("Vehicle Center"));
    return cg::Location(float(origin.first + tx - centre.first), float(ty), float(origin.second + tz - centre.second));
  };
#endif
  auto frontCenterMountForFrame = [&](const QString &framePreset) -> SensorMountConfig {
    const auto origin = frameOriginRearBaselink(framePreset);
    SensorMountConfig mount;
    mount.framePreset = framePreset;
    mount.tx = frontCenterXRearBaselinkM - origin.first;
    mount.ty = frontCenterYRearBaselinkM;
    mount.tz = frontCenterZRearBaselinkM - origin.second;
    mount.rx = 0.0;
    mount.ry = 0.0;
    mount.rz = 0.0;
    return mount;
  };

  QMap<QString, SensorMountConfig> sensor_mount_configs;
  QMap<QString, int> sensor_instance_count;
  using carla::studio::core::sensor_mount_key;

  struct CameraOptics {
    QString preset = "(Default rectilinear)";
    int    imgW = 800;
    int    imgH = 450;
    double fov = 90.0;
    double lensK = 0.0;
    double lensKcube = 0.0;
    double lensXSize = 0.08;
    double lensYSize = 0.08;
    double lensCircleFalloff = 5.0;
    double lensCircleMultiplier = 1.0;
    double chromaticAberration = 0.0;
    QString sensorPresetId;       // studio::sensors catalogue id, empty = none
    QString profile;              // CARLA post_process_profile, empty = server default
    double sensorTick = 0.0;      // seconds; 0 = leave blueprint default
  };
  QMap<QString, CameraOptics> cameraOpticsByName;

  // Shared by the apply-to-hero spawn and the preview spawn. `full` also sets
  // resolution and sensor_tick; the preview keeps its own size and its 30 fps
  // cap, so it passes false. Attributes a blueprint lacks are skipped.
  [[maybe_unused]] auto applyCameraOptics = [](auto &bp, const CameraOptics &o, bool full) {
    auto trySetAttr = [&](const char *attr, const QString &v) {
      if (bp.ContainsAttribute(attr)) bp.SetAttribute(attr, v.toStdString());
    };
    if (full) {
      trySetAttr("image_size_x", QString::number(o.imgW));
      trySetAttr("image_size_y", QString::number(o.imgH));
      if (o.sensorTick > 0.0) trySetAttr("sensor_tick", QString::number(o.sensorTick, 'f', 6));
    }
    trySetAttr("fov", QString::number(o.fov, 'f', 4));
    trySetAttr("lens_k", QString::number(o.lensK, 'f', 6));
    trySetAttr("lens_kcube", QString::number(o.lensKcube, 'f', 6));
    trySetAttr("lens_x_size", QString::number(o.lensXSize, 'f', 6));
    trySetAttr("lens_y_size", QString::number(o.lensYSize, 'f', 6));
    trySetAttr("lens_circle_falloff", QString::number(o.lensCircleFalloff, 'f', 4));
    trySetAttr("lens_circle_multiplier", QString::number(o.lensCircleMultiplier, 'f', 4));
    trySetAttr("chromatic_aberration_intensity", QString::number(o.chromaticAberration, 'f', 4));
    if (!o.profile.isEmpty()) trySetAttr("post_process_profile", o.profile);
  };

  auto isCameraSensorName = [](const QString &name) -> bool {
    static const QSet<QString> kCameraNames = {
      "RGB", "Depth", "Semantic Seg", "Instance Seg",
      "DVS", "Optical Flow", "Fisheye", "RT Lens"
    };
    return kCameraNames.contains(name);
  };

  struct LensFit {
    double k = 0.0, kcube = 0.0;
    double fov = 90.0;
    double vignetteFalloff = 5.0;
    double vignetteMultiplier = 1.0;
    bool   hasVignette = false;
  };
  auto fitRadialLensCsv = [](const QString &csvText, const QString &nameHint) -> LensFit {
    LensFit out;
    if (nameHint.contains("190")) out.fov = 190;
    else if (nameHint.contains("180")) out.fov = 180;
    else if (nameHint.contains("Fisheye", Qt::CaseInsensitive)) out.fov = 180;
    else out.fov = 90;

    bool inHeader = false;
    QVector<QPair<double, double>> rows;
    QVector<double> vignetteSamples;
    for (const QString &lineRaw : csvText.split('\n', Qt::SkipEmptyParts)) {
      QString line = lineRaw.trimmed();
      if (line.isEmpty() || line.startsWith('#')) continue;
      if (line.startsWith("HEADER_START", Qt::CaseInsensitive)) { inHeader = true; continue; }
      if (line.startsWith("HEADER_END",   Qt::CaseInsensitive)) { inHeader = false; continue; }
      if (inHeader) continue;
      const QStringList parts = line.split(';', Qt::SkipEmptyParts);
      if (parts.size() < 2) continue;
      bool aOk = false, bOk = false;
      const double r  = parts[0].toDouble(&aOk);
      const double rp = parts[1].toDouble(&bOk);
      if (!aOk || !bOk) continue;
      rows.append({ r, rp });
      if (parts.size() >= 3) {
        bool vOk = false;
        const double vv = parts[2].toDouble(&vOk);
        if (vOk) vignetteSamples.append(vv);
      }
    }
    if (rows.size() < 4) return out;

    double Srr = 0, Sr3r3 = 0, Srr3 = 0, Srrp = 0, Sr3rp = 0;
    for (const auto &p : rows) {
      const double r  = p.first;
      const double rp = p.second;
      const double r3 = r * r * r;
      Srr   += r  * r;
      Sr3r3 += r3 * r3;
      Srr3  += r  * r3;
      Srrp  += r  * rp;
      Sr3rp += r3 * rp;
    }
    const double det = Srr * Sr3r3 - Srr3 * Srr3;
    if (std::abs(det) > 1e-12) {
      out.k     = ( Sr3r3 * Srrp  - Srr3  * Sr3rp) / det;
      out.kcube = (-Srr3  * Srrp  + Srr   * Sr3rp) / det;
    }
    if (!vignetteSamples.isEmpty()) {
      out.hasVignette = true;
      double rAtHalf = 1.0;
      for (int i = 0; i < std::min(rows.size(), vignetteSamples.size()); ++i) {
        if (vignetteSamples[i] >= 0.5) { rAtHalf = rows[i].first; break; }
      }
      if (rAtHalf > 0.05 && rAtHalf < 0.99) {
        out.vignetteFalloff = std::log(0.5) / std::log(rAtHalf);
        out.vignetteFalloff = std::max(1.0, std::min(10.0, out.vignetteFalloff));
      }
      out.vignetteMultiplier = 1.0;
    }
    return out;
  };

  const QString sensor_config_dir = QString::fromLocal8Bit(qgetenv("CARLA_WORKSPACE_ROOT")).isEmpty()
    ? QDir::homePath() + "/.carla_studio"
    : QString::fromLocal8Bit(qgetenv("CARLA_WORKSPACE_ROOT")) + "/.carla_studio";
  const QString sensor_config_file_path = sensor_config_dir + "/sensor_mounts.json";

  auto saveSensorMountConfigs = [&]() {
    QDir().mkpath(sensor_config_dir);
    QJsonObject root;
    for (auto it = sensor_mount_configs.constBegin(); it != sensor_mount_configs.constEnd(); ++it) {
      const SensorMountConfig &mount = it.value();
      QJsonObject entry;
      entry.insert("framePreset", mount.framePreset);
      entry.insert("tx", mount.tx);
      entry.insert("ty", mount.ty);
      entry.insert("tz", mount.tz);
      entry.insert("rx", mount.rx);
      entry.insert("ry", mount.ry);
      entry.insert("rz", mount.rz);
      root.insert(it.key(), entry);
    }
    QFile outFile(sensor_config_file_path);
    if (outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      outFile.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
      outFile.close();
    }
  };

  auto loadSensorMountConfigs = [&]() {
    QFile inFile(sensor_config_file_path);
    if (!inFile.open(QIODevice::ReadOnly)) {
      return;
    }
    const QByteArray payload = inFile.readAll();
    inFile.close();
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
      return;
    }
    const QJsonObject root = doc.object();
    for (auto it = root.begin(); it != root.end(); ++it) {
      if (!it.value().isObject()) {
        continue;
      }
      const QJsonObject entry = it.value().toObject();
      SensorMountConfig mount;
      mount.framePreset = entry.value("framePreset").toString("Rear Baselink");
      mount.tx = entry.value("tx").toDouble(0.0);
      mount.ty = entry.value("ty").toDouble(0.0);
      mount.tz = entry.value("tz").toDouble(0.0);
      mount.rx = entry.value("rx").toDouble(0.0);
      mount.ry = entry.value("ry").toDouble(0.0);
      mount.rz = entry.value("rz").toDouble(0.0);
      sensor_mount_configs.insert(it.key(), mount);
    }
  };

  loadSensorMountConfigs();
  auto getOrCreateSensorMount = [&](const QString &sensor_name) -> SensorMountConfig {
    if (!sensor_mount_configs.contains(sensor_name)) {
      sensor_mount_configs.insert(sensor_name, frontCenterMountForFrame("Rear Baselink"));
    }
    return sensor_mount_configs.value(sensor_name);
  };

  class VerticalTitleLabel : public QLabel {
   public:
    explicit VerticalTitleLabel(const QString &t, QWidget *p = nullptr)
        : QLabel(t, p) {
      setAlignment(Qt::AlignCenter);
      setStyleSheet("letter-spacing: 0.5px; font-weight: 400;");
      setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    QSize sizeHint() const override {
      const QFontMetrics fm(font());
      return QSize(fm.height() + 4,
                    fm.horizontalAdvance(text()) + 16);
    }
    QSize minimumSizeHint() const override { return sizeHint(); }
    void paintEvent(QPaintEvent *) override {
      QPainter p(this);
      p.setRenderHint(QPainter::TextAntialiasing);
      p.setPen(palette().color(QPalette::WindowText));
      p.setFont(font());
      p.translate(0, height());
      p.rotate(-90);
      QRect r(0, 0, height(), width());
      p.drawText(r, Qt::AlignCenter, text());
    }
  };
  auto makeVerticalTitle = [&](const QString &title) -> QLabel * {
    return new VerticalTitleLabel(title);
  };

  QIcon sensorAssemblyIcon;
  {
    QPixmap pm(28, 28);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);

    const QColor stroke = app.palette().color(QPalette::ButtonText);
    QPen linePen(stroke, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(linePen);
    p.setBrush(Qt::NoBrush);

    QPainterPath car;
    car.moveTo(4, 24);
    car.lineTo(4, 21);
    car.cubicTo(4, 18, 7, 17, 10, 17);
    car.lineTo(12, 14);
    car.lineTo(20, 14);
    car.lineTo(22, 17);
    car.cubicTo(25, 17, 26, 19, 26, 21);
    car.lineTo(26, 24);
    p.drawPath(car);
    p.drawLine(QPointF(4, 24), QPointF(26, 24));
    p.drawEllipse(QPointF(9, 24), 2.0, 2.0);
    p.drawEllipse(QPointF(21, 24), 2.0, 2.0);
    p.drawLine(QPointF(12, 14), QPointF(12, 17));
    p.drawLine(QPointF(20, 14), QPointF(20, 17));

    p.drawEllipse(QPointF(3.5, 14), 1.6, 1.6);
    p.drawLine(QPointF(3.5, 14), QPointF(8, 5.5));
    p.drawEllipse(QPointF(8, 5.5), 1.4, 1.4);
    p.drawLine(QPointF(8, 5.5), QPointF(12.5, 9.5));
    p.drawLine(QPointF(12.5, 9.5), QPointF(12.5, 11.5));
    p.drawLine(QPointF(12.5, 11.5), QPointF(11.0, 13.0));
    p.drawLine(QPointF(12.5, 11.5), QPointF(14.0, 13.0));

    const QPointF gc(21.5, 6.0);
    const double rIn = 2.4, rOut = 3.5;
    for (int i = 0; i < 8; ++i) {
      const double a = i * (M_PI / 4.0);
      p.drawLine(QPointF(gc.x() + rIn * std::cos(a),
                          gc.y() + rIn * std::sin(a)),
                  QPointF(gc.x() + rOut * std::cos(a),
                          gc.y() + rOut * std::sin(a)));
    }
    p.drawEllipse(gc, rIn, rIn);
    p.setBrush(stroke);
    p.drawEllipse(gc, 0.7, 0.7);
    p.setBrush(Qt::NoBrush);

    sensorAssemblyIcon = QIcon(pm);
  }

  QWidget *previewDock = nullptr;   // the Previews window: its own top-level window, never docked
  QMenu *previewWindowFileMenu = nullptr;
  std::function<void(const QString &)> addPreviewTileByName;
  std::function<void()> relayoutPreviewTiles;

  // Sensors that auto-expand to 4 directional instances when count > 1.
  // The Nth instance uses the Nth name from this list for spawning/preview.
  const QMap<QString, QStringList> kDirectionalSensors = {
    {"Fisheye", {"Fisheye Front", "Fisheye Rear", "Fisheye Left", "Fisheye Right"}},
    {"RGB",     {"Camera Front",  "Camera Rear",  "Camera Left",  "Camera Right"}},
    {"Sonar",   {"Sonar Front",   "Sonar Rear",   "Sonar Left",   "Sonar Right"}},
  };

  auto makeCompactCategory = [&](const QString &title, const QStringList &sensorNames, QLabel *countText,
                                 std::vector<QCheckBox *> &checks, std::vector<QPushButton *> &gears,
                                 std::vector<QPushButton *> &pluses, std::vector<QLabel *> &sensor_count_labels,
                                 std::vector<int> &sensor_counts) {
    QGroupBox *box = new QGroupBox();
    QHBoxLayout *row = new QHBoxLayout();

    QGridLayout *titleColumn = new QGridLayout();
    titleColumn->setContentsMargins(0, 0, 0, 0);
    titleColumn->setSpacing(0);
    titleColumn->addWidget(countText, 0, 0,
                            Qt::AlignTop | Qt::AlignHCenter);
    titleColumn->addWidget(makeVerticalTitle(title), 0, 0,
                            Qt::AlignVCenter | Qt::AlignHCenter);
    QWidget *titleColumnHost = new QWidget();
    titleColumnHost->setLayout(titleColumn);
    titleColumnHost->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    row->setContentsMargins(2, 2, 6, 2);
    row->addWidget(titleColumnHost);

    QVBoxLayout *inner = new QVBoxLayout();
    for (const QString &sensor_name : sensorNames) {
      QHBoxLayout *sensorRow = new QHBoxLayout();
      QCheckBox *sensorCheck = new QCheckBox(sensor_name);
      sensorCheck->setStyleSheet(
        "QCheckBox { spacing: 0; padding-right: 0; }"
        "QCheckBox::indicator { margin: 0; }");
      sensorCheck->setProperty("sensor_name", sensor_name);
      sensorCheck->setText("");

      QPushButton *sensorGear = new QPushButton();
      sensorGear->setIcon(sensorAssemblyIcon);
      sensorGear->setIconSize(QSize(20, 20));
      sensorGear->setToolTip("Configure sensor mount, transform, and preset.");
      QPushButton *sensorPlus = new QPushButton("±");
      sensorPlus->setToolTip("Left-click: add one  ·  Right-click: remove one");
      sensorPlus->setContextMenuPolicy(Qt::CustomContextMenu);
      QLabel *sensorNameLabel = new QLabel(sensor_name);
      sensorNameLabel->setTextInteractionFlags(Qt::NoTextInteraction);
      QLabel *sensor_count = new QLabel("x0");
      sensorGear->setFixedWidth(30);
      sensorPlus->setFixedSize(16, 16);
      sensorPlus->setStyleSheet(
        "QPushButton { padding: 0; margin: 0; border: 1px solid #b0b0b0; "
        "  border-radius: 2px; font-size: 11px; }");
      sensor_count->setMinimumWidth(30);
      sensor_count->setAlignment(Qt::AlignCenter);
      sensorGear->setEnabled(false);
      QObject::connect(sensorGear, &QPushButton::clicked, &window, [&, sensor_name]() {
        if (openSensorConfigDialog) {
          openSensorConfigDialog(sensor_name);
        }
      });
      sensorNameLabel->installEventFilter(new QObject(sensorNameLabel));
      QObject::connect(sensorCheck, &QCheckBox::toggled, sensorNameLabel,
                        [sensorNameLabel](bool checked) {
        sensorNameLabel->setStyleSheet(checked ? "" : "color: #999;");
      });
      sensorNameLabel->setStyleSheet("color: #999;");
      class _LabelClickToggle : public QObject {
       public:
        QCheckBox *target;
        _LabelClickToggle(QCheckBox *t, QObject *p) : QObject(p), target(t) {}
        bool eventFilter(QObject *, QEvent *e) override {
          if (e->type() == QEvent::MouseButtonRelease && target) {
            target->setChecked(!target->isChecked());
            return true;
          }
          return false;
        }
      };
      sensorNameLabel->installEventFilter(new _LabelClickToggle(sensorCheck, sensorNameLabel));
      sensorNameLabel->setCursor(Qt::PointingHandCursor);

      checks.push_back(sensorCheck);
      gears.push_back(sensorGear);
      pluses.push_back(sensorPlus);
      sensor_count_labels.push_back(sensor_count);
      sensor_counts.push_back(0);
      sensor_count->setVisible(false);
      QPushButton *sensorPreview = new QPushButton("⊞");
      sensorPreview->setFixedSize(16, 16);
      sensorPreview->setStyleSheet(
        "QPushButton { padding: 0; margin: 0; border: 1px solid #b0b0b0; "
        "  border-radius: 2px; font-size: 11px; }");
      sensorPreview->setToolTip(QString(
        "Open a live preview tile for this sensor (%1).").arg(sensor_name));
      QObject::connect(sensorPreview, &QPushButton::clicked, &window,
        [&, sensor_name]() {
          // For directional sensors expand to the first N named instances.
          const QStringList dirs = kDirectionalSensors.value(sensor_name);
          const int cnt = dirs.isEmpty() ? 1 : std::max(1, sensor_instance_count.value(sensor_name, 1));
          if (!dirs.isEmpty()) {
            for (int d = 0; d < std::min(cnt, static_cast<int>(dirs.size())); ++d) {
              addPreviewTileByName(dirs[d]);
              if (startSensorPreview) startSensorPreview(dirs[d]);
            }
          } else {
            addPreviewTileByName(sensor_name);
            if (startSensorPreview) startSensorPreview(sensor_name);
          }
          previewDock->show();
          previewDock->raise();
        });
      sensorRow->addWidget(sensorCheck);
      sensorRow->addWidget(sensorPlus);
      sensorRow->addWidget(sensorNameLabel, 1);
      sensorRow->addWidget(sensorGear);
      sensorRow->addWidget(sensorPreview);
      inner->addLayout(sensorRow);
    }

    row->addLayout(inner, 1);
    box->setLayout(row);
    return box;
  };

  std::vector<QCheckBox *> cameraChecks;
  std::vector<QPushButton *> cameraGears;
  std::vector<QPushButton *> cameraPluses;
  std::vector<QLabel *> cameraSensorCountLabels;
  std::vector<int> cameraSensorCounts;
  QLabel *cameraCountLabel = new VerticalTitleLabel("×0");
  QGroupBox *cameraCategory = makeCompactCategory("Camera", QStringList()
    << "RGB" << "Depth" << "Semantic Seg" << "Instance Seg" << "DVS" << "Optical Flow" << "Fisheye"
    << "RT Lens" << "Camera Cabin",
    cameraCountLabel, cameraChecks, cameraGears, cameraPluses, cameraSensorCountLabels, cameraSensorCounts);
  sensorLayout->addWidget(cameraCategory);

  std::vector<QCheckBox *> radarChecks;
  std::vector<QPushButton *> radarGears;
  std::vector<QPushButton *> radarPluses;
  std::vector<QLabel *> radarSensorCountLabels;
  std::vector<int> radarSensorCounts;
  QLabel *radarCountLabel = new VerticalTitleLabel("×0");
  QGroupBox *radarCategory = makeCompactCategory("RADAR", QStringList()
    << "Front" << "Rear" << "Long-Range",
    radarCountLabel, radarChecks, radarGears, radarPluses, radarSensorCountLabels, radarSensorCounts);
  sensorLayout->addWidget(radarCategory);

  std::vector<QCheckBox *> lidarChecks;
  std::vector<QPushButton *> lidarGears;
  std::vector<QPushButton *> lidarPluses;
  std::vector<QLabel *> lidarSensorCountLabels;
  std::vector<int> lidarSensorCounts;
  QLabel *lidarCountLabel = new VerticalTitleLabel("×0");
  QGroupBox *lidarCategory = makeCompactCategory("LiDAR", QStringList()
    << "Ray Cast" << "Semantic" << "Roof 360" << "HSS Lidar",
    lidarCountLabel, lidarChecks, lidarGears, lidarPluses, lidarSensorCountLabels, lidarSensorCounts);
  sensorLayout->addWidget(lidarCategory);

  std::vector<QCheckBox *> navChecks;
  std::vector<QPushButton *> navGears;
  std::vector<QPushButton *> navPluses;
  std::vector<QLabel *> navSensorCountLabels;
  std::vector<int> navSensorCounts;
  QLabel *navCountLabel = new VerticalTitleLabel("×0");
  QGroupBox *navCategory = makeCompactCategory("NAV", QStringList()
    << "GNSS" << "IMU",
    navCountLabel, navChecks, navGears, navPluses, navSensorCountLabels, navSensorCounts);
  sensorLayout->addWidget(navCategory);

  std::vector<QCheckBox *> gtChecks;
  std::vector<QPushButton *> gtGears;
  std::vector<QPushButton *> gtPluses;
  std::vector<QLabel *> gtSensorCountLabels;
  std::vector<int> gtSensorCounts;
  QLabel *gtCountLabel = new VerticalTitleLabel("×0");
  QGroupBox *groundTruthCategory = makeCompactCategory("GT", QStringList()
    << "Collision" << "Lane Invasion" << "Obstacle",
    gtCountLabel, gtChecks, gtGears, gtPluses, gtSensorCountLabels, gtSensorCounts);
  sensorLayout->addWidget(groundTruthCategory);

  std::vector<QCheckBox *> sonarChecks;
  std::vector<QPushButton *> sonarGears;
  std::vector<QPushButton *> sonarPluses;
  std::vector<QLabel *> sonarSensorCountLabels;
  std::vector<int> sonarSensorCounts;
  QLabel *sonarCountLabel = new VerticalTitleLabel("×0");
  QGroupBox *sonarCategory = makeCompactCategory("Sonar", QStringList()
    << "Sonar",
    sonarCountLabel, sonarChecks, sonarGears, sonarPluses, sonarSensorCountLabels, sonarSensorCounts);
  sensorLayout->addWidget(sonarCategory);

  QGroupBox *rosPseudoCategory = new QGroupBox("ros-bridge");
  rosPseudoCategory->setToolTip(
    "<b>ros-bridge Pseudo-Sensors</b><br>"
    "Virtual publishers the <a "
    "href=\"https://github.com/carla-simulator/ros-bridge\">ros-bridge</a> "
    "package synthesises from CARLA's world state - <i>not</i> CARLA "
    "blueprints, they don't spawn actors in the simulator. ros-bridge "
    "supports both ROS 1 and ROS 2; CARLA's native <code>--ros2</code> "
    "publishers don't generate these (they emit raw blueprint topics "
    "via DDS directly, no bridge layer).<br><br>"
    "Toggles persist regardless of whether ros-bridge is currently "
    "running - they're written into the bridge's <code>objects.json</code> "
    "alongside your real sensors at launch time.");
  QGridLayout *rosPseudoGrid = new QGridLayout();
  rosPseudoGrid->setHorizontalSpacing(10);
  rosPseudoGrid->setVerticalSpacing(2);
  rosPseudoGrid->setContentsMargins(6, 4, 6, 4);

  struct PseudoSensor {
    const char *id;
    const char *label;
    const char *topic;
    const char *msgType;
    const char *purpose;
  };
  static const PseudoSensor kPseudoSensors[] = {
    { "odometry",      "Odometry",       "/odometry",
      "nav_msgs/Odometry",
      "Ego vehicle pose + twist derived from CARLA's actor transform. "
      "The standard input for AV planning stacks." },
    { "speedometer",   "Speedometer",    "/speedometer",
      "std_msgs/Float32",
      "Scalar ground-speed of the ego in m/s." },
    { "map",           "Map",            "/map",
      "std_msgs/String",
      "OpenDRIVE map XML for the currently-loaded world. Latched "
      "once at start so late subscribers still receive it." },
    { "object_array",  "Object List",    "/objects",
      "derived_object_msgs/ObjectArray",
      "Bounding-box list of every actor in the world (vehicles, "
      "walkers, props). Useful for closed-loop perception evaluation." },
    { "marker",        "Markers",        "/markers",
      "visualization_msgs/Marker",
      "RViz-friendly marker stream - bounding boxes and pose arrows "
      "for visualisation only." },
    { "traffic_lights","Traffic Lights", "/traffic_lights/{status,info}",
      "carla_msgs/CarlaTrafficLight*",
      "Per-junction traffic light state and metadata. Required by "
      "Autoware's intersection-handling stack." },
    { "actor_list",    "Actor List",     "/actor_list",
      "carla_msgs/CarlaActorList",
      "Flat list of every actor + their type/role. The minimal feed "
      "for inspection tooling (rqt, custom dashboards)." },
  };

  QSettings rosPseudoSettings;
  std::vector<QCheckBox *> rosPseudoChecks;
  rosPseudoChecks.reserve(7);
  for (size_t i = 0; i < sizeof(kPseudoSensors) / sizeof(kPseudoSensors[0]); ++i) {
    const auto &p = kPseudoSensors[i];
    QCheckBox *cb = new QCheckBox(p.label);
    const QString key = QString("ros/pseudo/%1").arg(p.id);
    cb->setChecked(rosPseudoSettings.value(key, false).toBool());
    cb->setToolTip(QString(
      "<b>%1</b><br>"
      "<small>Topic: <code>%2</code><br>"
      "Type: <code>%3</code></small><br><br>%4")
      .arg(p.label).arg(p.topic).arg(p.msgType).arg(p.purpose));
    QObject::connect(cb, &QCheckBox::toggled, &window, [key](bool on) {
      QSettings().setValue(key, on);
    });
    rosPseudoGrid->addWidget(cb, static_cast<int>(i / 2), static_cast<int>(i % 2));
    rosPseudoChecks.push_back(cb);
  }
  rosPseudoCategory->setLayout(rosPseudoGrid);
  rosPseudoCategory->setVisible(false);

  QPushButton *previewSensorsBtn = new QPushButton("⊞ Preview");
  previewSensorsBtn->setVisible(false);
  sensorGroup->setLayout(sensorLayout);
  leftPaneLayout->addWidget(sensorGroup, 1);

  QHBoxLayout *sensorActionsRow = new QHBoxLayout();
  QPushButton *applySensorsBtn = new QPushButton("⚡ Apply");
  simRequiredButtons.push_back(applySensorsBtn);
  QPushButton *saveLayoutBtn   = new QPushButton("Save");
  QPushButton *loadLayoutBtn   = new QPushButton("Load");
  QPushButton *exportYamlBtn   = new QPushButton("YAML");
  for (QPushButton *b : {applySensorsBtn, saveLayoutBtn, loadLayoutBtn, exportYamlBtn}) {
    b->setFixedHeight(28);
  }
  applySensorsBtn->setToolTip("Spawn every enabled sensor × N at the configured "
                              "mount transform, attached to the hero vehicle. "
                              "Applies camera optics to the blueprint.");
  saveLayoutBtn->setToolTip("Write the full sensor layout (mounts + counts + "
                            "optics) to JSON.");
  loadLayoutBtn->setToolTip("Restore a sensor layout JSON saved earlier.");
  exportYamlBtn->setToolTip("Export the enabled sensors as a Scenario Runner "
                            "YAML block (sensors:).");
  sensorActionsRow->addWidget(applySensorsBtn);
  sensorActionsRow->addWidget(saveLayoutBtn);
  sensorActionsRow->addWidget(loadLayoutBtn);
  sensorActionsRow->addWidget(exportYamlBtn);
  leftPaneLayout->addLayout(sensorActionsRow);
  leftPane->setLayout(leftPaneLayout);

  QWidget *rightPane = new QWidget();
  QVBoxLayout *rightPaneLayout = new QVBoxLayout();
  rightPaneLayout->setContentsMargins(0, 0, 0, 0);
  QLabel *actuateHeading = new QLabel("Actuate");
  actuateHeading->setAlignment(Qt::AlignCenter);
  actuateHeading->setStyleSheet("font-weight: 700;");
  rightPaneLayout->addWidget(actuateHeading);
  QGroupBox *actuateGroup = new QGroupBox();
  QVBoxLayout *actuateLayout = new QVBoxLayout();

  struct ProtocolDef {
    const char *name;
    const char *tooltip;
    enum class Detector {
      None, Ros, Can, SomeIp, Tsn,
      Lin, FlexRay, Most, AutomotiveEth, Grpc, Dsrc, CellularV2x, Xcp
    };
    Detector detector;
  };
  static const std::array<ProtocolDef, 12> kProtocols = {{
    { "LIN",
      "Local Interconnect Network - low-speed in-vehicle bus (~20 Kbps). "
      "Window controls, seat modules, climate systems. Always subordinate "
      "to CAN (master/slave). Detected via sllin kernel module, lin* "
      "network interfaces, PEAK plin* devices, or LIN daemon processes.",
      ProtocolDef::Detector::Lin },
    { "FlexRay",
      "Deterministic time-triggered bus (up to 10 Mbps). Drive-by-wire and "
      "safety-critical control. Now declining — being replaced by Automotive "
      "Ethernet. Detected via flexray kernel module, Peak/Vector FlexRay "
      "hardware, or CANoe/CANalyzer processes.",
      ProtocolDef::Detector::FlexRay },
    { "MOST",
      "Media Oriented Systems Transport - infotainment audio/video, often "
      "fiber-based. Mostly legacy; Ethernet has taken over. Detected via "
      "INIC USB devices, mostd daemon, or /dev/most* character devices.",
      ProtocolDef::Detector::Most },
    { "Automotive Eth",
      "Automotive Ethernet (100BASE-T1, 1000BASE-T1, …). The modern "
      "high-bandwidth backbone: 100 Mbps → multi-Gbps. Replacing "
      "CAN/FlexRay for sensor data (cameras, radar), central compute, "
      "ADAS/AV systems. Detected via 100BASE-T1/1000BASE-T1 PHY drivers, "
      "Open Alliance SPI adapters, or AVB/TSN bridge daemons.",
      ProtocolDef::Detector::AutomotiveEth },
    { "TSN",
      "Time-Sensitive Networking - extension of Ethernet with "
      "deterministic timing. Guarantees latency and synchronisation for "
      "real-time control over Ethernet, safety-critical AV pipelines. "
      "Think \"Ethernet that behaves like FlexRay, but faster\". "
      "Live-detected via tc qdisc (taprio / etf / mqprio) on this host.",
      ProtocolDef::Detector::Tsn },
    { "ROS",
      "Robot Operating System (ROS 2) - autonomy middleware. Uses DDS "
      "under the hood for real-time pub/sub with QoS. Live-detected "
      "on this machine via ros2 on PATH + topic flow.",
      ProtocolDef::Detector::Ros },
    { "SOME/IP",
      "Scalable service-Oriented MiddlewarE over IP - AUTOSAR Adaptive "
      "standard. RPC + pub/sub over IP; production-grade equivalent of "
      "ROS-style messaging in many OEM stacks. Live-detected via "
      "vsomeipd process / libvsomeip on this host.",
      ProtocolDef::Detector::SomeIp },
    { "gRPC",
      "Google RPC over HTTP/2 - high-performance RPC. Not automotive-"
      "specific but increasingly used in internal microservices and "
      "cloud-connected vehicle systems (software-defined vehicles). "
      "Detected via libgrpc install, active listeners on port 50051, "
      "or gRPC-enabled bridge processes.",
      ProtocolDef::Detector::Grpc },
    { "DSRC",
      "Dedicated Short-Range Communications - early V2X standard "
      "(802.11p-based). Vehicle-to-vehicle / vehicle-to-infrastructure "
      "messaging. Detected via 802.11p/OCB-mode wireless interface, "
      "waved/wsmd daemon, or 5.9 GHz PHY capability.",
      ProtocolDef::Detector::Dsrc },
    { "Cellular-V2X",
      "Cellular V2X (LTE / 5G) - replacing DSRC in many regions. "
      "Cooperative driving, traffic coordination, safety messaging. "
      "Detected via ModemManager, C-V2X modem devices (cdc-wdm*, "
      "qcqmi*), or cv2x_daemon process.",
      ProtocolDef::Detector::CellularV2x },
    { "XCP",
      "Universal Measurement and Calibration Protocol - ECU tuning and "
      "calibration. Works over CAN, Ethernet (port 27015). Important in "
      "HIL/SIL setups tied to CARLA. Detected via XCP-on-Ethernet "
      "listener, xcpd/xcp_server process, or active CAN interface.",
      ProtocolDef::Detector::Xcp },
    { "CAN",
      "Controller Area Network - the canonical in-vehicle bus (~1 Mbps "
      "classic, up to 8 Mbps for CAN FD). Carries body/powertrain/ADAS "
      "signals and hosts higher-level protocols like UDS and XCP. "
      "Live-detected via the can0/vcan0 interface state on this machine.",
      ProtocolDef::Detector::Can },
  }};

  struct ProtocolWidget {
    QLabel *dot;
    QLabel *text;
    ProtocolDef::Detector detector;
    QString solidColor;
    bool    blinkActive = false;
  };
  std::array<ProtocolWidget, 12> protocolWidgets;

  QGridLayout *interfaceGrid = new QGridLayout();
  interfaceGrid->setContentsMargins(2, 2, 2, 2);
  interfaceGrid->setHorizontalSpacing(14);
  interfaceGrid->setVerticalSpacing(4);

  auto dotStyle = [](const QString &background) {
    return QString(
      "background-color: %1; border-radius: 6px; border: 1px solid #616161;")
      .arg(background);
  };

  for (int i = 0; i < 12; ++i) {
    const auto &p = kProtocols[static_cast<size_t>(i)];
    QWidget *cell = new QWidget();
    cell->setToolTip(QString::fromUtf8(p.tooltip));
    QHBoxLayout *cellLayout = new QHBoxLayout(cell);
    cellLayout->setContentsMargins(0, 0, 0, 0);
    cellLayout->setSpacing(5);

    QLabel *dot = new QLabel();
    dot->setFixedSize(12, 12);
    dot->setStyleSheet(dotStyle("#7A869A"));
    cellLayout->addWidget(dot);

    QLabel *text = new QLabel(QString::fromUtf8(p.name));
    text->setStyleSheet("font-size: 11px;");
    cellLayout->addWidget(text);
    cellLayout->addStretch();

    interfaceGrid->addWidget(cell, i / 6, i % 6);
    protocolWidgets[static_cast<size_t>(i)] = { dot, text, p.detector };
  }

  auto findDotForDetector = [&](ProtocolDef::Detector d) -> ProtocolWidget * {
    for (auto &w : protocolWidgets) {
      if (w.detector == d) return &w;
    }
    return nullptr;
  };

  auto setCanIndicatorColor = [&](const QString &hexColor, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Can)) {
      w->solidColor = hexColor;
      w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hexColor));
    }
  };

  std::function<void(bool)> g_setRosToolsMenuVisible;

  auto setRosIndicatorColor = [&](const QString &hexColor, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Ros)) {
      w->solidColor = hexColor;
      w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hexColor));
    }
  };

  auto setSomeIpIndicatorColor = [&](const QString &hexColor, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::SomeIp)) {
      w->solidColor = hexColor;
      w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hexColor));
    }
  };

  auto setTsnIndicatorColor = [&](const QString &hexColor) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Tsn))
      w->dot->setStyleSheet(dotStyle(hexColor));
  };

  QLabel *rosTextLabel = protocolWidgets[5].text;
  QLabel *canTextLabel = protocolWidgets[11].text;
  QWidget *rosStatusIndicator = protocolWidgets[5].dot;
  QWidget *canStatusIndicator = protocolWidgets[11].dot;

  auto refreshCanInterfaceState = [&]() {
    QProcess canProbe;
    canProbe.start("/bin/bash", QStringList() << "-lc"
      << "iface=$(ls /sys/class/net 2>/dev/null | grep -E '^(can|vcan)[0-9]+' | head -n1); "
         "if [ -z \"$iface\" ]; then echo missing; else "
         "state=$(cat /sys/class/net/$iface/operstate 2>/dev/null || echo down); "
         "rx=$(cat /sys/class/net/$iface/statistics/rx_packets 2>/dev/null || echo 0); "
         "tx=$(cat /sys/class/net/$iface/statistics/tx_packets 2>/dev/null || echo 0); "
         "echo \"$iface $state $rx $tx\"; fi");
    canProbe.waitForFinished(800);

    const QString result = QString::fromLocal8Bit(canProbe.readAllStandardOutput()).trimmed();
    if (result == "missing" || result.isEmpty()) {
      canTextLabel->setEnabled(false);
      canTextLabel->setToolTip("CAN not configured: expected can0/vcan0.");
      setCanIndicatorColor("#FDD835");
      canStatusIndicator->setToolTip("CAN not configured");
      return;
    }

    const QStringList fields = result.split(' ', Qt::SkipEmptyParts);
    if (fields.size() < 4) {
      canTextLabel->setEnabled(false);
      canTextLabel->setToolTip("Unable to parse CAN interface status.");
      setCanIndicatorColor("#FDD835");
      canStatusIndicator->setToolTip("CAN status unknown");
      return;
    }

    const QString iface = fields[0];
    const QString state = fields[1];
    bool okRx = false;
    bool okTx = false;
    const qint64 rxPackets = fields[2].toLongLong(&okRx);
    const qint64 txPackets = fields[3].toLongLong(&okTx);
    const bool hasSignal = (okRx && okTx && (rxPackets > 0 || txPackets > 0));

    canTextLabel->setEnabled(true);
    if (state == "up" && hasSignal) {
      setCanIndicatorColor("#2E7D32", true);
      canStatusIndicator->setToolTip(QString("%1 active (rx=%2, tx=%3)").arg(iface).arg(rxPackets).arg(txPackets));
      canTextLabel->setToolTip(QString("%1 active and receiving CAN signal").arg(iface));
    } else {
      setCanIndicatorColor("#C62828");
      canStatusIndicator->setToolTip(QString("%1 configured but inactive (state=%2, rx=%3, tx=%4)")
                                     .arg(iface)
                                     .arg(state)
                                     .arg(okRx ? QString::number(rxPackets) : QString("?"))
                                     .arg(okTx ? QString::number(txPackets) : QString("?")));
      canTextLabel->setToolTip(QString("%1 configured but not active").arg(iface));
    }
  };

  auto refreshRosInterfaceState = [&]() {
    QProcess rosProbe;
    rosProbe.start("/bin/bash", QStringList() << "-lc"
      << "if [ -n \"$CARLA_STUDIO_ROS_PATH\" ] && [ -f \"$CARLA_STUDIO_ROS_PATH/setup.bash\" ]; then "
           "source \"$CARLA_STUDIO_ROS_PATH/setup.bash\" 2>/dev/null; fi; "
         "if command -v ros2 >/dev/null 2>&1 || [ -n \"$ROS_DISTRO\" ] || ls /opt/ros/* >/dev/null 2>&1; then "
           "if pgrep -f 'ros2|roscore|dds|fastdds' >/dev/null 2>&1; then "
             "if command -v ros2 >/dev/null 2>&1 && timeout 2s ros2 topic list 2>/dev/null "
               "| grep -Ev '^/(parameter_events|rosout)$' | grep -q .; then echo active; "
             "else echo running; fi; "
           "else echo installed; fi; "
         "else echo missing; fi");
    rosProbe.waitForFinished(800);
    const QString rosState = QString::fromLocal8Bit(rosProbe.readAllStandardOutput()).trimmed();
    if (rosState == "active") {
      setRosIndicatorColor("#2E7D32", true);
      rosTextLabel->setEnabled(true);
      rosTextLabel->setToolTip("ROS2 runtime active with topic flow");
      rosStatusIndicator->setToolTip("ROS2 active");
    } else if (rosState == "running") {
      setRosIndicatorColor("#FDD835");
      rosTextLabel->setEnabled(true);
      rosTextLabel->setToolTip("ROS2 runtime detected, no active topic flow");
      rosStatusIndicator->setToolTip("ROS2 running");
    } else if (rosState == "installed") {
      setRosIndicatorColor("#FDD835");
      rosTextLabel->setEnabled(true);
      rosTextLabel->setToolTip("ROS2 installed but runtime not active");
      rosStatusIndicator->setToolTip("ROS2 installed");
    } else {
      setRosIndicatorColor("#C62828");
      rosTextLabel->setEnabled(false);
      rosTextLabel->setToolTip("ROS2 not installed");
      rosStatusIndicator->setToolTip("ROS2 not installed");
    }
    if (g_setRosToolsMenuVisible) {
      g_setRosToolsMenuVisible(rosState != "missing");
    }
  };

  auto refreshSomeIpState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      << "if pgrep -f '(vsomeipd|someipd)' >/dev/null 2>&1; then "
           "if ss -lun 2>/dev/null | grep -Eq ':30490(\\\\b|[^0-9])'; then echo traffic; "
           "else echo daemon; fi; "
         "elif ldconfig -p 2>/dev/null | grep -qi 'libvsomeip'; then echo installed; "
         "else echo missing; fi");
    p.waitForFinished(800);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::SomeIp);
    if (!w) return;
    if (state == "traffic") {
      setSomeIpIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("vsomeipd running with SD socket on UDP :30490");
    } else if (state == "daemon") {
      setSomeIpIndicatorColor("#FDD835");
      w->dot->setToolTip("vsomeipd running, no SOME/IP traffic observed "
                         "(no UDP :30490 listener)");
    } else if (state == "installed") {
      setSomeIpIndicatorColor("#FDD835");
      w->dot->setToolTip("libvsomeip installed, vsomeipd not running");
    } else {
      setSomeIpIndicatorColor("#7A869A");
      w->dot->setToolTip("SOME/IP runtime not detected on this host");
    }
  };

  auto refreshTsnState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      << "if tc qdisc show 2>/dev/null | grep -Eiq 'taprio|^qdisc etf|mqprio'; then echo active; "
         "elif tc qdisc help 2>&1 | grep -qi taprio; then echo capable; "
         "else echo missing; fi");
    p.waitForFinished(800);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::Tsn);
    if (!w) return;
    if (state == "active") {
      setTsnIndicatorColor("#2E7D32");
      w->dot->setToolTip("TSN qdisc (taprio / etf / mqprio) configured");
    } else if (state == "capable") {
      setTsnIndicatorColor("#FDD835");
      w->dot->setToolTip("Kernel supports TSN qdiscs, none currently installed");
    } else {
      setTsnIndicatorColor("#7A869A");
      w->dot->setToolTip("TSN qdisc support not detected on this host");
    }
  };

  QTimer *canStatusTimer = new QTimer(&window);
  QObject::connect(canStatusTimer, &QTimer::timeout, &window, [&]() { refreshCanInterfaceState(); });
  canStatusTimer->start(2000);
  refreshCanInterfaceState();

  QTimer *rosStatusTimer = new QTimer(&window);
  QObject::connect(rosStatusTimer, &QTimer::timeout, &window, [&]() { refreshRosInterfaceState(); });
  rosStatusTimer->start(2000);
  refreshRosInterfaceState();

  QTimer *someIpStatusTimer = new QTimer(&window);
  QObject::connect(someIpStatusTimer, &QTimer::timeout, &window, [&]() { refreshSomeIpState(); });
  someIpStatusTimer->start(10000);
  refreshSomeIpState();

  QTimer *tsnStatusTimer = new QTimer(&window);
  QObject::connect(tsnStatusTimer, &QTimer::timeout, &window, [&]() { refreshTsnState(); });
  tsnStatusTimer->start(10000);
  refreshTsnState();

  // ── LIN ──────────────────────────────────────────────────────────────────
  auto setLinIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Lin)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshLinState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // sllin = Linux LIN-over-serial driver; lin* network interfaces;
      // PEAK plin devices; LIN daemon processes.
      << "if lsmod 2>/dev/null | grep -qi 'sllin'; then "
           "iface=$(ls /sys/class/net 2>/dev/null | grep -E '^lin[0-9]+' | head -1); "
           "if [ -n \"$iface\" ]; then "
             "rx=$(cat /sys/class/net/$iface/statistics/rx_packets 2>/dev/null || echo 0); "
             "tx=$(cat /sys/class/net/$iface/statistics/tx_packets 2>/dev/null || echo 0); "
             "if [ \"$rx\" -gt 0 ] || [ \"$tx\" -gt 0 ]; then echo \"active $iface $rx $tx\"; "
             "else echo configured; fi; "
           "else echo sllin; fi; "
         "elif ls /dev/plin* 2>/dev/null | head -1 | grep -q plin; then echo hardware; "
         "elif pgrep -f '(lin_daemon|lind|linnodemon)' >/dev/null 2>&1; then echo daemon; "
         "elif lsusb 2>/dev/null | grep -qiE '0374:001[23]'; then echo hardware; "
         "else echo missing; fi");
    p.waitForFinished(1000);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::Lin);
    if (!w) return;
    if (state.startsWith("active")) {
      const QStringList f = state.split(' ', Qt::SkipEmptyParts);
      setLinIndicatorColor("#2E7D32", true);
      w->dot->setToolTip(QString("LIN active on %1 (rx=%2 tx=%3)")
        .arg(f.size() > 1 ? f[1] : "lin0")
        .arg(f.size() > 2 ? f[2] : "?")
        .arg(f.size() > 3 ? f[3] : "?"));
    } else if (state == "configured" || state == "sllin") {
      setLinIndicatorColor("#FDD835");
      w->dot->setToolTip("sllin module loaded, no LIN traffic detected");
    } else if (state == "hardware" || state == "daemon") {
      setLinIndicatorColor("#FDD835");
      w->dot->setToolTip("LIN hardware/daemon present, interface not active");
    } else {
      setLinIndicatorColor("#7A869A");
      w->dot->setToolTip("LIN not detected (no sllin, no plin device, no daemon)");
    }
  };

  // ── FlexRay ───────────────────────────────────────────────────────────────
  auto setFlexRayIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::FlexRay)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshFlexRayState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // PEAK pcan_flexray or generic flexray kernel module;
      // Vector CANalyzer/CANoe host process; /dev/flex* char devices.
      << "if lsmod 2>/dev/null | grep -qiE 'pcan_flexray|flexray'; then "
           "if ls /dev/flex* /dev/fr* 2>/dev/null | head -1 | grep -q .; then echo active; "
           "else echo module; fi; "
         "elif pgrep -f '(CANalyzer|CANoe|vcanserver|vxlapi|canlib)' >/dev/null 2>&1; then echo vector; "
         "elif ls /dev/flex* /dev/fr* 2>/dev/null | head -1 | grep -q .; then echo hardware; "
         "elif lsusb 2>/dev/null | grep -qiE '0C72:000[CD]|0374:001A'; then echo hardware; "
         "else echo missing; fi");
    p.waitForFinished(1000);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::FlexRay);
    if (!w) return;
    if (state == "active") {
      setFlexRayIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("FlexRay module loaded with active device");
    } else if (state == "module" || state == "vector") {
      setFlexRayIndicatorColor("#FDD835");
      w->dot->setToolTip("FlexRay driver/process detected, no active channel");
    } else if (state == "hardware") {
      setFlexRayIndicatorColor("#FDD835");
      w->dot->setToolTip("FlexRay hardware present, driver not loaded");
    } else {
      setFlexRayIndicatorColor("#7A869A");
      w->dot->setToolTip("FlexRay not detected on this host");
    }
  };

  // ── MOST ─────────────────────────────────────────────────────────────────
  auto setMostIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Most)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshMostState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // mostd / inic_daemon (Microchip INIC); /dev/most* char devices;
      // Microchip USB INIC VID 0424 / SMSC.
      << "if pgrep -f '(mostd|inic_daemon|mostcore|aim_most)' >/dev/null 2>&1; then "
           "if ls /dev/most* 2>/dev/null | head -1 | grep -q .; then echo active; "
           "else echo daemon; fi; "
         "elif ls /dev/most* 2>/dev/null | head -1 | grep -q .; then echo device; "
         "elif lsusb 2>/dev/null | grep -qiE '0424:[89][0-9A-F]{2}|2D2D:'; then echo hardware; "
         "elif lsmod 2>/dev/null | grep -qiE 'aim_most|mostcore'; then echo module; "
         "else echo missing; fi");
    p.waitForFinished(1000);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::Most);
    if (!w) return;
    if (state == "active") {
      setMostIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("MOST daemon running with active INIC device");
    } else if (state == "daemon" || state == "device" || state == "module") {
      setMostIndicatorColor("#FDD835");
      w->dot->setToolTip("MOST driver/device present but not fully active");
    } else if (state == "hardware") {
      setMostIndicatorColor("#FDD835");
      w->dot->setToolTip("MOST USB INIC detected, driver not loaded");
    } else {
      setMostIndicatorColor("#7A869A");
      w->dot->setToolTip("MOST not detected on this host");
    }
  };

  // ── Automotive Ethernet ───────────────────────────────────────────────────
  auto setAutomotiveEthIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::AutomotiveEth)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshAutomotiveEthState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // 100BASE-T1 / 1000BASE-T1 PHY drivers (NXP, Marvell 88Q, Broadcom BrPHY,
      // Microchip LAN887x); Open Alliance oa_tc6 SPI-to-Ethernet adapter;
      // AVB bridge daemons (openavb, mrpd, msrpd).
      << "if lsmod 2>/dev/null | grep -qiE 'oa_tc6|nxp_pef|marvell_88q|bcm_gphy|lan887'; then "
           "if pgrep -f '(openavb|avdecc|mrpd|msrpd|maapd)' >/dev/null 2>&1; then echo avb_active; "
           "else echo phy; fi; "
         "elif pgrep -f '(openavb|avdecc|mrpd|msrpd|maapd)' >/dev/null 2>&1; then echo avb; "
         "elif lsusb 2>/dev/null | grep -qiE '0374:0150|0BDA:8153|0B95:1790'; then echo adapter; "
         "elif ethtool -i $(ip -br link show 2>/dev/null | awk 'NR>1{print $1}' | head -1) 2>/dev/null "
              "| grep -qi 'nxp\\|88q\\|broadr\\|brphy'; then echo phy; "
         "else echo missing; fi");
    p.waitForFinished(1200);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::AutomotiveEth);
    if (!w) return;
    if (state == "avb_active") {
      setAutomotiveEthIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("Automotive Ethernet PHY + AVB bridge daemons active");
    } else if (state == "phy" || state == "avb" || state == "adapter") {
      setAutomotiveEthIndicatorColor("#FDD835");
      w->dot->setToolTip("Automotive Ethernet adapter/PHY present, AVB stack not active");
    } else {
      setAutomotiveEthIndicatorColor("#7A869A");
      w->dot->setToolTip("Automotive Ethernet PHY not detected (need 100BASE-T1 / 1000BASE-T1 hardware)");
    }
  };

  // ── gRPC ─────────────────────────────────────────────────────────────────
  auto setGrpcIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Grpc)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshGrpcState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // Active gRPC listener on standard port (50051) or common alternates;
      // libgrpc.so installed; grpc-related bridge/relay process.
      << "if ss -tlnp 2>/dev/null | grep -qE ':50051|:50050|:50052'; then echo active; "
         "elif pgrep -f '(grpc_server|grpc_bridge|ros2.*grpc|carla.*grpc)' >/dev/null 2>&1; then echo running; "
         "elif ldconfig -p 2>/dev/null | grep -qi 'libgrpc'; then echo installed; "
         "elif command -v grpc_cli >/dev/null 2>&1; then echo installed; "
         "else echo missing; fi");
    p.waitForFinished(800);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::Grpc);
    if (!w) return;
    if (state == "active") {
      setGrpcIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("gRPC server active (listener on :50051 or nearby port)");
    } else if (state == "running") {
      setGrpcIndicatorColor("#FDD835");
      w->dot->setToolTip("gRPC-enabled process running, no listener observed");
    } else if (state == "installed") {
      setGrpcIndicatorColor("#FDD835");
      w->dot->setToolTip("libgrpc installed, no active gRPC server");
    } else {
      setGrpcIndicatorColor("#7A869A");
      w->dot->setToolTip("gRPC runtime not detected on this host");
    }
  };

  // ── DSRC (802.11p / WAVE) ─────────────────────────────────────────────────
  auto setDsrcIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Dsrc)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshDsrcState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // OCB (Outside Context of BSS) = 802.11p/WAVE mode in iw;
      // waved / wsmd / wsmpd = WAVE stack daemons;
      // 5.9 GHz PHY capability.
      << "if iw dev 2>/dev/null | grep -qi 'type ocb'; then "
           "iface=$(iw dev 2>/dev/null | grep -B1 'type ocb' | grep Interface | awk '{print $2}'); "
           "echo \"active${iface:+ $iface}\"; "
         "elif pgrep -f '(waved|wsmd|wsmpd|v2x_daemon|dsrc_daemon)' >/dev/null 2>&1; then echo daemon; "
         "elif iw phy 2>/dev/null | grep -qi 'outside context\\|802\\.11p'; then echo capable; "
         "elif iw list 2>/dev/null | grep -qi 'outside context\\|OCB'; then echo capable; "
         "else echo missing; fi");
    p.waitForFinished(1200);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::Dsrc);
    if (!w) return;
    if (state.startsWith("active")) {
      const QString iface = state.section(' ', 1);
      setDsrcIndicatorColor("#2E7D32", true);
      w->dot->setToolTip(QString("DSRC/WAVE active%1 (802.11p OCB mode)")
        .arg(iface.isEmpty() ? QString() : " on " + iface));
    } else if (state == "daemon") {
      setDsrcIndicatorColor("#FDD835");
      w->dot->setToolTip("WAVE stack daemon running, no OCB interface active");
    } else if (state == "capable") {
      setDsrcIndicatorColor("#FDD835");
      w->dot->setToolTip("802.11p/WAVE-capable PHY present, not in OCB mode");
    } else {
      setDsrcIndicatorColor("#7A869A");
      w->dot->setToolTip("DSRC/802.11p not detected on this host");
    }
  };

  // ── Cellular-V2X ─────────────────────────────────────────────────────────
  auto setCellularV2xIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::CellularV2x)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshCellularV2xState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // C-V2X modem (Qualcomm-based cdc-wdm*/qcqmi*, Sierra wdm*);
      // cv2x_daemon or vehiclecomm process;
      // ModemManager with modem present.
      << "if pgrep -f '(cv2x_daemon|c.v2x|vehiclecomm|v2xcast)' >/dev/null 2>&1; then echo daemon; "
         "elif ls /dev/cdc-wdm* /dev/qcqmi* 2>/dev/null | head -1 | grep -q .; then "
           "if pgrep -f 'ModemManager' >/dev/null 2>&1; then echo modem_managed; "
           "else echo modem_raw; fi; "
         "elif pgrep -f 'ModemManager' >/dev/null 2>&1 && "
              "mmcli -L 2>/dev/null | grep -q 'Modem'; then echo modem; "
         "elif ls /dev/wwan* /dev/ttyUSB* 2>/dev/null | head -1 | grep -q .; then echo hardware; "
         "else echo missing; fi");
    p.waitForFinished(1500);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::CellularV2x);
    if (!w) return;
    if (state == "daemon") {
      setCellularV2xIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("C-V2X daemon active (cv2x_daemon / vehiclecomm)");
    } else if (state == "modem_managed") {
      setCellularV2xIndicatorColor("#FDD835");
      w->dot->setToolTip("C-V2X modem present, managed by ModemManager");
    } else if (state == "modem_raw" || state == "modem") {
      setCellularV2xIndicatorColor("#FDD835");
      w->dot->setToolTip("Cellular modem present, C-V2X stack not started");
    } else if (state == "hardware") {
      setCellularV2xIndicatorColor("#FDD835");
      w->dot->setToolTip("Cellular hardware detected, no modem manager running");
    } else {
      setCellularV2xIndicatorColor("#7A869A");
      w->dot->setToolTip("Cellular-V2X not detected on this host");
    }
  };

  // ── XCP ──────────────────────────────────────────────────────────────────
  auto setXcpIndicatorColor = [&](const QString &hex, bool blink = false) {
    if (auto *w = findDotForDetector(ProtocolDef::Detector::Xcp)) {
      w->solidColor = hex; w->blinkActive = blink;
      w->dot->setStyleSheet(dotStyle(hex));
    }
  };
  auto refreshXcpState = [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      // XCP-on-Ethernet: default port 27015 (Vector) or 5555 (some ECU sims);
      // xcpd / xcp_server / ccp_server process;
      // XCP-on-CAN: presence of a CAN interface is sufficient.
      << "if ss -tunlp 2>/dev/null | grep -qE ':27015|:5555'; then echo eth_active; "
         "elif pgrep -f '(xcpd|xcp_server|xcp_master|ccp_server|ecumaster)' >/dev/null 2>&1; then echo daemon; "
         "elif ls /sys/class/net 2>/dev/null | grep -qE '^(can|vcan)[0-9]+'; then echo can; "
         "else echo missing; fi");
    p.waitForFinished(800);
    const QString state = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    ProtocolWidget *w = findDotForDetector(ProtocolDef::Detector::Xcp);
    if (!w) return;
    if (state == "eth_active") {
      setXcpIndicatorColor("#2E7D32", true);
      w->dot->setToolTip("XCP-on-Ethernet active (listener on :27015 or :5555)");
    } else if (state == "daemon") {
      setXcpIndicatorColor("#FDD835");
      w->dot->setToolTip("XCP server/master process running");
    } else if (state == "can") {
      setXcpIndicatorColor("#FDD835");
      w->dot->setToolTip("CAN interface present — XCP-on-CAN capable");
    } else {
      setXcpIndicatorColor("#7A869A");
      w->dot->setToolTip("XCP not detected (no XCP-Eth listener, no daemon, no CAN)");
    }
  };

  // ── Wire timers for new protocol detectors ────────────────────────────────
  // Hardware-only protocols poll at 15 s (slow to change).
  QTimer *linTimer = new QTimer(&window);
  QObject::connect(linTimer, &QTimer::timeout, &window, [&]() { refreshLinState(); });
  linTimer->start(15000);
  refreshLinState();

  QTimer *flexRayTimer = new QTimer(&window);
  QObject::connect(flexRayTimer, &QTimer::timeout, &window, [&]() { refreshFlexRayState(); });
  flexRayTimer->start(15000);
  refreshFlexRayState();

  QTimer *mostTimer = new QTimer(&window);
  QObject::connect(mostTimer, &QTimer::timeout, &window, [&]() { refreshMostState(); });
  mostTimer->start(15000);
  refreshMostState();

  QTimer *automotiveEthTimer = new QTimer(&window);
  QObject::connect(automotiveEthTimer, &QTimer::timeout, &window,
                   [&]() { refreshAutomotiveEthState(); });
  automotiveEthTimer->start(10000);
  refreshAutomotiveEthState();

  // Software-detectable protocols poll at 5 s.
  QTimer *grpcTimer = new QTimer(&window);
  QObject::connect(grpcTimer, &QTimer::timeout, &window, [&]() { refreshGrpcState(); });
  grpcTimer->start(5000);
  refreshGrpcState();

  // V2X protocols (DSRC, C-V2X) poll at 15 s.
  QTimer *dsrcTimer = new QTimer(&window);
  QObject::connect(dsrcTimer, &QTimer::timeout, &window, [&]() { refreshDsrcState(); });
  dsrcTimer->start(15000);
  refreshDsrcState();

  QTimer *cellularV2xTimer = new QTimer(&window);
  QObject::connect(cellularV2xTimer, &QTimer::timeout, &window,
                   [&]() { refreshCellularV2xState(); });
  cellularV2xTimer->start(15000);
  refreshCellularV2xState();

  // XCP can change when a CAN/Eth session starts — poll at 5 s.
  QTimer *xcpTimer = new QTimer(&window);
  QObject::connect(xcpTimer, &QTimer::timeout, &window, [&]() { refreshXcpState(); });
  xcpTimer->start(5000);
  refreshXcpState();

  QTimer *protocolBlinkTimer = new QTimer(&window);
  QObject::connect(protocolBlinkTimer, &QTimer::timeout, &window,
    [&, phase = 0]() mutable {
      phase ^= 1;
      for (auto &w : protocolWidgets) {
        if (!w.blinkActive || w.solidColor.isEmpty()) continue;
        QColor c(w.solidColor);
        if (phase) c = c.lighter(140);
        w.dot->setStyleSheet(dotStyle(c.name()));
      }
    });
  protocolBlinkTimer->start(550);

  kbGroup->setParent(actuateGroup);
  kbGroup->hide();
  jsGroup->setParent(actuateGroup);
  jsGroup->hide();

  struct ActuatePlayerRow {
    QString       slot;
    QString       defaultName;
    QLineEdit    *nameEdit = nullptr;
    QComboBox    *control = nullptr;
    QPushButton  *popOut  = nullptr;
  };
  auto actuatePlayers = std::make_shared<std::vector<ActuatePlayerRow>>(17);
  (*actuatePlayers)[0].slot = "EGO";
  (*actuatePlayers)[0].defaultName = carla::studio::core::default_player_name(0);
  for (int i = 0; i < 10; ++i) {
    const QString slot = QString("POV%1").arg(i + 1, 2, 10, QChar('0'));
    (*actuatePlayers)[static_cast<size_t>(i + 1)].slot = slot;
    (*actuatePlayers)[static_cast<size_t>(i + 1)].defaultName = carla::studio::core::default_player_name(i + 1);
  }
  for (int i = 0; i < 6; ++i) {
    const QString slot = QString("V2X%1").arg(i + 1, 2, 10, QChar('0'));
    (*actuatePlayers)[static_cast<size_t>(11 + i)].slot = slot;
    (*actuatePlayers)[static_cast<size_t>(11 + i)].defaultName = carla::studio::core::default_player_name(11 + i);
  }

  auto detectJoystickCount = [gamepadManager]() -> int {
    gamepadManager->pollOnce();
    return gamepadManager->deviceCount();
  };
  auto detectedJoystickCount = std::make_shared<int>(detectJoystickCount());

  auto repopulateControlCombos =
      [actuatePlayers, detectedJoystickCount]() {
    const int joyCount = *detectedJoystickCount;
    for (size_t i = 0; i < actuatePlayers->size(); ++i) {
      QComboBox *combo = (*actuatePlayers)[i].control;
      if (!combo) continue;
      const QString prev = combo->currentText();
      QSignalBlocker blocker(combo);
      combo->clear();
      combo->addItem("(unassigned)");
      bool kbTaken = false;
      for (size_t j = 0; j < actuatePlayers->size(); ++j) {
        if (j == i) continue;
        QComboBox *other = (*actuatePlayers)[j].control;
        if (other && other->currentText() == "Keyboard") { kbTaken = true; break; }
      }
      if (!kbTaken || prev == "Keyboard") combo->addItem("Keyboard");
      for (int k = 1; k <= joyCount; ++k) {
        const QString jname = QString("Joystick %1").arg(k);
        bool taken = false;
        for (size_t j = 0; j < actuatePlayers->size(); ++j) {
          if (j == i) continue;
          QComboBox *other = (*actuatePlayers)[j].control;
          if (other && other->currentText() == jname) { taken = true; break; }
        }
        if (!taken || prev == jname) combo->addItem(jname);
      }
      const int restoreIdx = combo->findText(prev);
      combo->setCurrentIndex(restoreIdx >= 0 ? restoreIdx : 0);
      if (combo->count() <= 1) {
        combo->setToolTip(
          "No joystick connected and no integration (e.g. SUMO / TeraSim) "
          "enabled. Plug in a controller and click ↻ to re-scan, or enable "
          "an integration via Cfg → Third-Party Tools.");
      } else {
        combo->setToolTip(QString());
      }
    }
  };

  auto displayName = [](const ActuatePlayerRow &p) -> QString {
    if (p.nameEdit && !p.nameEdit->text().isEmpty()) return p.nameEdit->text();
    return p.defaultName;
  };
  QMap<int, QPointer<QDialog>> controlPopouts;   // one window per player: opening it again raises it
  auto openControlPopout = [&](int rowIdx) {
    if (QDialog *open = controlPopouts.value(rowIdx)) { open->show(); open->raise(); open->activateWindow(); return; }
    const ActuatePlayerRow &p = (*actuatePlayers)[static_cast<size_t>(rowIdx)];
    const QString assigned = p.control ? p.control->currentText() : QString();
    const QString shown = displayName(p);
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle(QString("Actuate · %1").arg(shown));
    controlPopouts[rowIdx] = dlg;
    dlg->resize(440, 260);
    QVBoxLayout *l = new QVBoxLayout(dlg);
    l->setContentsMargins(12, 12, 12, 12);
    QLabel *title = new QLabel(QString("<h3>%1</h3>").arg(shown));
    title->setTextFormat(Qt::RichText);
    l->addWidget(title);
    QLabel *header = new QLabel(QString("<b>Control:</b> %1")
      .arg(assigned.isEmpty() ? "(unassigned)" : assigned));
    header->setTextFormat(Qt::RichText);
    l->addWidget(header);

    QLabel *liveLabel = new QLabel("Live input:");
    l->addWidget(liveLabel);
    QLabel *stateLabel = new QLabel("waiting…");
    stateLabel->setTextFormat(Qt::PlainText);
    stateLabel->setStyleSheet(
      "QLabel { font-family: monospace; background: #111; color: #6f6; "
      "padding: 8px; border-radius: 4px; }");
    stateLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    stateLabel->setMinimumHeight(120);
    l->addWidget(stateLabel, 1);

    QTimer *liveTimer = new QTimer(dlg);
    QObject::connect(liveTimer, &QTimer::timeout, dlg, [&, assigned, stateLabel]() {
      QStringList lines;
      if (assigned == "Keyboard") {
        auto mark = [](bool b) -> QString { return b ? "[X]" : "[ ]"; };
        lines << QString("throttle  %1   W / Up").arg(mark(driveKeys.throttle));
        lines << QString("brake     %1   S / Down (held at a stop: reverse)").arg(mark(driveKeys.brake));
        lines << QString("steer L   %1   A / Left").arg(mark(driveKeys.steerLeft));
        lines << QString("steer R   %1   D / Right").arg(mark(driveKeys.steerRight));
        lines << QString("handbrake %1   Space").arg(mark(driveKeys.handbrake));
        if (!inAppDriverControlActive) {
          lines << QString();
          lines << "(driver control inactive - START the sim to activate)";
        }
      } else if (assigned.startsWith("Joystick")) {
        auto bar = [](double v) -> QString {
          int n = qBound(0, static_cast<int>((v + 1.0) * 10.0), 20);
          QString s; s.fill(' ', 20); for (int i = 0; i < n; ++i) s[i] = '#'; return s;
        };
        auto trig = [](double v) -> QString {
          int n = qBound(0, static_cast<int>(v * 20.0), 20);
          QString s; s.fill(' ', 20); for (int i = 0; i < n; ++i) s[i] = '#'; return s;
        };
        auto mark = [](bool b) -> QString { return b ? "[X]" : "[ ]"; };
        lines << QString("LX  [%1]  %2").arg(bar(lx)).arg(lx, 6, 'f', 2);
        lines << QString("LY  [%1]  %2").arg(bar(ly)).arg(ly, 6, 'f', 2);
        lines << QString("RX  [%1]  %2").arg(bar(rx)).arg(rx, 6, 'f', 2);
        lines << QString("RY  [%1]  %2").arg(bar(ry)).arg(ry, 6, 'f', 2);
        lines << QString("LT  [%1]  %2").arg(trig(lt)).arg(lt, 6, 'f', 2);
        lines << QString("RT  [%1]  %2").arg(trig(rt)).arg(rt, 6, 'f', 2);
        lines << QString("A%1 B%2 X%3 Y%4 L1%5 R1%6")
                  .arg(mark(aPressed)).arg(mark(bPressed)).arg(mark(xPressed))
                  .arg(mark(yPressed)).arg(mark(l1Pressed)).arg(mark(r1Pressed));
        if (!jsConnected) {
          lines << QString();
          lines << "(no joystick device open - plug in a controller)";
        }
      } else {
        lines << "(no device assigned)";
        lines << QString();
        lines << "Pick Keyboard or Joystick N from the dropdown";
        lines << "to wire input into this player slot.";
      }
      stateLabel->setText(lines.join("\n"));
    });
    liveTimer->start(50);

    dlg->show();
    dlg->raise();
  };

  QSettings actuateSettings;
  auto buildPlayerRow = [&](size_t i, QGridLayout *grid, int row) {
    ActuatePlayerRow &pl = (*actuatePlayers)[i];

    QLineEdit *nameEdit = new QLineEdit();
    nameEdit->setMaxLength(16);
    nameEdit->setFixedWidth(64);
    nameEdit->setFrame(false);
    nameEdit->setStyleSheet(
      "QLineEdit { background: transparent; padding: 0 2px; color: #000; }"
      "QLineEdit:disabled { color: #c0c0c0; }");
    {
      const QString saved = actuateSettings.value(
        QString("actuate/displayname_%1").arg(pl.slot)).toString();
      nameEdit->setText(saved.isEmpty() ? pl.defaultName : saved);
    }
    pl.nameEdit = nameEdit;
    grid->addWidget(nameEdit, row, 0);

    QComboBox *combo = new QComboBox();
    combo->addItem("(unassigned)");
    combo->setStyleSheet(
      "QComboBox:disabled { color: #c0c0c0; background: #f4f4f4; }");
    pl.control = combo;
    grid->addWidget(combo, row, 1);

    QPushButton *popBtn = new QPushButton("⊞");
    popBtn->setFixedSize(16, 16);
    popBtn->setStyleSheet(
      "QPushButton { padding: 0; margin: 0; border: 1px solid #b0b0b0; "
      "  border-radius: 2px; font-size: 11px; }"
      "QPushButton:disabled { color: #c8c8c8; border-color: #dcdcdc; }");
    popBtn->setToolTip("Pop out the live control viewer for this player.");
    pl.popOut = popBtn;
    grid->addWidget(popBtn, row, 2);

    QObject::connect(nameEdit, &QLineEdit::textEdited, &window,
      [actuatePlayers, i](const QString &text) {
        QSettings().setValue(
          QString("actuate/displayname_%1").arg((*actuatePlayers)[i].slot),
          text);
      });
    QObject::connect(combo,
      QOverload<int>::of(&QComboBox::currentIndexChanged), &window,
      [actuatePlayers, repopulateControlCombos, i]() {
        repopulateControlCombos();
        QComboBox *c = (*actuatePlayers)[i].control;
        if (!c) return;
        QSettings().setValue(
          QString("actuate/player_%1").arg((*actuatePlayers)[i].slot),
          c->currentText());
      });
    QObject::connect(popBtn, &QPushButton::clicked, &window,
      [openControlPopout, i]() { openControlPopout(static_cast<int>(i)); });
  };

  QGroupBox *egoGroup = new QGroupBox();    // untitled: each row names its player (EGO, POV.01, V2X.01)
  QGridLayout *egoGrid = new QGridLayout();
  egoGrid->setHorizontalSpacing(6);
  egoGrid->setVerticalSpacing(2);
  egoGrid->setContentsMargins(8, 4, 8, 4);
  buildPlayerRow(0, egoGrid, 0);
  egoGroup->setLayout(egoGrid);
  actuateLayout->addWidget(egoGroup);

  QGroupBox *povsGroup = new QGroupBox();
  QGridLayout *povsGrid = new QGridLayout();
  povsGrid->setHorizontalSpacing(6);
  povsGrid->setVerticalSpacing(2);
  povsGrid->setContentsMargins(8, 4, 8, 4);
  for (size_t i = 1; i < 11; ++i) {
    buildPlayerRow(i, povsGrid, static_cast<int>(i - 1));
  }
  povsGroup->setLayout(povsGrid);
  actuateLayout->addWidget(povsGroup);

  QGroupBox *v2xGroup = new QGroupBox();
  QGridLayout *v2xGrid = new QGridLayout();
  v2xGrid->setHorizontalSpacing(6);
  v2xGrid->setVerticalSpacing(2);
  v2xGrid->setContentsMargins(8, 4, 8, 4);
  for (size_t i = 11; i < actuatePlayers->size(); ++i) {
    buildPlayerRow(i, v2xGrid, static_cast<int>(i - 11));
  }
  v2xGroup->setLayout(v2xGrid);
  actuateLayout->addWidget(v2xGroup);

  for (size_t i = 0; i < actuatePlayers->size(); ++i) {
    const QString key = QString("actuate/player_%1").arg((*actuatePlayers)[i].slot);
    QString saved = actuateSettings.value(key).toString();
    if (i == 0 && saved.isEmpty()) saved = "Keyboard";
    if (!saved.isEmpty() && (*actuatePlayers)[i].control) {
      (*actuatePlayers)[i].control->setCurrentText(saved);
    }
  }
  repopulateControlCombos();

  auto isAssigned = [](QComboBox *c) {
    if (!c) return false;
    const QString s = c->currentText();
    return !s.isEmpty() && s != "(unassigned)";
  };
  auto updatePovGating = [actuatePlayers, &terasimEnable, &autowareEnable,
                          isAssigned]() {
    if (actuatePlayers->size() < 11) return;
    const bool integrationActive =
      (terasimEnable && terasimEnable->isChecked()) ||
      (autowareEnable && autowareEnable->isChecked());
    bool prevAssigned = isAssigned((*actuatePlayers)[0].control) ||
                         integrationActive;
    for (size_t i = 1; i < 11; ++i) {
      QComboBox   *cb  = (*actuatePlayers)[i].control;
      QPushButton *pop = (*actuatePlayers)[i].popOut;
      QLineEdit   *nm  = (*actuatePlayers)[i].nameEdit;
      if (cb)  cb->setEnabled(prevAssigned);
      if (pop) pop->setEnabled(prevAssigned);
      if (nm)  nm->setEnabled(prevAssigned);
      prevAssigned = prevAssigned && isAssigned(cb);
    }
    bool prevV2x = isAssigned((*actuatePlayers)[0].control) || integrationActive;
    for (size_t i = 11; i < actuatePlayers->size(); ++i) {
      QComboBox   *cb  = (*actuatePlayers)[i].control;
      QPushButton *pop = (*actuatePlayers)[i].popOut;
      QLineEdit   *nm  = (*actuatePlayers)[i].nameEdit;
      if (cb)  cb->setEnabled(prevV2x);
      if (pop) pop->setEnabled(prevV2x);
      if (nm)  nm->setEnabled(prevV2x);
      prevV2x = prevV2x && isAssigned(cb);
    }
  };
  for (size_t i = 0; i < actuatePlayers->size(); ++i) {
    QComboBox *c = (*actuatePlayers)[i].control;
    if (!c) continue;
    QObject::connect(c, &QComboBox::currentTextChanged, &window,
      [updatePovGating](const QString &) { updatePovGating(); });
  }
  QObject::connect(terasimEnable, &QCheckBox::toggled, &window,
    [updatePovGating](bool) { updatePovGating(); });
  QObject::connect(autowareEnable, &QCheckBox::toggled, &window,
    [updatePovGating](bool) { updatePovGating(); });
  updatePovGating();

  QGroupBox *saeGroup = new QGroupBox("Self Driving Demo");
  saeGroup->setToolTip(
    "Self Driving Demo - drives the in-app vehicle through the C++ "
    "BehaviorAgent. SAE level selects the automation tier (L0 manual → "
    "L5 full).");
  QVBoxLayout *saeRow = new QVBoxLayout();
  saeRow->setSpacing(2);
  saeRow->setContentsMargins(8, 4, 8, 4);
  auto *saeBtnGroup = new QButtonGroup(&window);
  saeBtnGroup->setExclusive(true);

  auto makeSaeIconPair = [](int level) -> QPair<QPixmap, QPixmap> {
    auto draw = [level](bool isCar) -> QPixmap {
      const int sz = 20;
      QPixmap pm(sz, sz);
      pm.fill(Qt::transparent);
      QPainter p(&pm);
      p.setRenderHint(QPainter::Antialiasing);
      const double drvA = 1.0 - 0.18 * level;
      const double vehA = 0.10 + 0.18 * level;
      p.setOpacity(qMax(0.10, isCar ? vehA : drvA));
      QColor c(40, 40, 46);
      if (isCar && level >= 3) c = QColor(225, 110, 30);
      const QRect box(0, 0, sz, sz);
      if (!isCar) {
        p.setPen(QPen(c, 1.6));
        p.setBrush(Qt::NoBrush);
        const QRectF outer = QRectF(box).adjusted(2, 2, -2, -2);
        p.drawEllipse(outer);
        const QPointF cx = outer.center();
        const qreal r = outer.width() / 2.0;
        p.drawLine(cx, QPointF(cx.x(),               cx.y() - r * 0.60));
        p.drawLine(cx, QPointF(cx.x() - r * 0.55,    cx.y() + r * 0.40));
        p.drawLine(cx, QPointF(cx.x() + r * 0.55,    cx.y() + r * 0.40));
        p.setBrush(c);
        p.drawEllipse(cx, r * 0.18, r * 0.18);
      } else {
        p.setPen(QPen(c.darker(150), 1.2));
        p.setBrush(c);
        QRectF body = QRectF(box).adjusted(1, box.height() * 0.45,
                                              -1, -box.height() * 0.10);
        QPainterPath body_path;
        body_path.addRoundedRect(body, body.height() * 0.30,
                                          body.height() * 0.30);
        p.drawPath(body_path);
        QPainterPath cabin;
        cabin.moveTo(body.left()  + body.width() * 0.10, body.top());
        cabin.lineTo(body.left()  + body.width() * 0.25,
                      body.top() - body.height() * 0.50);
        cabin.lineTo(body.right() - body.width() * 0.25,
                      body.top() - body.height() * 0.50);
        cabin.lineTo(body.right() - body.width() * 0.10, body.top());
        cabin.closeSubpath();
        p.drawPath(cabin);
        p.setBrush(c.darker(180));
        p.setPen(Qt::NoPen);
        const qreal wr = body.height() * 0.30;
        p.drawEllipse(QPointF(body.left()  + body.width() * 0.22,
                                body.bottom() - 1), wr, wr);
        p.drawEllipse(QPointF(body.right() - body.width() * 0.22,
                                body.bottom() - 1), wr, wr);
      }
      return pm;
    };
    return { draw(false), draw(true) };
  };

  static const std::array<std::pair<const char *, const char *>, 6> kSaeLevels = {{
    {"No Automation",
      "<b>SAE L0 - No Automation</b><br>"
      "Human driver performs all dynamic driving tasks. The keyboard / "
      "joystick controls in the player table above operate the vehicle "
      "directly at this level."},
    {"Driver Assistance",
      "<b>SAE L1 - Driver Assistance</b><br>"
      "One automated feature - adaptive cruise control or lane keeping, "
      "but not both simultaneously. Driver remains responsible."},
    {"Partial Automation",
      "<b>SAE L2 - Partial Automation</b><br>"
      "Two or more features simultaneously (e.g. ACC + lane centering). "
      "Driver still supervises and is ready to take over. Examples: "
      "Tesla Autopilot, GM SuperCruise."},
    {"Conditional Automation",
      "<b>SAE L3 - Conditional Automation</b><br>"
      "System handles all driving within a defined ODD; human must be "
      "available to take over when requested. Mercedes Drive Pilot, "
      "Honda Sensing Elite."},
    {"High Automation",
      "<b>SAE L4 - High Automation</b><br>"
      "No human intervention required within the defined ODD. Examples: "
      "Waymo robotaxis in Phoenix / SF, Cruise pre-pause."},
    {"Full Automation",
      "<b>SAE L5 - Full Automation</b><br>"
      "No human intervention required anywhere a human could drive. "
      "Keyboard / joystick controls become inapplicable at this level - "
      "the AI driver owns every manoeuvre."},
  }};

  auto makeLaneKeepPixmap = []() -> QPixmap {
    const int sz = 18;
    QPixmap pm(sz, sz);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor(40, 40, 46), 1.6);
    p.setPen(pen);
    p.drawLine(QPointF(sz * 0.30, 1), QPointF(sz * 0.30, sz - 1));
    p.drawLine(QPointF(sz * 0.70, 1), QPointF(sz * 0.70, sz - 1));
    pen.setStyle(Qt::DashLine);
    pen.setWidthF(1.2);
    p.setPen(pen);
    p.drawLine(QPointF(sz * 0.50, 2), QPointF(sz * 0.50, sz - 2));
    return pm;
  };
  auto makeAccPixmap = []() -> QPixmap {
    const int sz = 18;
    QPixmap pm(sz, sz);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(40, 40, 46), 1.4));
    p.setBrush(Qt::NoBrush);
    const QRectF outer = QRectF(2, 2, sz - 4, sz - 4);
    p.drawArc(outer, 30 * 16, 120 * 16);
    p.setPen(QPen(QColor(225, 110, 30), 1.6));
    const QPointF cx = outer.center();
    const qreal r = outer.width() / 2.0;
    p.drawLine(cx, QPointF(cx.x() + r * 0.65, cx.y() - r * 0.45));
    p.setBrush(QColor(40, 40, 46));
    p.setPen(Qt::NoPen);
    p.drawEllipse(cx, 1.4, 1.4);
    return pm;
  };

  QSettings actuateSelfDriveSettings;
  bool l1FeatureIsLaneKeep =
      actuateSelfDriveSettings.value("actuate/sae_l1_feature", QString("acc"))
                              .toString()
                              .toLower() == "lanekeep";
  QPushButton *l1LaneKeepBtn = nullptr;
  QPushButton *l1AccBtn      = nullptr;

  std::vector<QPushButton *> saeButtons;
  saeButtons.reserve(kSaeLevels.size());
  for (size_t i = 0; i < kSaeLevels.size(); ++i) {
    QWidget *rowHost = new QWidget();
    QHBoxLayout *rowLay = new QHBoxLayout(rowHost);
    rowLay->setContentsMargins(0, 0, 0, 0);
    rowLay->setSpacing(6);

    auto pair = makeSaeIconPair(static_cast<int>(i));
    QLabel *leftIcon  = new QLabel();
    QLabel *rightIcon = new QLabel();
    leftIcon->setPixmap(pair.first);
    rightIcon->setPixmap(pair.second);
    leftIcon->setFixedSize(20, 20);
    rightIcon->setFixedSize(20, 20);
    leftIcon->setToolTip(QString::fromLatin1(kSaeLevels[i].second));
    rightIcon->setToolTip(QString::fromLatin1(kSaeLevels[i].second));

    QPushButton *btn = new QPushButton(QString("SAE Level %1").arg(i));
    btn->setCheckable(true);
    btn->setMinimumHeight(28);
    btn->setToolTip(QString::fromLatin1(kSaeLevels[i].second));
#ifndef CARLA_STUDIO_HAS_NAV_AGENTS
    if (i > 0) {
      // Not available in this build: no libCARLA at all, or a CARLA client library without the
      // navigation agents. Say so instead of leaving a button that cannot work.
      btn->setEnabled(false);
      btn->setToolTip(QString::fromLatin1(kSaeLevels[i].second)
#ifdef CARLA_STUDIO_WITH_LIBCARLA
          + QStringLiteral("\n\nUnavailable: the CARLA client library Studio was built against has no "
                           "navigation agents. Build Studio against ue5-dev or the 1.0 release to enable "
                           "self-drive.")
#else
          + QStringLiteral("\n\nUnavailable: this Studio was built without libCARLA.")
#endif
      );
    }
#endif
    saeBtnGroup->addButton(btn, static_cast<int>(i));
    saeButtons.push_back(btn);

    rowLay->addWidget(leftIcon, 0, Qt::AlignVCenter);

    if (i == 1) {
      l1LaneKeepBtn = new QPushButton();
      l1AccBtn      = new QPushButton();
      l1LaneKeepBtn->setIcon(QIcon(makeLaneKeepPixmap()));
      l1AccBtn->setIcon(QIcon(makeAccPixmap()));
      l1LaneKeepBtn->setIconSize(QSize(14, 14));
      l1AccBtn->setIconSize(QSize(14, 14));
      l1LaneKeepBtn->setFixedSize(20, 22);
      l1AccBtn->setFixedSize(20, 22);
      l1LaneKeepBtn->setCheckable(true);
      l1AccBtn->setCheckable(true);
      l1LaneKeepBtn->setToolTip(
          "<b>L1 - Lane Keeping only</b><br>"
          "Agent steers; you control throttle and brake. Click to enable.");
      l1AccBtn->setToolTip(
          "<b>L1 - Adaptive Cruise Control only</b><br>"
          "Agent paces speed; you steer. Click to enable.");
      auto *l1Group = new QButtonGroup(&window);
      l1Group->setExclusive(true);
      l1Group->addButton(l1LaneKeepBtn);
      l1Group->addButton(l1AccBtn);
      if (l1FeatureIsLaneKeep) l1LaneKeepBtn->setChecked(true);
      else                     l1AccBtn->setChecked(true);
      rowLay->addWidget(l1LaneKeepBtn, 0, Qt::AlignVCenter);
      rowLay->addWidget(btn,           1);
      rowLay->addWidget(l1AccBtn,      0, Qt::AlignVCenter);
    } else {
      rowLay->addWidget(btn, 1);
    }

    rowLay->addWidget(rightIcon, 0, Qt::AlignVCenter);
    saeRow->addWidget(rowHost);
  }
  {
    const int saved = actuateSettings.value("actuate/sae_level", 0).toInt();
    const int clamped = (saved < 0 || saved >= static_cast<int>(saeButtons.size())) ? 0 : saved;
    saeButtons[static_cast<size_t>(clamped)]->setChecked(true);
  }

  auto applyL5InputLockout = [actuatePlayers](int level) {
    if (actuatePlayers->empty()) return;
    auto *combo = (*actuatePlayers)[0].control;
    if (!combo) return;
    const bool lockout = (level == 5);
    combo->setEnabled(!lockout);
    combo->setToolTip(lockout
        ? QString("Locked at SAE Level 5 - Full Automation. The C++ "
                  "BehaviorAgent has exclusive control of the vehicle.")
        : QString());
  };

  QObject::connect(saeBtnGroup, &QButtonGroup::idClicked, &window,
    [&, applyL5InputLockout](int level) {
    try {
    QSettings().setValue("actuate/sae_level", level);
    applyL5InputLockout(level);
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    SelfDriveMode mode = SelfDriveMode::Off;
    switch (level) {
      case 0: mode = SelfDriveMode::Off;              break;
      case 1:
        mode = l1FeatureIsLaneKeep ? SelfDriveMode::LaneKeep
                                    : SelfDriveMode::ACC;
        break;
      case 2: mode = SelfDriveMode::AssistNormal;     break;
      case 3: mode = SelfDriveMode::AssistAggressive; break;
      case 4: mode = SelfDriveMode::AutonomousLoop;   break;
      case 5: mode = SelfDriveMode::AutonomousLoop;   break;
      default: mode = SelfDriveMode::Off;             break;
    }
    if (mode != SelfDriveMode::Off && !in_app_drive_vehicle) {
      setSimulationStatus(QString("Self-Drive L%1 needs a running in-app vehicle").arg(level));
      return;
    }
    if (engageSelfDrive(mode)) {
      static const char *kLevelLabel[6] = {
          "manual",
          "L1 ACC",
          "L2 Partial Automation (Normal)",
          "L3 Conditional (Aggressive)",
          "L4 High Automation (continuous)",
          "L5 Full Automation (continuous)",
      };
      const int li = std::clamp(level, 0, 5);
      QString label = QString::fromLatin1(kLevelLabel[li]);
      if (level == 1 && l1FeatureIsLaneKeep) label = "L1 Lane Keeping";
      setSimulationStatus(QString("Running (Self-Drive %1)").arg(label));
    } else {
      setSimulationStatus(QString("Self-Drive L%1 engagement failed").arg(level));
    }
#else
    Q_UNUSED(level);
#endif
    } catch (const std::exception &e) {
      std::cerr << "[SAE click L" << level << "] " << e.what() << '\n';
      setSimulationStatus(QString("Self-Drive L%1 raised: %2")
                            .arg(level).arg(QString::fromLocal8Bit(e.what())));
    } catch (...) {
      std::cerr << "[SAE click L" << level << "] unknown exception\n";
      setSimulationStatus(QString("Self-Drive L%1 raised an unknown exception").arg(level));
    }
  });

  applyL5InputLockout(saeBtnGroup->checkedId());

  if (l1LaneKeepBtn && l1AccBtn) {
    auto onL1FeaturePicked = [&, l1LaneKeepBtn]() {
      l1FeatureIsLaneKeep = l1LaneKeepBtn->isChecked();
      QSettings().setValue("actuate/sae_l1_feature",
                           l1FeatureIsLaneKeep ? "lanekeep" : "acc");

      if (saeButtons.size() > 1) {
        saeButtons[1]->setChecked(true);
        saeBtnGroup->idClicked(1);
      }
    };
    QObject::connect(l1LaneKeepBtn, &QPushButton::toggled, &window,
      [onL1FeaturePicked](bool on) { if (on) onL1FeaturePicked(); });
    QObject::connect(l1AccBtn, &QPushButton::toggled, &window,
      [onL1FeaturePicked](bool on) { if (on) onL1FeaturePicked(); });
  }
  saeGroup->setLayout(saeRow);
  actuateLayout->addWidget(saeGroup, 1);

  QHBoxLayout *backendBtnRow = new QHBoxLayout();
  backendBtnRow->setSpacing(4);
  backendBtnRow->setContentsMargins(0, 4, 0, 0);
  QPushButton *backendLibCarlaBtn = new QPushButton("LibCarla");
  QPushButton *backendPythonBtn   = new QPushButton("Python API");
  backendLibCarlaBtn->setFixedHeight(28);
  backendPythonBtn->setFixedHeight(28);
  backendLibCarlaBtn->setCheckable(true);
  backendPythonBtn->setCheckable(true);
  backendLibCarlaBtn->setToolTip(
    "<b>LibCarla - in-app driver</b><br>"
    "Studio's bundled <code>carla-client</code> drives the ego vehicle "
    "directly via RPC. Lowest latency; works without any extra Python "
    "install.");
  backendPythonBtn->setToolTip(
    "<b>Python API - manual_control.py</b><br>"
    "Spawns CARLA's official <code>PythonAPI/examples/manual_control.py</code> "
    "as a child process. Useful when you want to experiment with the "
    "official driver script alongside Studio.");
  auto *backendBtnGroup = new QButtonGroup(&window);
  backendBtnGroup->setExclusive(true);
  backendBtnGroup->addButton(backendLibCarlaBtn);
  backendBtnGroup->addButton(backendPythonBtn);
#ifndef CARLA_STUDIO_WITH_LIBCARLA
  backendLibCarlaBtn->setEnabled(false);
  backendLibCarlaBtn->setToolTip(
    "LibCarla unavailable - this Studio build was not linked against "
    "carla-client. Only Python API is usable.");
#endif
  backendBtnRow->addWidget(backendLibCarlaBtn, 1);
  backendBtnRow->addWidget(backendPythonBtn,   1);

  auto applyActuateBackend = [optDriverInApp, optDriverPython](const QString &mode) {
    const bool wantInApp = (mode == "libcarla");
    {
      QSignalBlocker bA(optDriverInApp);
      QSignalBlocker bP(optDriverPython);
#ifdef CARLA_STUDIO_WITH_LIBCARLA
      optDriverInApp->setChecked(wantInApp);
      optDriverPython->setChecked(!wantInApp);
#else
      Q_UNUSED(wantInApp);
      optDriverInApp->setChecked(false);
      optDriverPython->setChecked(true);
#endif
    }
    QSettings().setValue("actuate/backend", mode);
  };

  {
    QString saved = actuateSettings.value("actuate/backend", "libcarla").toString();
#ifndef CARLA_STUDIO_WITH_LIBCARLA
    saved = "python";
#endif
    if (saved == "libcarla") backendLibCarlaBtn->setChecked(true);
    else                     backendPythonBtn->setChecked(true);
    applyActuateBackend(saved);
  }
  QObject::connect(backendLibCarlaBtn, &QPushButton::toggled, &window,
    [applyActuateBackend](bool on) { if (on) applyActuateBackend("libcarla"); });
  QObject::connect(backendPythonBtn, &QPushButton::toggled, &window,
    [applyActuateBackend](bool on) { if (on) applyActuateBackend("python"); });

  auto syncBackendButtonsFromActions =
      [backendLibCarlaBtn, backendPythonBtn, optDriverInApp, optDriverPython]() {
    const QString mode = optDriverPython->isChecked() && !optDriverInApp->isChecked()
                         ? "python" : "libcarla";
    QSignalBlocker b1(backendLibCarlaBtn);
    QSignalBlocker b2(backendPythonBtn);
    if (mode == "libcarla") backendLibCarlaBtn->setChecked(true);
    else                    backendPythonBtn->setChecked(true);
    QSettings().setValue("actuate/backend", mode);
  };
  QObject::connect(optDriverInApp, &QAction::toggled, &window,
    [syncBackendButtonsFromActions](bool) { syncBackendButtonsFromActions(); });
  QObject::connect(optDriverPython, &QAction::toggled, &window,
    [syncBackendButtonsFromActions](bool) { syncBackendButtonsFromActions(); });

  QPushButton *rescanJsBtn = new QPushButton("↻");
  rescanJsBtn->setFixedSize(28, 28);
  rescanJsBtn->setToolTip("Re-scan for newly-connected "
                            "game controllers. Useful after plugging in a controller.");
  QObject::connect(rescanJsBtn, &QPushButton::clicked, &window,
    [detectedJoystickCount, detectJoystickCount, repopulateControlCombos]() {
      *detectedJoystickCount = detectJoystickCount();
      repopulateControlCombos();
    });
  backendBtnRow->addWidget(rescanJsBtn);

  actuateGroup->setLayout(actuateLayout);
  rightPaneLayout->addWidget(actuateGroup, 1);
  rightPaneLayout->addLayout(backendBtnRow);
  rightPane->setLayout(rightPaneLayout);

  protocolHostLayout->addLayout(interfaceGrid);

  // ── Home with two folding wings, like a three-panel mirror ─────────────────────────────────────
  // Sense folds out on the left of Home and Actuate on the right. The window is fixed at the phone
  // width for Home (fixedWidth); each open wing adds its own width, opening outward: Sense moves
  // the window left by its width so Home stays where it is on screen. The pull tabs sit outside the
  // window, on its left and right edges, as two small frameless windows that follow it, so they
  // take no room inside. Both wings start folded at every launch.
  QWidget *homeHost = new QWidget();
  {
    constexpr int kWingTabWidth = 14;
    constexpr int kWingTabHeight = 44;
    leftPane->setFixedWidth(leftPane->sizeHint().width());
    rightPane->setFixedWidth(rightPane->sizeHint().width());
    auto *hostLayout = new QHBoxLayout(homeHost);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    hostLayout->setSpacing(0);
    auto windowWidth = [=]() {
      return fixedWidth + (leftPane->isVisibleTo(homeHost) ? leftPane->maximumWidth() : 0)
                        + (rightPane->isVisibleTo(homeHost) ? rightPane->maximumWidth() : 0);
    };
    auto makeWingTab = [&](QWidget *wing, bool leftSide, const QString &name) {
      auto *tab = new QToolButton(&window);
      // A borderless window owned by the main one (not a tool window, which macOS keeps above every
      // other window of the app, such as Sensor Config).
      tab->setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
      tab->setAttribute(Qt::WA_ShowWithoutActivating);
      tab->setCheckable(true);
      tab->setFixedSize(kWingTabWidth, kWingTabHeight);
      tab->setCursor(Qt::PointingHandCursor);
      // Rounded on the outside, flat against the window's edge, no border: the window colour, so
      // it reads as part of the window. A transparent tab window leaves the corners clear.
      tab->setAttribute(Qt::WA_TranslucentBackground);
      tab->setStyleSheet(QString(
        "QToolButton { background: palette(window); color: palette(button-text); border: none;"
        "  border-top-%1-radius: 8px; border-bottom-%1-radius: 8px; padding: 0; }"
        "QToolButton:hover { background: palette(light); }")
        .arg(leftSide ? "left" : "right"));
      auto show = [=](bool open) {
        // Closed, the arrow points the way the wing opens; open, the way it folds back.
        tab->setText(leftSide == open ? QStringLiteral("›") : QStringLiteral("‹"));
        tab->setToolTip(QString(open ? "Fold %1" : "Open %1").arg(name));
        wing->setVisible(open);
      };
      show(false);   // always folded at launch, whatever the last state was
      QObject::connect(tab, &QToolButton::toggled, &window, [=, &window](bool on) {
        show(on);
        const int shift = leftSide ? (on ? wing->maximumWidth() : -wing->maximumWidth()) : 0;
        window.setFixedSize(windowWidth(), window.height());
        if (shift) window.move(window.x() - shift, window.y());
      });
      return tab;
    };
    QToolButton *senseTab = makeWingTab(leftPane, true, QStringLiteral("Sense"));
    QToolButton *actuateTab = makeWingTab(rightPane, false, QStringLiteral("Actuate"));
    hostLayout->addWidget(leftPane);
    hostLayout->addWidget(w1, 1);
    hostLayout->addWidget(rightPane);
    // The tabs follow the window: just outside its left and right edges, at mid height; hidden
    // with it (minimised, closed) and shown with it.
    auto placeTabs = [=, &window]() {
      const QRect f = window.frameGeometry();
      // Level with the middle of the view box ("Not Running", or the live view), else mid window.
      const int midY = homeViewStack->isVisible()
                         ? homeViewStack->mapToGlobal(homeViewStack->rect().center()).y()
                         : f.center().y();
      const int y = midY - kWingTabHeight / 2;
      senseTab->move(f.left() - kWingTabWidth, y);
      actuateTab->move(f.right() + 1, y);
      const bool shown = window.isVisible() && !window.isMinimized();
      senseTab->setVisible(shown);
      actuateTab->setVisible(shown);
    };
    window.installEventFilter(new ResizeFollower(placeTabs, &window));
    homeViewStack->installEventFilter(new ResizeFollower(placeTabs, homeViewStack));
    // The window starts with both wings folded, centred as before.
    window.setFixedSize(windowWidth(), window.height());

    // Connected: offer to drive. The Actuate wing slides open (the window widens with it over
    // 0.7 s) and the EGO drive window pops out, so a quick drive is plainly one key press away.
    offerToDrive = [=, &window]() {
      // EGO gets the keyboard when nothing is assigned yet, so the drive window is live at once.
      auto popEgo = [=]() {
        if (!actuatePlayers->empty()) {
          if (QComboBox *control = (*actuatePlayers)[0].control) {
            const int keyboard = control->findText(QStringLiteral("Keyboard"));
            if (keyboard >= 0 && control->currentText().startsWith(QLatin1Char('(')))
              control->setCurrentIndex(keyboard);
          }
        }
        openControlPopout(0);
      };
      if (rightPane->isVisible()) { popEgo(); return; }
      {
        QSignalBlocker block(actuateTab);
        actuateTab->setChecked(true);
        actuateTab->setText(QStringLiteral("‹"));
        actuateTab->setToolTip(QStringLiteral("Fold Actuate"));
      }
      const int fullWidth = rightPane->maximumWidth();
      const int leftWidth = leftPane->isVisibleTo(homeHost) ? leftPane->maximumWidth() : 0;
      rightPane->setFixedWidth(0);
      rightPane->show();
      auto *slide = new QVariantAnimation(&window);
      slide->setStartValue(0);
      slide->setEndValue(fullWidth);
      slide->setDuration(700);
      slide->setEasingCurve(QEasingCurve::OutCubic);
      QObject::connect(slide, &QVariantAnimation::valueChanged, &window, [=, &window](const QVariant &v) {
        rightPane->setFixedWidth(v.toInt());
        window.setFixedSize(fixedWidth + leftWidth + v.toInt(), window.height());
      });
      QObject::connect(slide, &QVariantAnimation::finished, &window, popEgo);
      slide->start(QAbstractAnimation::DeleteWhenStopped);
    };
  }
  openSensorConfigDialog = [&](const QString &sensor_name) {
    if (syncSenseNow) syncSenseNow();   // instances get their direction's mount before they load
    QDialog dialog(&window);
    const int instance_count = std::max(1, sensor_instance_count.value(sensor_name, 1));
    auto currentInstance = std::make_shared<int>(1);
    auto displayNameForInstance = [&](int idx) -> QString {
      const QString k = sensor_mount_key(sensor_name, idx);
      return QSettings().value(QString("sensor/displayname/%1").arg(k)).toString();
    };
    auto fallbackName = [&](int idx) -> QString {
      const QString custom = displayNameForInstance(idx);
      if (!custom.isEmpty()) return custom;
      return instance_count > 1
        ? QString("%1 #%2").arg(sensor_name).arg(idx)
        : sensor_name;
    };
    dialog.setWindowTitle(QString("Calibration View - %1").arg(fallbackName(1)));
    dialog.resize(1500, 720);
    QVBoxLayout *dialogLayout = new QVBoxLayout();

    SensorMountConfig mount = getOrCreateSensorMount(sensor_mount_key(sensor_name, 1));

    QGroupBox *assemblyGroup = new QGroupBox("Assembly");
    QVBoxLayout *assemblyLayout = new QVBoxLayout();

    QHBoxLayout *instance_row = new QHBoxLayout();
    instance_row->setContentsMargins(0, 0, 0, 0);
    instance_row->setSpacing(8);
    QLabel *instance_lbl = new QLabel(instance_count > 1
      ? QString("%1 instances:").arg(instance_count)
      : QString("Instance:"));
    QComboBox *instance_combo = new QComboBox();
    for (int i = 1; i <= instance_count; ++i) {
      // The instance's own name if one was given, else its direction (Fisheye Front, Rear, ...).
      QString instanceName = displayNameForInstance(i);
      if (instanceName.isEmpty()) instanceName = kDirectionalSensors.value(sensor_name).value(i - 1);
      instance_combo->addItem(instanceName.isEmpty()
                                ? QString("%1 / %2").arg(i).arg(instance_count)
                                : QString("%1 / %2 \u00b7 %3").arg(i).arg(instance_count).arg(instanceName), i);
    }
    instance_combo->setEnabled(instance_count > 1);
    instance_combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);   // wide enough for the names
    QLineEdit *instanceNameEdit = new QLineEdit();
    instanceNameEdit->setPlaceholderText(instance_count > 1
      ? QString("%1 #1").arg(sensor_name)
      : sensor_name);
    {
      const QString saved = displayNameForInstance(1);
      if (!saved.isEmpty()) instanceNameEdit->setText(saved);
    }
    instance_row->addWidget(instance_lbl);
    instance_row->addWidget(instance_combo);
    instance_row->addWidget(new QLabel("Name:"));
    instance_row->addWidget(instanceNameEdit, 1);
    if (instance_count <= 1) {
      instance_lbl->setVisible(false);
      instance_combo->setVisible(false);
    }
    assemblyLayout->addLayout(instance_row);

    enum class AssemblyViewKey {
      Top = 0,
      Left = 1,
      Right = 2,
      Front = 3,
      Rear = 4,
      Bottom = 5,
    };

    auto viewName = [&](AssemblyViewKey view) -> QString {
      switch (view) {
        case AssemblyViewKey::Top: return "Top";
        case AssemblyViewKey::Left: return "Left";
        case AssemblyViewKey::Right: return "Right";
        case AssemblyViewKey::Front: return "Front";
        case AssemblyViewKey::Rear: return "Rear";
        case AssemblyViewKey::Bottom: return "Bottom";
      }
      return "Top";
    };

    auto viewSubtitle = [&](AssemblyViewKey view) -> QString {
      switch (view) {
        case AssemblyViewKey::Top: return "Plan view (−Z)";
        case AssemblyViewKey::Left: return "Driver side (−Y)";
        case AssemblyViewKey::Right: return "Passenger (+Y)";
        case AssemblyViewKey::Front: return "From front (−X)";
        case AssemblyViewKey::Rear: return "From rear (+X)";
        case AssemblyViewKey::Bottom: return "Underside (+Z)";
      }
      return "Plan view (−Z)";
    };

    auto allViews = QList<AssemblyViewKey>()
      << AssemblyViewKey::Top
      << AssemblyViewKey::Left
      << AssemblyViewKey::Right
      << AssemblyViewKey::Front
      << AssemblyViewKey::Rear
      << AssemblyViewKey::Bottom;

    auto createViewCombo = [&](QComboBox *box, AssemblyViewKey selected, AssemblyViewKey blocked) {
      QSignalBlocker blocker(box);
      const int desired = static_cast<int>(selected);
      box->clear();
      for (AssemblyViewKey view : allViews) {
        if (view == blocked) {
          continue;
        }
        box->addItem(viewName(view), static_cast<int>(view));
      }
      int idx = box->findData(desired);
      if (idx < 0) {
        idx = 0;
      }
      box->setCurrentIndex(idx);
    };

    QHBoxLayout *assemblyPreviewLayout = new QHBoxLayout();
    assemblyPreviewLayout->setSpacing(8);

    auto buildViewSlot = [&](const QString &slotTitle, AssemblyViewKey initialView) {
      QWidget *slot = new QWidget();
      QVBoxLayout *slotLayout = new QVBoxLayout();
      slotLayout->setContentsMargins(0, 0, 0, 0);

      QHBoxLayout *slotHeader = new QHBoxLayout();
      QLabel *slotTitleLabel = new QLabel(slotTitle);
      slotTitleLabel->setStyleSheet("font-weight: bold;");
      QComboBox *viewBox = new QComboBox();
      slotHeader->addWidget(slotTitleLabel);
      slotHeader->addWidget(viewBox, 1);
      slotLayout->addLayout(slotHeader);

      QLabel *viewPreview = new QLabel();
      viewPreview->setFixedSize(290, 150);
      viewPreview->setFrameStyle(static_cast<int>(QFrame::StyledPanel) | static_cast<int>(QFrame::Sunken));
      viewPreview->setAlignment(Qt::AlignCenter);
      slotLayout->addWidget(viewPreview);
      slot->setLayout(slotLayout);
      viewBox->setProperty("initialView", static_cast<int>(initialView));
      return std::tuple<QWidget *, QComboBox *, QLabel *>{slot, viewBox, viewPreview};
    };

    auto [primarySlot, primaryViewBox, primaryPreview] = buildViewSlot("View A", AssemblyViewKey::Front);
    auto [secondarySlot, secondaryViewBox, secondaryPreview] = buildViewSlot("View B", AssemblyViewKey::Right);
    assemblyPreviewLayout->addWidget(primarySlot, 1);
    assemblyPreviewLayout->addWidget(secondarySlot, 1);
    assemblyLayout->addLayout(assemblyPreviewLayout);

    QComboBox *framePresetBox = new QComboBox();
    framePresetBox->addItems(QStringList()
      << "Rear Baselink"
      << "Front Baselink"
      << "Vehicle Center"
      << "Rear Center"
      << "Front Center");
    framePresetBox->setCurrentText(mount.framePreset);

    QDoubleSpinBox *tx = new QDoubleSpinBox(); tx->setRange(-20.0, 20.0); tx->setDecimals(3); tx->setSingleStep(0.01); tx->setValue(mount.tx);
    QDoubleSpinBox *ty = new QDoubleSpinBox(); ty->setRange(-20.0, 20.0); ty->setDecimals(3); ty->setSingleStep(0.01); ty->setValue(mount.ty);
    QDoubleSpinBox *tz = new QDoubleSpinBox(); tz->setRange(-5.0, 10.0); tz->setDecimals(3); tz->setSingleStep(0.01); tz->setValue(mount.tz);
    QDoubleSpinBox *rxSpin = new QDoubleSpinBox(); rxSpin->setRange(0.0, 359.0); rxSpin->setDecimals(1); rxSpin->setSingleStep(0.5); rxSpin->setValue(wrapDeg360(mount.rx));
    QDoubleSpinBox *rySpin = new QDoubleSpinBox(); rySpin->setRange(0.0, 359.0); rySpin->setDecimals(1); rySpin->setSingleStep(0.5); rySpin->setValue(wrapDeg360(mount.ry));
    QDoubleSpinBox *rz = new QDoubleSpinBox(); rz->setRange(0.0, 359.0); rz->setDecimals(1); rz->setSingleStep(0.5); rz->setValue(wrapDeg360(mount.rz));

    QFormLayout *frameForm = new QFormLayout();
    frameForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    frameForm->setHorizontalSpacing(8);
    frameForm->addRow("Frame of Reference:", framePresetBox);
    assemblyLayout->addLayout(frameForm);

    auto axisCell = [&](QDoubleSpinBox *box, const QString &caption,
                        const QString &unit, const QString &tooltip) {
      QWidget *cell = new QWidget();
      QVBoxLayout *cellLayout = new QVBoxLayout(cell);
      cellLayout->setContentsMargins(0, 0, 0, 0);
      cellLayout->setSpacing(2);
      QLabel *cap = new QLabel(QString("%1 (%2)").arg(caption, unit));
      cap->setStyleSheet("QLabel { color: #6E7790; font-size: 9pt; }");
      cap->setAlignment(Qt::AlignLeft);
      box->setMinimumWidth(72);
      box->setToolTip(tooltip);
      cellLayout->addWidget(cap);
      cellLayout->addWidget(box);
      return cell;
    };

    QGroupBox *positionGroup = new QGroupBox("Position");
    positionGroup->setStyleSheet(
      "QGroupBox { font-weight: 600; }"
      "QGroupBox::title { color: #5E81AC; }");
    QHBoxLayout *positionRow = new QHBoxLayout(positionGroup);
    positionRow->setContentsMargins(8, 14, 8, 8);
    positionRow->addWidget(axisCell(tx, "X · forward", "m",
      "Distance forward (+) / back (−) from the chosen frame of reference."));
    positionRow->addWidget(axisCell(ty, "Y · right",   "m",
      "Distance right (+) / left (−) of the frame of reference."));
    positionRow->addWidget(axisCell(tz, "Z · up",      "m",
      "Height above (+) / below (−) the frame of reference."));
    assemblyLayout->addWidget(positionGroup);

    QGroupBox *orientationGroup = new QGroupBox("Orientation");
    orientationGroup->setStyleSheet(
      "QGroupBox { font-weight: 600; }"
      "QGroupBox::title { color: #B48EAD; }");
    QHBoxLayout *orientationRow = new QHBoxLayout(orientationGroup);
    orientationRow->setContentsMargins(8, 14, 8, 8);
    orientationRow->addWidget(axisCell(rxSpin, "Roll",  "°",
      "Rotation around the X axis. CARLA applies Z-Y-X order."));
    orientationRow->addWidget(axisCell(rySpin, "Pitch", "°",
      "Rotation around the Y axis (nose up / down)."));
    orientationRow->addWidget(axisCell(rz, "Yaw",   "°",
      "Rotation around the Z axis (left / right heading)."));
    assemblyLayout->addWidget(orientationGroup);

    struct MountPreset {
      const char *label;
      const char *tooltip;
      double tx, ty, tz, rx, ry, rz;
    };
    static const std::array<MountPreset, 7> kMountPresets = {{
      {"Roof Center",   "Top-of-roof, looking forward",         2.4,  0.0,  1.6, 0,   0,    0},
      {"Front Bumper",  "Front bumper, low forward-facing",     3.7,  0.0,  0.4, 0,   0,    0},
      {"Rear Bumper",   "Rear bumper, looking back",            0.0,  0.0,  0.5, 0,   0,  180},
      {"Hood",          "Hood, slight downward pitch",          3.0,  0.0,  0.9, 0,  -5,    0},
      {"Trunk",         "Trunk lid, slight downward pitch back",-0.2, 0.0, 1.0, 0,  -5, 180},
      {"Mirror · Left", "Driver-side mirror, looking out left", 2.4, -0.9, 1.0, 0,   0,  -90},
      {"Mirror · Right","Passenger mirror, looking out right",  2.4,  0.9, 1.0, 0,   0,   90},
    }};
    QGroupBox *presetsGroup = new QGroupBox("Mount Presets");
    presetsGroup->setStyleSheet(
      "QGroupBox { font-weight: 600; }"
      "QGroupBox::title { color: #A3BE8C; }");
    QGridLayout *presetsGrid = new QGridLayout(presetsGroup);
    presetsGrid->setContentsMargins(8, 14, 8, 8);
    presetsGrid->setHorizontalSpacing(6);
    presetsGrid->setVerticalSpacing(4);
    int presetCol = 0, presetRow = 0;
    for (const MountPreset &p : kMountPresets) {
      QPushButton *b = new QPushButton(QString::fromLatin1(p.label));
      b->setToolTip(QString::fromLatin1(p.tooltip));
      b->setCursor(Qt::PointingHandCursor);
      const MountPreset captured = p;
      QObject::connect(b, &QPushButton::clicked, &dialog, [=, &dialog]() {
        Q_UNUSED(dialog);
        framePresetBox->setCurrentText("Rear Baselink");
        tx->setValue(captured.tx);
        ty->setValue(captured.ty);
        tz->setValue(captured.tz);
        rxSpin->setValue(wrapDeg360(captured.rx));
        rySpin->setValue(wrapDeg360(captured.ry));
        rz->setValue(wrapDeg360(captured.rz));
      });
      presetsGrid->addWidget(b, presetRow, presetCol);
      ++presetCol;
      if (presetCol >= 4) { presetCol = 0; ++presetRow; }
    }
    QPushButton *resetBtn = new QPushButton("Reset");
    resetBtn->setToolTip("Zero out the mount pose (origin, no rotation).");
    QObject::connect(resetBtn, &QPushButton::clicked, &dialog, [=]() {
      tx->setValue(0); ty->setValue(0); tz->setValue(0);
      rxSpin->setValue(0); rySpin->setValue(0); rz->setValue(0);
    });
    presetsGrid->addWidget(resetBtn, presetRow, presetCol);
    assemblyLayout->addWidget(presetsGroup);

    QLabel *axisHint = new QLabel(
      "<small>CARLA convention: <b>+X</b> forward · <b>+Y</b> right · "
      "<b>+Z</b> up · rotations applied in Z-Y-X order.</small>");
    axisHint->setStyleSheet("QLabel { color: #6E7790; background: palette(window); padding: 0 4px; }");
    axisHint->setWordWrap(false);
    axisHint->setTextFormat(Qt::RichText);
    // On the Assembly title line, right-aligned (the title stays on the left), pinned to the corner.
    axisHint->setParent(assemblyGroup);
    assemblyGroup->installEventFilter(new ResizeFollower([assemblyGroup, axisHint]() {
      axisHint->adjustSize();
      axisHint->move(assemblyGroup->width() - axisHint->width() - 8, 0);
      axisHint->raise();
    }, assemblyGroup));

    assemblyGroup->setLayout(assemblyLayout);
    QHBoxLayout *bodyRow = new QHBoxLayout();
    bodyRow->setContentsMargins(0, 0, 0, 0);
    bodyRow->addWidget(assemblyGroup, 1);
    QWidget *configPanel = new QWidget();
    QVBoxLayout *configCol = new QVBoxLayout(configPanel);
    configCol->setContentsMargins(0, 0, 0, 0);
    bodyRow->addWidget(configPanel, 1);

#ifdef CARLA_STUDIO_WITH_QT3D
    QGroupBox *calibrationGroup = new QGroupBox("Calibration View");
    calibrationGroup->setStyleSheet(
      "QGroupBox { font-weight: 600; }"
      "QGroupBox::title { color: #D08770; }");
    QVBoxLayout *calibrationLayout = new QVBoxLayout(calibrationGroup);
    calibrationLayout->setContentsMargins(8, 14, 8, 8);

    auto *calibScene = new carla_studio::calibration::CalibrationScene();
    calibScene->setMinimumHeight(280);
    calibrationLayout->addWidget(calibScene, 1);

    QLabel *sceneHint = new QLabel(
      "Tip: pick a target type below, then click on the dark ground "
      "in the 3D scene to place it at that exact spot. Drag with the "
      "right mouse button to orbit, scroll to zoom.");
    sceneHint->setWordWrap(true);
    sceneHint->setStyleSheet(
      "QLabel { color: #6E7790; padding: 2px 4px; font-size: 9pt; "
      "background: #f5f5f5; border-radius: 3px; }");
    calibrationLayout->addWidget(sceneHint);

    QHBoxLayout *paletteRow = new QHBoxLayout();
    auto *paletteList = new QListWidget();
    paletteList->setDragEnabled(false);
    paletteList->setMaximumHeight(140);
    paletteList->setSelectionMode(QAbstractItemView::SingleSelection);
    paletteList->addItem("Checkerboard");
    paletteList->addItem("April Tag");
    paletteList->addItem("Color Checker");
    paletteList->addItem("Cone Square");
    paletteList->addItem("Cone Line");
    paletteList->addItem("Pylon Wall");
    paletteList->setCurrentRow(0);
    paletteRow->addWidget(paletteList, 1);

    QVBoxLayout *paletteBtnCol = new QVBoxLayout();
    QPushButton *addBtn   = new QPushButton("Add at center");
    QPushButton *clearBtn = new QPushButton("Clear all");
    paletteBtnCol->addWidget(addBtn);
    paletteBtnCol->addWidget(clearBtn);
    paletteBtnCol->addStretch();
    paletteRow->addLayout(paletteBtnCol);
    calibrationLayout->addLayout(paletteRow);

    auto *placedList = new QListWidget();
    placedList->setMaximumHeight(120);
    calibrationLayout->addWidget(new QLabel("Placed targets:"));
    calibrationLayout->addWidget(placedList);

    QGroupBox *coordEditGroup = new QGroupBox("Selected target pose");
    QGridLayout *coordGrid = new QGridLayout(coordEditGroup);
    coordGrid->setContentsMargins(6, 12, 6, 6);
    QDoubleSpinBox *coordX = new QDoubleSpinBox();
    QDoubleSpinBox *coordY = new QDoubleSpinBox();
    QDoubleSpinBox *coordZ = new QDoubleSpinBox();
    QDoubleSpinBox *coordYaw = new QDoubleSpinBox();
    for (auto *sp : {coordX, coordY, coordZ}) {
      sp->setRange(-2000.0, 2000.0); sp->setDecimals(2); sp->setSingleStep(0.1);
      sp->setEnabled(false);
    }
    coordYaw->setRange(-180.0, 180.0); coordYaw->setDecimals(1);
    coordYaw->setSingleStep(5.0); coordYaw->setEnabled(false);
    coordGrid->addWidget(new QLabel("X (m)"),   0, 0); coordGrid->addWidget(coordX,   0, 1);
    coordGrid->addWidget(new QLabel("Y (m)"),   0, 2); coordGrid->addWidget(coordY,   0, 3);
    coordGrid->addWidget(new QLabel("Z (m)"),   1, 0); coordGrid->addWidget(coordZ,   1, 1);
    coordGrid->addWidget(new QLabel("Yaw (°)"), 1, 2); coordGrid->addWidget(coordYaw, 1, 3);
    calibrationLayout->addWidget(coordEditGroup);

    QHBoxLayout *applyRow = new QHBoxLayout();
    QPushButton *removeBtn = new QPushButton("Remove selected");
    QPushButton *applyBtn  = new QPushButton("Save && Apply");
    applyRow->addWidget(removeBtn);
    applyRow->addStretch();
    applyRow->addWidget(applyBtn);
    calibrationLayout->addLayout(applyRow);

    QLabel *calibStatus = new QLabel("(idle)");
    calibStatus->setStyleSheet(
      "QLabel { color: #6E7790; padding: 2px 4px; font-size: 9pt; }");
    calibStatus->setWordWrap(true);
    calibrationLayout->addWidget(calibStatus);

    bodyRow->addWidget(calibrationGroup, 2);

    const QString scenario_id = qEnvironmentVariableIsSet("CARLA_STUDIO_SCENARIO")
      ? qEnvironmentVariable("CARLA_STUDIO_SCENARIO")
      : QStringLiteral("default");
    calibScene->set_targets(
      carla_studio::calibration::load_persisted(scenario_id, sensor_name));

    auto syncCoordEditor = [calibScene, coordX, coordY, coordZ, coordYaw]() {
      const int sel = calibScene->selected_index();
      const auto ts = calibScene->targets();
      const bool valid = (sel >= 0 && sel < ts.size());
      for (auto *sp : {coordX, coordY, coordZ, coordYaw}) sp->setEnabled(valid);
      if (!valid) return;
      const auto &t = ts[sel];
      QSignalBlocker b1(coordX), b2(coordY), b3(coordZ), b4(coordYaw);
      coordX->setValue(t.x);
      coordY->setValue(t.y);
      coordZ->setValue(t.z);
      coordYaw->setValue(t.yaw_deg);
    };

    auto refreshPlacedList = [placedList, calibScene, syncCoordEditor]() {
      placedList->clear();
      const auto ts = calibScene->targets();
      for (int i = 0; i < ts.size(); ++i) {
        const auto &t = ts[i];
        placedList->addItem(QString("%1: %2  (%3, %4) z=%5")
          .arg(i + 1)
          .arg(carla_studio::calibration::label_for(t.type))
          .arg(t.x, 0, 'f', 2).arg(t.y, 0, 'f', 2).arg(t.z, 0, 'f', 2));
      }
      const int sel = calibScene->selected_index();
      if (sel >= 0 && sel < placedList->count())
        placedList->setCurrentRow(sel);
      syncCoordEditor();
    };
    refreshPlacedList();
    QObject::connect(calibScene, &carla_studio::calibration::CalibrationScene::targets_changed,
                     &dialog, [refreshPlacedList](const auto &) { refreshPlacedList(); });
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    // Targets placed, moved or removed while the simulation runs appear around the ego at once, so
    // the Quick preview shows what the sensor sees of them (saved as Save & Apply would).
    QObject::connect(calibScene, &carla_studio::calibration::CalibrationScene::targets_changed, &dialog,
                     [&, calibScene, scenario_id, sensor_name](const auto &) {
      carla_studio::calibration::save_persisted(scenario_id, sensor_name, calibScene->targets());
      if (spawnCalibrationTargets) spawnCalibrationTargets();
    });
    // Targets already placed for this sensor appear as soon as Assembly opens.
    QTimer::singleShot(600, &dialog, [&]() { if (spawnCalibrationTargets) spawnCalibrationTargets(); });
#endif
    QObject::connect(calibScene, &carla_studio::calibration::CalibrationScene::selection_changed,
                     &dialog, [refreshPlacedList](int) { refreshPlacedList(); });

    QObject::connect(paletteList, &QListWidget::currentRowChanged, &dialog,
      [calibScene](int row) {
        if (row >= 0 && row <= 5)
          calibScene->set_next_drop_type(
            static_cast<carla_studio::calibration::TargetType>(row));
      });
    if (paletteList->currentRow() >= 0)
      calibScene->set_next_drop_type(
        static_cast<carla_studio::calibration::TargetType>(paletteList->currentRow()));

    QObject::connect(placedList, &QListWidget::currentRowChanged, &dialog,
      [syncCoordEditor](int) { syncCoordEditor(); });

    auto pushCoords = [calibScene, coordX, coordY, coordZ, coordYaw]() {
      const int sel = calibScene->selected_index();
      if (sel < 0) return;
      calibScene->update_target_pose(sel,
        coordX->value(), coordY->value(), coordZ->value(), coordYaw->value());
    };
    QObject::connect(coordX,   QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                     &dialog, [pushCoords](double) { pushCoords(); });
    QObject::connect(coordY,   QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                     &dialog, [pushCoords](double) { pushCoords(); });
    QObject::connect(coordZ,   QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                     &dialog, [pushCoords](double) { pushCoords(); });
    QObject::connect(coordYaw, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                     &dialog, [pushCoords](double) { pushCoords(); });

    QObject::connect(addBtn, &QPushButton::clicked, &dialog,
      [calibScene, paletteList]() {
        const int idx = paletteList->currentRow();
        if (idx < 0) return;
        calibScene->add_target_at_center(
          static_cast<carla_studio::calibration::TargetType>(idx));
      });
    QObject::connect(clearBtn, &QPushButton::clicked, &dialog,
      [calibScene]() { calibScene->clear_all(); });
    QObject::connect(removeBtn, &QPushButton::clicked, &dialog,
      [calibScene, placedList]() {
        const int idx = placedList->currentRow();
        if (idx >= 0) calibScene->remove_at(idx);
      });
    QObject::connect(applyBtn, &QPushButton::clicked, &dialog,
      [calibScene, calibStatus, scenario_id, sensor_name]() {
        const auto ts = calibScene->targets();
        carla_studio::calibration::save_persisted(scenario_id, sensor_name, ts);
        calibStatus->setText(
          QString("Saved %1 target(s). Will spawn on next START / immediately if sim is running.")
            .arg(ts.size()));
      });
#endif

    dialogLayout->addLayout(bodyRow, 1);

    auto renderAssemblyView = [&](AssemblyViewKey view, QLabel *target) {
      QPixmap pix(target->width(), target->height());
      pix.fill(QColor("#dde7f4"));
      QPainter painter(&pix);
      painter.setRenderHint(QPainter::Antialiasing, true);

      const QRectF draw_area(8, 8, pix.width() - 16, pix.height() - 16);
      painter.setPen(QPen(QColor("#3b5a8a"), 1));
      painter.setBrush(QColor("#e8efff"));
      painter.drawRoundedRect(draw_area, 8, 8);

      painter.setPen(QPen(QColor("#9bb3d6"), 0.6, Qt::DotLine));
      const double gridStep = 16.0;
      for (double x = draw_area.left() + gridStep; x < draw_area.right(); x += gridStep) {
        painter.drawLine(QPointF(x, draw_area.top() + 1), QPointF(x, draw_area.bottom() - 1));
      }
      for (double y = draw_area.top() + gridStep; y < draw_area.bottom(); y += gridStep) {
        painter.drawLine(QPointF(draw_area.left() + 1, y), QPointF(draw_area.right() - 1, y));
      }

      painter.setPen(QPen(QColor("#5a7bb0"), 1, Qt::DashLine));
      painter.drawLine(QPointF(draw_area.left(), draw_area.center().y()), QPointF(draw_area.right(), draw_area.center().y()));

      const auto origin = frameOriginRearBaselink(framePresetBox->currentText());
      const double xRearBaselink = tx->value() + origin.first;
      const double yRearBaselink = ty->value();
      const double zRearBaselink = tz->value() + origin.second;

      auto putSensor = [&](const QPointF &pt, const QColor &color, const QString &label, const QPointF &labelOffset, double angleDeg, bool showCone = true) {
        painter.setPen(QPen(color, 2));
        painter.setBrush(color);
        painter.drawEllipse(pt, 3.5, 3.5);
        if (showCone) {
          painter.save();
          painter.translate(pt);
          painter.rotate(angleDeg);
          QPolygonF cone;
          cone << QPointF(0, 0)
               << QPointF(10, -5)
               << QPointF(15, 0)
               << QPointF(10, 5);
          painter.setBrush(QColor(color.red(), color.green(), color.blue(), 36));
          painter.drawPolygon(cone);
          painter.restore();
        }
        painter.setPen(QPen(color, 1));
        painter.drawText(pt + labelOffset, label);
      };

      auto drawTopStyle = [&](bool invertedY) {
        const double carLeft = draw_area.left() + 16;
        const double carRight = draw_area.right() - 16;
        const double carTop = draw_area.top() + 22;
        const double carBottom = draw_area.bottom() - 18;
        const double carMidY = draw_area.center().y();

        painter.setPen(QPen(QColor("#1e3a8a"), 1.4));
        painter.setBrush(QColor("#cdd9ee"));
        QPainterPath carBody;
        carBody.moveTo(carLeft + 16, carTop + 8);
        carBody.lineTo(carRight - 24, carTop + 8);
        carBody.quadTo(carRight - 8, carTop + 8, carRight - 8, carMidY);
        carBody.quadTo(carRight - 8, carBottom - 8, carRight - 22, carBottom - 8);
        carBody.lineTo(carLeft + 22, carBottom - 8);
        carBody.quadTo(carLeft + 8, carBottom - 8, carLeft + 8, carMidY);
        carBody.quadTo(carLeft + 8, carTop + 8, carLeft + 16, carTop + 8);
        painter.drawPath(carBody);

        painter.setPen(QPen(QColor("#2c4a78"), 0.9));
        painter.setBrush(QColor("#b6c7e2"));
        painter.drawRoundedRect(QRectF(carLeft + 40, carTop + 12, (carRight - carLeft) - 80, (carBottom - carTop) - 24), 10, 10);

        painter.setPen(QPen(QColor("#1e3a8a"), 1));
        painter.setBrush(QColor("#3b5a8a"));
        for (double wx : {carLeft + 22.0, carRight - 22.0}) {
          painter.drawEllipse(QPointF(wx, carTop + 6), 5, 5);
          painter.drawEllipse(QPointF(wx, carBottom - 6), 5, 5);
        }

        painter.setPen(QPen(QColor("#5a7bb0"), 1, Qt::DashLine));
        painter.drawLine(QPointF(draw_area.left() + 8, draw_area.center().y()), QPointF(draw_area.right() - 8, draw_area.center().y()));

        auto mapTopX = [&](double xMeters) {
          const double minX = -1.2;
          const double maxX = vehicleLengthM + 0.4;
          return draw_area.left() + ((xMeters - minX) / (maxX - minX)) * draw_area.width();
        };
        auto mapTopY = [&](double yMeters) {
          const double minY = -1.3;
          const double maxY = 1.3;
          double v = invertedY ? -yMeters : yMeters;
          return draw_area.bottom() - ((v - minY) / (maxY - minY)) * draw_area.height();
        };

        const QPointF sensorPoint(mapTopX(xRearBaselink), mapTopY(yRearBaselink));
        putSensor(sensorPoint, QColor("#ff6b1f"), sensor_name, QPointF(8, -8), rz->value());

        painter.setPen(QPen(QColor("#1e3a8a"), 1));
        painter.drawLine(QPointF(draw_area.left() + 14, draw_area.center().y()), QPointF(draw_area.left() + 38, draw_area.center().y()));
        painter.drawLine(QPointF(draw_area.left() + 28, draw_area.center().y() - 14), QPointF(draw_area.left() + 28, draw_area.center().y() + 14));
        painter.drawText(QPointF(draw_area.left() + 42, draw_area.center().y() - 2), "+X");
        painter.drawText(QPointF(draw_area.left() + 22, draw_area.center().y() - 18), invertedY ? "−Y" : "+Y");
      };

      auto drawSideStyle = [&](bool mirrored) {
        const double bodyLeft = draw_area.left() + 16;
        const double bodyRight = draw_area.right() - 16;
        const double groundY = draw_area.bottom() - 16;
        const double roofY = draw_area.top() + 26;
        const double wheelR = 7;

        painter.setPen(QPen(QColor("#1e3a8a"), 1.4));
        painter.setBrush(QColor("#cdd9ee"));
        QPainterPath profile;
        profile.moveTo(bodyLeft + 6, groundY - 6);
        profile.lineTo(bodyLeft + 10, groundY - 22);
        profile.quadTo(bodyLeft + 22, roofY + 6, bodyLeft + 54, roofY);
        profile.lineTo(bodyRight - 58, roofY);
        profile.quadTo(bodyRight - 22, roofY + 6, bodyRight - 10, groundY - 22);
        profile.lineTo(bodyRight - 6, groundY - 6);
        profile.lineTo(bodyRight - 18, groundY - 6);
        profile.lineTo(bodyRight - 26, groundY - 1);
        profile.lineTo(bodyLeft + 26, groundY - 1);
        profile.lineTo(bodyLeft + 18, groundY - 6);
        profile.closeSubpath();
        if (mirrored) {
          painter.save();
          painter.translate(draw_area.center().x() * 2, 0);
          painter.scale(-1, 1);
          painter.drawPath(profile);
          painter.restore();
        } else {
          painter.drawPath(profile);
        }

        painter.setPen(QPen(QColor("#2c4a78"), 0.9));
        painter.setBrush(QColor("#b6c7e2"));
        painter.drawRoundedRect(QRectF(bodyLeft + 32, roofY + 3, (bodyRight - bodyLeft) - 64, 18), 5, 5);

        painter.setPen(QPen(QColor("#1e3a8a"), 1));
        painter.setBrush(QColor("#3b5a8a"));
        painter.drawEllipse(QPointF(bodyLeft + 32, groundY - 2), wheelR, wheelR);
        painter.drawEllipse(QPointF(bodyRight - 32, groundY - 2), wheelR, wheelR);

        painter.setPen(QPen(QColor("#5a7bb0"), 1, Qt::DashLine));
        painter.drawLine(QPointF(draw_area.left() + 8, groundY - 14), QPointF(draw_area.right() - 8, groundY - 14));

        auto mapSideX = [&](double xMeters) {
          const double minX = -1.2;
          const double maxX = vehicleLengthM + 0.4;
          return draw_area.left() + ((xMeters - minX) / (maxX - minX)) * draw_area.width();
        };
        auto mapSideZ = [&](double zMeters) {
          const double minZ = -0.1;
          const double maxZ = 2.0;
          return draw_area.bottom() - ((zMeters - minZ) / (maxZ - minZ)) * draw_area.height();
        };

        const QPointF sensorPoint(mapSideX(xRearBaselink), mapSideZ(zRearBaselink));
        putSensor(sensorPoint, QColor("#ff6b1f"), sensor_name, QPointF(8, -8), mirrored ? rySpin->value() : rxSpin->value());

        painter.setPen(QPen(QColor("#1e3a8a"), 1));
        painter.drawLine(QPointF(draw_area.left() + 14, groundY - 14), QPointF(draw_area.left() + 38, groundY - 14));
        painter.drawLine(QPointF(draw_area.left() + 28, groundY - 26), QPointF(draw_area.left() + 28, groundY - 2));
        painter.drawText(QPointF(draw_area.left() + 42, groundY - 10), "+X");
        painter.drawText(QPointF(draw_area.left() + 22, groundY - 30), "+Z");
      };

      auto drawFrontRearStyle = [&](bool rearView) {
        const double bodyLeft = draw_area.left() + 54;
        const double bodyRight = draw_area.right() - 54;
        const double groundY = draw_area.bottom() - 16;
        const double roofY = draw_area.top() + 26;
        const double bodyBottom = groundY - 6;
        const double wheelR = 7;

        painter.setPen(QPen(QColor("#1e3a8a"), 1.4));
        painter.setBrush(QColor("#cdd9ee"));
        QPainterPath face;
        face.moveTo(bodyLeft + 24, bodyBottom);
        face.quadTo(draw_area.center().x(), roofY - 2, bodyRight - 24, bodyBottom);
        face.lineTo(bodyRight - 20, bodyBottom - 12);
        face.lineTo(bodyLeft + 20, bodyBottom - 12);
        face.closeSubpath();
        painter.drawPath(face);

        painter.setPen(QPen(QColor("#2c4a78"), 0.9));
        painter.setBrush(QColor("#b6c7e2"));
        painter.drawRoundedRect(QRectF(draw_area.center().x() - 28, roofY + 6, 56, 20), 6, 6);

        painter.setPen(QPen(QColor("#1e3a8a"), 1));
        painter.setBrush(QColor("#3b5a8a"));
        painter.drawRect(QRectF(bodyLeft + 2, bodyBottom - 30, 18, 48));
        painter.drawRect(QRectF(bodyRight - 20, bodyBottom - 30, 18, 48));
        painter.drawEllipse(QPointF(bodyLeft + 12, bodyBottom), wheelR, wheelR);
        painter.drawEllipse(QPointF(bodyRight - 12, bodyBottom), wheelR, wheelR);

        painter.setPen(QPen(QColor("#5a7bb0"), 1, Qt::DashLine));
        painter.drawLine(QPointF(draw_area.left() + 8, draw_area.bottom() - 24), QPointF(draw_area.right() - 8, draw_area.bottom() - 24));

        auto mapFrontY = [&](double yMeters) {
          const double minY = -1.3;
          const double maxY = 1.3;
          return draw_area.center().x() + (rearView ? -1.0 : 1.0) * ((yMeters - minY) / (maxY - minY) - 0.5) * (draw_area.width() - 40);
        };
        auto mapFrontZ = [&](double zMeters) {
          const double minZ = -0.1;
          const double maxZ = 2.0;
          return draw_area.bottom() - ((zMeters - minZ) / (maxZ - minZ)) * draw_area.height();
        };

        const QPointF sensorPoint(mapFrontY(yRearBaselink), mapFrontZ(zRearBaselink));
        putSensor(sensorPoint, QColor("#ff6b1f"), sensor_name, QPointF(8, -8), rearView ? -rySpin->value() : rySpin->value());

        painter.setPen(QPen(QColor("#1e3a8a"), 1));
        painter.drawLine(QPointF(draw_area.center().x(), draw_area.bottom() - 20), QPointF(draw_area.center().x(), draw_area.bottom() - 44));
        painter.drawText(QPointF(draw_area.center().x() + 5, draw_area.bottom() - 24), rearView ? "−X" : "+X");
        painter.drawText(QPointF(draw_area.center().x() + 22, draw_area.bottom() - 8), "±Y");
      };

      painter.setPen(QPen(QColor("#1e3a8a"), 1));
      painter.setBrush(Qt::NoBrush);
      painter.drawText(QRectF(12, 10, draw_area.width(), 16), Qt::AlignLeft | Qt::AlignVCenter, viewName(view));
      painter.drawText(QRectF(12, 22, draw_area.width(), 16), Qt::AlignLeft | Qt::AlignVCenter, viewSubtitle(view));

      switch (view) {
        case AssemblyViewKey::Top: drawTopStyle(false); break;
        case AssemblyViewKey::Bottom: drawTopStyle(true); break;
        case AssemblyViewKey::Left: drawSideStyle(false); break;
        case AssemblyViewKey::Right: drawSideStyle(true); break;
        case AssemblyViewKey::Front: drawFrontRearStyle(false); break;
        case AssemblyViewKey::Rear: drawFrontRearStyle(true); break;
      }

      target->setPixmap(pix);
    };

    auto refreshViewSelectors = [&]() {
      auto resolveSelection = [](QComboBox *box) -> AssemblyViewKey {
        if (box->count() == 0) {
          return static_cast<AssemblyViewKey>(box->property("initialView").toInt());
        }
        return static_cast<AssemblyViewKey>(box->currentData().toInt());
      };
      AssemblyViewKey leftSelection  = resolveSelection(primaryViewBox);
      AssemblyViewKey rightSelection = resolveSelection(secondaryViewBox);
      if (leftSelection == rightSelection) {
        for (AssemblyViewKey k : allViews) {
          if (k != leftSelection) { rightSelection = k; break; }
        }
      }
      createViewCombo(primaryViewBox,   leftSelection,  rightSelection);
      createViewCombo(secondaryViewBox, rightSelection, leftSelection);
    };

    auto updateAssemblyPreview = [&]() {
      renderAssemblyView(static_cast<AssemblyViewKey>(primaryViewBox->currentData().toInt()), primaryPreview);
      renderAssemblyView(static_cast<AssemblyViewKey>(secondaryViewBox->currentData().toInt()), secondaryPreview);
    };

    QObject::connect(primaryViewBox, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, [&](int) { refreshViewSelectors(); updateAssemblyPreview(); });
    QObject::connect(secondaryViewBox, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, [&](int) { refreshViewSelectors(); updateAssemblyPreview(); });
    QObject::connect(framePresetBox, &QComboBox::currentTextChanged, &dialog, [&](const QString &) { updateAssemblyPreview(); });
    QObject::connect(tx, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [&](double) { updateAssemblyPreview(); });
    QObject::connect(ty, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [&](double) { updateAssemblyPreview(); });
    QObject::connect(tz, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [&](double) { updateAssemblyPreview(); });
    QObject::connect(rxSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [&](double) { updateAssemblyPreview(); });
    QObject::connect(rySpin, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [&](double) { updateAssemblyPreview(); });
    QObject::connect(rz, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [&](double) { updateAssemblyPreview(); });
    refreshViewSelectors();
    updateAssemblyPreview();

    auto writeUiToInstance = [&](int idx) {
      SensorMountConfig m;
      m.framePreset = framePresetBox->currentText();
      m.tx = tx->value(); m.ty = ty->value(); m.tz = tz->value();
      m.rx = rxSpin->value(); m.ry = rySpin->value(); m.rz = rz->value();
      sensor_mount_configs[sensor_mount_key(sensor_name, idx)] = m;
    };
    auto loadInstanceIntoUi = [&](int idx) {
      const SensorMountConfig m = getOrCreateSensorMount(sensor_mount_key(sensor_name, idx));
      framePresetBox->setCurrentText(m.framePreset);
      tx->setValue(m.tx); ty->setValue(m.ty); tz->setValue(m.tz);
      rxSpin->setValue(wrapDeg360(m.rx));
      rySpin->setValue(wrapDeg360(m.ry));
      rz->setValue(wrapDeg360(m.rz));
      const QString custom = displayNameForInstance(idx);
      QSignalBlocker b(instanceNameEdit);
      instanceNameEdit->setText(custom);
      instanceNameEdit->setPlaceholderText(instance_count > 1
        ? QString("%1 #%2").arg(sensor_name).arg(idx)
        : sensor_name);
      dialog.setWindowTitle(QString("Sensor Config - %1").arg(fallbackName(idx)));
      updateAssemblyPreview();
    };
    QObject::connect(instance_combo, qOverload<int>(&QComboBox::currentIndexChanged), &dialog,
      [&, currentInstance](int ) {
        const int newIdx = instance_combo->currentData().toInt();
        if (newIdx == *currentInstance) return;
        writeUiToInstance(*currentInstance);
        *currentInstance = newIdx;
        loadInstanceIntoUi(newIdx);
      });
    QObject::connect(instanceNameEdit, &QLineEdit::textEdited, &dialog,
      [&, currentInstance](const QString &text) {
        const QString k = sensor_mount_key(sensor_name, *currentInstance);
        QSettings().setValue(QString("sensor/displayname/%1").arg(k), text);
        dialog.setWindowTitle(QString("Sensor Config - %1").arg(fallbackName(*currentInstance)));
        const int at = instance_combo->findData(*currentInstance);   // the dropdown follows the new name
        if (at >= 0) {
          const QString shown = text.isEmpty() ? kDirectionalSensors.value(sensor_name).value(*currentInstance - 1) : text;
          instance_combo->setItemText(at, shown.isEmpty()
            ? QString("%1 / %2").arg(*currentInstance).arg(instance_count)
            : QString("%1 / %2 \u00b7 %3").arg(*currentInstance).arg(instance_count).arg(shown));
        }
      });

    QGroupBox *characteristicsGroup = new QGroupBox("Sensor Characteristics");
    QVBoxLayout *characteristicsLayout = new QVBoxLayout();
    QFormLayout *form = new QFormLayout();

    // One field per CARLA attribute of this sensor (sensorAttributeSpecs), saved per sensor under
    // sensorAttrs/<sensor>/<attribute>. Each field carries its attribute name for the Quick preview.
    QList<QWidget *> attrFields;
    {
      QSettings attrStore;
      const QList<SensorAttrSpec> specs = sensorAttributeSpecs(sensor_name);
      if (specs.isEmpty()) {
        QLabel *none = new QLabel(QStringLiteral("<i>CARLA gives this sensor no settings.</i>"));
        none->setStyleSheet("color: #888;");
        form->addRow(none);
      }
      for (const SensorAttrSpec &a : specs) {
        const QString key = QString("sensorAttrs/%1/%2").arg(sensor_name, QLatin1String(a.name));
        const double saved = attrStore.value(key, a.def).toDouble();
        QWidget *field = nullptr;
        if (a.type == 'b') {
          auto *cb = new QCheckBox();
          cb->setChecked(saved != 0.0);
          QObject::connect(cb, &QCheckBox::toggled, cb, [key](bool on) { QSettings().setValue(key, on ? 1 : 0); });
          field = cb;
        } else if (a.type == 'i') {
          auto *sb = new QSpinBox();
          sb->setRange(int(a.min), int(a.max));
          sb->setValue(int(saved));
          QObject::connect(sb, qOverload<int>(&QSpinBox::valueChanged), sb, [key](int v) { QSettings().setValue(key, v); });
          field = sb;
        } else {
          auto *ds = new QDoubleSpinBox();
          ds->setRange(a.min, a.max);
          ds->setDecimals(a.decimals);
          ds->setSingleStep(a.decimals >= 3 ? 0.001 : a.decimals == 2 ? 0.01 : a.decimals == 1 ? 0.5 : 1.0);
          ds->setValue(saved);
          QObject::connect(ds, qOverload<double>(&QDoubleSpinBox::valueChanged), ds, [key](double v) { QSettings().setValue(key, v); });
          field = ds;
        }
        field->setProperty("carlaAttr", QString::fromLatin1(a.name));
        field->setToolTip(QString("%1 (CARLA default %2)").arg(QString::fromUtf8(a.tip)).arg(a.def));
        form->addRow(QString::fromLatin1(a.name), field);
        attrFields << field;
      }
    }

    characteristicsLayout->addLayout(form);
    characteristicsGroup->setLayout(characteristicsLayout);
    // Under Mount Presets in the Assembly column, where there is room, so the window is shorter.
    assemblyLayout->addWidget(characteristicsGroup);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&, currentInstance]() {
      writeUiToInstance(*currentInstance);
      saveSensorMountConfigs();
      dialog.accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    [[maybe_unused]] QSpinBox *qpImgW = nullptr, *qpImgH = nullptr;   // camera resolution and field of view, for the Quick preview
    [[maybe_unused]] QDoubleSpinBox *qpFov = nullptr;
    if (isCameraSensorName(sensor_name)) {
      CameraOptics optics = cameraOpticsByName.value(sensor_name, CameraOptics{});

      QGroupBox *optGroup = new QGroupBox("Lens / Optics");
      QFormLayout *optForm = new QFormLayout();

      auto synthesizeLensCsv = [](const QString &model, double fovDeg, bool withVignette) -> QString {
        QString out = QString("# Synthetic %1 (FOV %2°)\n").arg(model).arg(fovDeg);
        const double thetaMax = qDegreesToRadians(fovDeg) / 2.0;
        const int N = 64;
        for (int i = 0; i <= N; ++i) {
          const double r = static_cast<double>(i) / N;
          const double theta = thetaMax * r;
          double rp = r;
          if (model == "fisheye-equidistant") {
            rp = (theta) / thetaMax;
          } else if (model == "fisheye-equisolid") {
            rp = 2.0 * std::sin(theta / 2.0) / (2.0 * std::sin(thetaMax / 2.0));
          } else if (model == "rectilinear") {
            const double tMax = std::tan(thetaMax);
            rp = (tMax > 1e-9) ? std::tan(theta) / tMax : r;
          }
          QString row = QString("%1;%2").arg(r, 0, 'f', 5).arg(rp, 0, 'f', 5);
          if (withVignette) {
            const double v = std::pow(std::cos(theta), 4.0);
            row += QString(";%1").arg(v, 0, 'f', 5);
          }
          out += row + "\n";
        }
        return out;
      };
      auto lensModelKey = [](const QString &id) -> QString { return "synth://" + id; };
      QComboBox *presetCombo = new QComboBox();
      presetCombo->addItem("(Default rectilinear)",          QString());
      presetCombo->addItem("Fisheye · equidistant 180°",     lensModelKey("fisheye-equidistant-180"));
      presetCombo->addItem("Fisheye · equisolid 190°",       lensModelKey("fisheye-equisolid-190"));
      presetCombo->addItem("Rectilinear · 90° (mild)",       lensModelKey("rectilinear-90"));
      presetCombo->addItem("Rectilinear · 60° + vignette",   lensModelKey("rectilinear-60-vignette"));
      presetCombo->addItem("Custom (load CSV…)",              QString("__custom__"));
      const int restoreIdx = presetCombo->findText(optics.preset);
      if (restoreIdx >= 0) presetCombo->setCurrentIndex(restoreIdx);
      optForm->addRow("Preset:", presetCombo);

      // Datasheet-derived sensor presets and CARLA post-process profiles.
      static const QList<studio::sensors::CameraPreset> kSensorPresets = []() {
        QFile f(":/sensors/camera_presets.json");
        if (!f.open(QIODevice::ReadOnly)) return QList<studio::sensors::CameraPreset>{};
        return studio::sensors::parseCatalog(f.readAll());
      }();
      QComboBox *sensorPresetCombo = new QComboBox();
      sensorPresetCombo->addItem("(none - manual)", QString());
      for (const auto &sp : kSensorPresets)
        sensorPresetCombo->addItem(sp.displayName, sp.id);
      QComboBox *sensorLensCombo = new QComboBox();
      QComboBox *sensorModeCombo = new QComboBox();
      QLabel *sensorSummary = new QLabel();
      sensorSummary->setWordWrap(true);
      sensorSummary->setTextFormat(Qt::RichText);
      sensorSummary->setOpenExternalLinks(true);
      sensorSummary->setStyleSheet("color:#555;");
      QComboBox *profileCombo = new QComboBox();
      profileCombo->addItem("(server default)", QString());
      for (const QString &pn : studio::sensors::builtinProfileNames())
        profileCombo->addItem(pn, pn);
      profileCombo->setToolTip("CARLA 1.0 post_process_profile attribute; read at spawn time only.");
      QDoubleSpinBox *tickSpin = new QDoubleSpinBox();
      tickSpin->setRange(0.0, 10.0); tickSpin->setDecimals(4); tickSpin->setSingleStep(0.01);
      tickSpin->setSuffix(" s"); tickSpin->setSpecialValueText("(every frame)");
      tickSpin->setValue(optics.sensorTick);
      optForm->addRow("Sensor preset:", sensorPresetCombo);
      optForm->addRow("Lens option:", sensorLensCombo);
      optForm->addRow("Mode:", sensorModeCombo);
      optForm->addRow(sensorSummary);
      optForm->addRow("Post-process profile:", profileCombo);
      optForm->addRow("sensor_tick:", tickSpin);
      {
        const int pi = profileCombo->findData(optics.profile);
        if (pi >= 0) profileCombo->setCurrentIndex(pi);
      }

      QSpinBox *imgWSpin = new QSpinBox(); imgWSpin->setRange(64, 8192); imgWSpin->setValue(optics.imgW);
      QSpinBox *imgHSpin = new QSpinBox(); imgHSpin->setRange(64, 8192); imgHSpin->setValue(optics.imgH);
      QHBoxLayout *resRow = new QHBoxLayout();
      resRow->addWidget(imgWSpin); resRow->addWidget(new QLabel("×")); resRow->addWidget(imgHSpin);
      optForm->addRow("Resolution (px):", resRow);

      QDoubleSpinBox *fovSpin = new QDoubleSpinBox();
      fovSpin->setRange(10.0, 220.0); fovSpin->setSuffix("°"); fovSpin->setValue(optics.fov);
      optForm->addRow("Field of view:", fovSpin);

      QDoubleSpinBox *kSpin = new QDoubleSpinBox();
      kSpin->setRange(-2.0, 2.0); kSpin->setDecimals(4); kSpin->setSingleStep(0.01);
      kSpin->setValue(optics.lensK);
      kSpin->setToolTip("CARLA blueprint attribute lens_k - linear radial coefficient.");
      optForm->addRow("lens_k:", kSpin);

      QDoubleSpinBox *kcubeSpin = new QDoubleSpinBox();
      kcubeSpin->setRange(-2.0, 2.0); kcubeSpin->setDecimals(4); kcubeSpin->setSingleStep(0.01);
      kcubeSpin->setValue(optics.lensKcube);
      kcubeSpin->setToolTip("CARLA blueprint attribute lens_kcube - cubic radial coefficient.");
      optForm->addRow("lens_kcube:", kcubeSpin);

      QDoubleSpinBox *xSize = new QDoubleSpinBox();
      xSize->setRange(0.0, 1.0); xSize->setDecimals(4); xSize->setSingleStep(0.01);
      xSize->setValue(optics.lensXSize);
      QDoubleSpinBox *ySize = new QDoubleSpinBox();
      ySize->setRange(0.0, 1.0); ySize->setDecimals(4); ySize->setSingleStep(0.01);
      ySize->setValue(optics.lensYSize);
      QHBoxLayout *lensSizeRow = new QHBoxLayout();
      lensSizeRow->addWidget(xSize); lensSizeRow->addWidget(new QLabel("×")); lensSizeRow->addWidget(ySize);
      optForm->addRow("lens size (m):", lensSizeRow);

      QDoubleSpinBox *vFalloff = new QDoubleSpinBox();
      vFalloff->setRange(0.0, 20.0); vFalloff->setDecimals(2); vFalloff->setSingleStep(0.1);
      vFalloff->setValue(optics.lensCircleFalloff);
      vFalloff->setToolTip("CARLA blueprint attribute lens_circle_falloff - vignette exponent.");
      optForm->addRow("vignette falloff:", vFalloff);

      QDoubleSpinBox *vMult = new QDoubleSpinBox();
      vMult->setRange(0.0, 5.0); vMult->setDecimals(2); vMult->setSingleStep(0.1);
      vMult->setValue(optics.lensCircleMultiplier);
      vMult->setToolTip("CARLA blueprint attribute lens_circle_multiplier.");
      optForm->addRow("vignette mult:", vMult);

      QDoubleSpinBox *chromAb = new QDoubleSpinBox();
      chromAb->setRange(0.0, 5.0); chromAb->setDecimals(2); chromAb->setSingleStep(0.05);
      chromAb->setValue(optics.chromaticAberration);
      chromAb->setToolTip("CARLA blueprint attribute chromatic_aberration_intensity (RGB camera).");
      optForm->addRow("chromatic aberration:", chromAb);

      optGroup->setLayout(optForm);
      configCol->addWidget(optGroup);
      qpImgW = imgWSpin; qpImgH = imgHSpin; qpFov = fovSpin;   // the Quick preview (below) follows these

      auto applyPreset = [&, presetCombo, fovSpin, kSpin, kcubeSpin,
                          vFalloff, vMult, synthesizeLensCsv]() {
        const QString id = presetCombo->currentData().toString();
        if (id.isEmpty()) {
          kSpin->setValue(0.0);
          kcubeSpin->setValue(0.0);
          fovSpin->setValue(90.0);
          return;
        }
        QString csvText;
        QString hint = presetCombo->currentText();
        if (id == "__custom__") {
          const QString f = QFileDialog::getOpenFileName(&dialog,
            "Select lens CSV", QDir::homePath(),
            "Lens CSV (*.csv);;All files (*)");
          if (f.isEmpty()) return;
          QFile in(f);
          if (!in.open(QIODevice::ReadOnly)) return;
          csvText = QString::fromUtf8(in.readAll());
          hint = QFileInfo(f).fileName();
        } else if (id.startsWith("synth://")) {
          const QString tag = id.mid(QString("synth://").size());
          if      (tag == "fisheye-equidistant-180")   csvText = synthesizeLensCsv("fisheye-equidistant", 180.0, false);
          else if (tag == "fisheye-equisolid-190")     csvText = synthesizeLensCsv("fisheye-equisolid",   190.0, false);
          else if (tag == "rectilinear-90")            csvText = synthesizeLensCsv("rectilinear",          90.0, false);
          else if (tag == "rectilinear-60-vignette")   csvText = synthesizeLensCsv("rectilinear",          60.0, true);
          hint = tag;
        }
        if (csvText.isEmpty()) return;
        const LensFit fit = fitRadialLensCsv(csvText, hint);
        fovSpin->setValue(fit.fov);
        kSpin->setValue(fit.k);
        kcubeSpin->setValue(fit.kcube);
        if (fit.hasVignette) {
          vFalloff->setValue(fit.vignetteFalloff);
          vMult->setValue(fit.vignetteMultiplier);
        }
      };
      QObject::connect(presetCombo,
        QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog,
        [applyPreset](int) { applyPreset(); });

      auto currentSensorPreset = [sensorPresetCombo]() -> const studio::sensors::CameraPreset * {
        const QString id = sensorPresetCombo->currentData().toString();
        for (const auto &sp : kSensorPresets)
          if (sp.id == id) return &sp;
        return nullptr;
      };
      auto describeSensorPreset = [sensorSummary, currentSensorPreset, sensorLensCombo, sensorModeCombo]() {
        const auto *sp = currentSensorPreset();
        if (!sp) { sensorSummary->clear(); return; }
        QStringList bits;
        bits << QString("%1 %2").arg(sp->sensorMaker, sp->sensorPart).trimmed();
        bits << QString("%1×%2").arg(sp->activeWidth).arg(sp->activeHeight);
        if (!sp->shutter.isEmpty()) bits << sp->shutter + " shutter";
        if (!sp->chroma.isEmpty()) bits << sp->chroma;
        if (sp->hdrDb) bits << QString("%1 dB HDR").arg(*sp->hdrDb);
        if (sp->pixelUm) bits << QString("%1 µm pixel").arg(*sp->pixelUm);
        if (!sp->interface.isEmpty()) bits << sp->interface;
        QString html = bits.join(" · ");
        const auto attrs = studio::sensors::toCarlaAttrs(*sp, sensorLensCombo->currentIndex(),
                                                         sensorModeCombo->currentIndex());
        if (attrs.blueprintId.endsWith("fisheye"))
          html += "<br><b>Lens wider than 170° - use the Fisheye camera sensor.</b>";
        if (!sp->sourceUrl.isEmpty())
          html += QString("<br><small>Datasheet-derived: <a href=\"%1\">source</a></small>").arg(sp->sourceUrl);
        sensorSummary->setText(html);
      };
      auto applySensorPreset = [=]() {
        const auto *sp = currentSensorPreset();
        if (!sp) {   // manual: the lens sets the field of view, the mode the resolution and tick
          if (sensorLensCombo->currentIndex() >= 0)
            fovSpin->setValue(sensorLensCombo->currentData().toDouble());
          if (sensorModeCombo->currentIndex() >= 0) {
            const QVariantList m = sensorModeCombo->currentData().toList();
            imgWSpin->setValue(m.value(0).toInt());
            imgHSpin->setValue(m.value(1).toInt());
            tickSpin->setValue(1.0 / m.value(2).toDouble());
          }
          describeSensorPreset();
          return;
        }
        const auto a = studio::sensors::toCarlaAttrs(*sp, sensorLensCombo->currentIndex(),
                                                     sensorModeCombo->currentIndex());
        imgWSpin->setValue(a.imageSizeX);
        imgHSpin->setValue(a.imageSizeY);
        fovSpin->setValue(a.fov);
        tickSpin->setValue(a.sensorTick);
        describeSensorPreset();
      };
      auto fillLensAndModes = [=]() {
        sensorLensCombo->blockSignals(true);
        sensorModeCombo->blockSignals(true);
        sensorLensCombo->clear();
        sensorModeCombo->clear();
        if (const auto *sp = currentSensorPreset()) {
          for (const auto &l : sp->lensOptions) {
            QString t = l.label.isEmpty() ? QStringLiteral("lens") : l.label;
            if (l.hfov) t += QString(" (%1° H)").arg(*l.hfov);
            sensorLensCombo->addItem(t);
          }
          for (const auto &m : sp->fpsModes)
            sensorModeCombo->addItem(QString("%1×%2 @ %3 fps").arg(m.width).arg(m.height).arg(m.fps));
        } else {   // manual: common lenses and modes, none chosen until the user picks one
          const std::pair<const char *, double> lenses[] = {
            {"Narrow (60°)", 60.0}, {"Standard (90°)", 90.0}, {"Wide (120°)", 120.0},
            {"Ultra-wide (150°)", 150.0}, {"Fisheye (180°)", 180.0}};
          for (const auto &[label, fov] : lenses) sensorLensCombo->addItem(QString::fromUtf8(label), fov);
          const int modes[][3] = {{640, 480, 30}, {1280, 720, 30}, {1920, 1080, 30}, {1920, 1080, 60}, {3840, 2160, 30}};
          for (const auto &md : modes)
            sensorModeCombo->addItem(QString("%1×%2 @ %3 fps").arg(md[0]).arg(md[1]).arg(md[2]),
                                     QVariantList{md[0], md[1], md[2]});
          sensorLensCombo->setCurrentIndex(-1);
          sensorModeCombo->setCurrentIndex(-1);
        }
        sensorLensCombo->blockSignals(false);
        sensorModeCombo->blockSignals(false);
      };
      {
        const int si = sensorPresetCombo->findData(optics.sensorPresetId);
        if (si > 0) {
          sensorPresetCombo->blockSignals(true);
          sensorPresetCombo->setCurrentIndex(si);
          sensorPresetCombo->blockSignals(false);
          fillLensAndModes();
          describeSensorPreset();
        } else {
          fillLensAndModes();   // manual: the common lenses and modes are there to pick from
        }
      }
      QObject::connect(sensorPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog, [=](int) { fillLensAndModes(); applySensorPreset(); });
      QObject::connect(sensorLensCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog, [=](int) { applySensorPreset(); });
      QObject::connect(sensorModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog, [=](int) { applySensorPreset(); });

      QObject::connect(&dialog, &QDialog::accepted, &dialog,
        [&, sensor_name, presetCombo, imgWSpin, imgHSpin, fovSpin, kSpin, kcubeSpin,
         xSize, ySize, vFalloff, vMult, chromAb, sensorPresetCombo, profileCombo, tickSpin]() {
          CameraOptics o;
          o.preset = presetCombo->currentText();
          o.imgW = imgWSpin->value();
          o.imgH = imgHSpin->value();
          o.fov = fovSpin->value();
          o.lensK = kSpin->value();
          o.lensKcube = kcubeSpin->value();
          o.lensXSize = xSize->value();
          o.lensYSize = ySize->value();
          o.lensCircleFalloff = vFalloff->value();
          o.lensCircleMultiplier = vMult->value();
          o.chromaticAberration = chromAb->value();
          o.sensorPresetId = sensorPresetCombo->currentData().toString();
          o.profile = profileCombo->currentData().toString();
          o.sensorTick = tickSpin->value();
          cameraOpticsByName[sensor_name] = o;
        });

    }

    // Quick preview, for every sensor: while the simulation runs, this sensor's own blueprint on the
    // ego at this dialog's mount, with its Sensor Characteristics, drawn as its preview tile draws it
    // (camera image, depth, segmentation, lidar points, radar plot, ultrasonic beam, GNSS / IMU values).
    // Respawned 0.4 s after any change; removed when the dialog closes.
    QGroupBox *liveGroup = new QGroupBox(QStringLiteral("Quick preview"));
    auto *liveLayout = new QVBoxLayout(liveGroup);
    QLabel *liveView = new QLabel(QStringLiteral("Start the simulation to see this sensor live"));
    liveView->setAlignment(Qt::AlignCenter);
    liveView->setMinimumHeight(180);
    liveView->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);   // frames never resize it
    liveView->setStyleSheet("QLabel { background: #111; color: #AAA; border-radius: 4px; }");
    liveLayout->addWidget(liveView);
    configCol->addWidget(liveGroup, 1);
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    {
      struct LiveSensor {
        carla::SharedPtr<cc::Sensor> sensor;
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
        std::shared_ptr<std::atomic<qint64>> lastEventMs = std::make_shared<std::atomic<qint64>>(0);
      };
      auto live = std::make_shared<LiveSensor>();
      auto stopLive = [live]() {
        if (!live->sensor) return;
        try { live->sensor->Stop(); live->sensor->Destroy(); } catch (...) {}
        live->sensor.reset();
      };
      auto *liveRestart = new QTimer(&dialog);
      liveRestart->setSingleShot(true);
      liveRestart->setInterval(400);
      auto liveRestartLater = [liveRestart]() { liveRestart->start(1500); };
      const QuickPreviewSpec spec = quickPreviewSpecFor(sensor_name);
      auto attrValue = [attrFields](const char *name, double fallback) {
        for (QWidget *f : attrFields) {
          if (f->property("carlaAttr").toString() != QLatin1String(name)) continue;
          if (auto *d = qobject_cast<QDoubleSpinBox *>(f)) return d->value();
          if (auto *i = qobject_cast<QSpinBox *>(f)) return double(i->value());
          if (auto *c = qobject_cast<QCheckBox *>(f)) return c->isChecked() ? 1.0 : 0.0;
        }
        return fallback;
      };
      // Event sensors (ultrasonic, obstacle) report only when they see something: after 0.3 s of
      // silence the picture goes back to clear.
      if (spec.kind == PictureKind::Sonar) {
        auto *clearTimer = new QTimer(liveView);
        clearTimer->setInterval(150);
        QPointer<QLabel> view(liveView);
        QObject::connect(clearTimer, &QTimer::timeout, liveView, [live, view, attrValue]() {
          if (!view || !live->sensor) return;
          if (QDateTime::currentMSecsSinceEpoch() - live->lastEventMs->load() < 300) return;
          view->setPixmap(QPixmap::fromImage(sonarPicture(-1.0, attrValue("distance", 4.5)))
                            .scaled(view->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        });
        clearTimer->start();
      }
      // By reference: the driver's client and ego appear after Start, possibly while this dialog is open.
      // Without a driver, the car the preview tiles ride on serves.
      auto startLive = [=, &dialog, &inAppDriveClient, &in_app_drive_vehicle, &previewEgoNow]() {
        stopLive();
        std::shared_ptr<cc::Client> liveClient = inAppDriveClient;
        carla::SharedPtr<cc::Actor> liveEgo = in_app_drive_vehicle;
        if ((!liveClient || !liveEgo) && previewEgoNow) std::tie(liveClient, liveEgo) = previewEgoNow();
        if (!liveClient || !liveEgo) {
          liveView->setText(QStringLiteral("Start the simulation to see this sensor live"));
          liveRestartLater();   // the ego may still be spawning: look again shortly
          return;
        }
        try {
          auto world = liveClient->GetWorld();
          auto lib = world.GetBlueprintLibrary();
          const auto *found = lib ? lib->Find(spec.blueprint) : nullptr;
          if (!found) {
            liveView->setText(QString("This simulator has no %1").arg(QString::fromStdString(spec.blueprint)));
            return;
          }
          auto bp = *found;
          // Every Sensor Characteristics field the blueprint knows, as set in this dialog.
          for (QWidget *f : attrFields) {
            const std::string name = f->property("carlaAttr").toString().toStdString();
            if (!bp.ContainsAttribute(name)) continue;
            if (spec.camera && (name == "image_size_x" || name == "image_size_y" || name == "fov")) continue;
            QString v;
            if (auto *d = qobject_cast<QDoubleSpinBox *>(f)) v = QString::number(d->value(), 'f', 6);
            else if (auto *i = qobject_cast<QSpinBox *>(f)) v = QString::number(i->value());
            else if (auto *c = qobject_cast<QCheckBox *>(f)) v = c->isChecked() ? "true" : "false";
            try { bp.SetAttribute(name, v.toStdString()); } catch (...) {}
          }
          if (spec.camera) {
            // A small frame of the same shape and field of view (a fisheye is a 120° frame with the
            // Kannala-Brandt remap, as its tiles are).
            const double w = qpImgW ? qpImgW->value() : attrValue("image_size_x", 800);
            const double h = qpImgH ? qpImgH->value() : attrValue("image_size_y", 600);
            const double aspect = w > 0 ? h / w : 0.5625;
            bp.SetAttribute("image_size_x", "320");
            bp.SetAttribute("image_size_y", std::to_string(std::max(90, int(320 * aspect))));
            const double fov = spec.kind == PictureKind::Fisheye ? 120.0 : (qpFov ? qpFov->value() : attrValue("fov", 90));
            bp.SetAttribute("fov", std::to_string(std::min(170.0, fov)));
          }
          if (bp.ContainsAttribute("sensor_tick")) {   // a preview never needs more than 10 a second
            const double tick = attrValue("sensor_tick", 0.0);
            bp.SetAttribute("sensor_tick", std::to_string(std::max(tick, 0.1)));
          }
          const cg::Transform mountPose{mountInActorFrame(framePresetBox->currentText(), tx->value(), ty->value(), tz->value()),
                                        cg::Rotation{float(rySpin->value()), float(rz->value()), float(rxSpin->value())}};
          liveView->setText(QStringLiteral("Waiting for the first reading…"));
          auto actor = world.SpawnActor(bp, mountPose, liveEgo.get());
          live->sensor = std::static_pointer_cast<cc::Sensor>(actor);
          auto alive = live->alive;
          auto lastEventMs = live->lastEventMs;
          QPointer<QLabel> view(liveView);
          const PictureKind kind = spec.kind;
          const double rangeM = kind == PictureKind::Sonar ? attrValue("distance", 4.5) : attrValue("range", 0.0);
          const double hfov = attrValue("horizontal_fov", 0.0);
          live->sensor->Listen([alive, lastEventMs, view, kind, rangeM, hfov](carla::SharedPtr<carla::sensor::SensorData> data) {
            if (!alive->load()) return;
            try {
              const QImage frame = sensorPicture(kind, data, rangeM, hfov);
              if (frame.isNull()) return;
              lastEventMs->store(QDateTime::currentMSecsSinceEpoch());
              QMetaObject::invokeMethod(qApp, [alive, view, frame]() {
                if (!alive->load() || !view) return;
                view->setPixmap(QPixmap::fromImage(frame).scaled(view->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
              }, Qt::QueuedConnection);
            } catch (...) {}
          });
          if (kind == PictureKind::Sonar)   // starts clear until something comes into range
            liveView->setPixmap(QPixmap::fromImage(sonarPicture(-1.0, rangeM)).scaled(liveView->size(), Qt::KeepAspectRatio));
          if (kind == PictureKind::Event)
            liveView->setText(QStringLiteral("Waiting for an event (it reports only when one happens)"));
        } catch (const std::exception &e) {
          liveView->setText(QString("Quick preview unavailable: %1").arg(QString::fromLocal8Bit(e.what())));
        }
        Q_UNUSED(dialog);
      };
      QObject::connect(liveRestart, &QTimer::timeout, &dialog, startLive);
      for (QDoubleSpinBox *s : {tx, ty, tz, rxSpin, rySpin, rz})
        QObject::connect(s, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [liveRestart]() { liveRestart->start(); });
      if (qpFov) QObject::connect(qpFov, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [liveRestart]() { liveRestart->start(); });
      for (QSpinBox *s : {qpImgW, qpImgH})
        if (s) QObject::connect(s, qOverload<int>(&QSpinBox::valueChanged), &dialog, [liveRestart]() { liveRestart->start(); });
      for (QWidget *f : attrFields) {
        if (auto *d = qobject_cast<QDoubleSpinBox *>(f)) QObject::connect(d, qOverload<double>(&QDoubleSpinBox::valueChanged), &dialog, [liveRestart]() { liveRestart->start(); });
        else if (auto *i = qobject_cast<QSpinBox *>(f)) QObject::connect(i, qOverload<int>(&QSpinBox::valueChanged), &dialog, [liveRestart]() { liveRestart->start(); });
        else if (auto *c = qobject_cast<QCheckBox *>(f)) QObject::connect(c, &QCheckBox::toggled, &dialog, [liveRestart]() { liveRestart->start(); });
      }
      QObject::connect(framePresetBox, &QComboBox::currentTextChanged, &dialog, [liveRestart]() { liveRestart->start(); });
      // Another instance (e.g. Fisheye 2 / 4, the rear one) loads its own mount: show that one.
      QObject::connect(instance_combo, qOverload<int>(&QComboBox::currentIndexChanged), &dialog,
                       [liveRestart]() { liveRestart->start(); });
      QObject::connect(&dialog, &QDialog::finished, &dialog, [live, stopLive]() {
        live->alive->store(false);
        stopLive();
      });
      QTimer::singleShot(0, &dialog, startLive);
    }
#endif

    QHBoxLayout *configuringRow = new QHBoxLayout();
    configuringRow->addStretch(1);
    QLabel *configuringLabel = new QLabel(QString("Configuring: %1").arg(sensor_name));
    configuringLabel->setStyleSheet(
      "color: #777; font-style: italic; padding: 2px 4px;");
    configuringRow->addWidget(configuringLabel);
    dialogLayout->addLayout(configuringRow);

    dialogLayout->addWidget(buttons);
    dialog.setLayout(dialogLayout);
    if (setPreviewsPaused) setPreviewsPaused(true);   // open previews show "Paused for Assembly"
    // Not modal: Start, Stop and the rest of Studio stay usable while a sensor is configured. The
    // local loop keeps this function (and the dialog's state) alive until the dialog closes.
    dialog.setModal(false);
    dialog.show();
    {
      QEventLoop untilClosed;
      QObject::connect(&dialog, &QDialog::finished, &untilClosed, &QEventLoop::quit);
      untilClosed.exec();
    }
    if (setPreviewsPaused) setPreviewsPaused(false);
    if (restartTilesForSensor) restartTilesForSensor(sensor_name);   // its Sensor Characteristics may have changed
  };

  // Returns a pre-defined SensorMountConfig for a known directional sensor name.
  // These coordinates (tx,ty,tz in metres; rx=roll, ry=pitch, rz=yaw in degrees)
  // match the attach transforms used by startSensorPreview.
  auto directionalMountFor = [](const QString &dirName) -> SensorMountConfig {
    SensorMountConfig m;
    m.framePreset = "Vehicle Center";
    if (dirName == "Fisheye Front") {
      // Exterior front-center, just above grille line, looking forward.
      m.tx=2.15; m.ty=0.00; m.tz=1.32; m.rx=0.0; m.ry=-2.0; m.rz=  0.0;
    } else if (dirName == "Fisheye Rear") {
      // Exterior rear-center, just above trunk line, looking backward.
      m.tx=-2.10; m.ty=0.00; m.tz=1.30; m.rx=0.0; m.ry=-2.0; m.rz=180.0;
    } else if (dirName == "Fisheye Left") {
      // Exterior left mirror region, looking left.
      m.tx=0.35; m.ty=-1.18; m.tz=1.36; m.rx=0.0; m.ry=-2.0; m.rz=-90.0;
    } else if (dirName == "Fisheye Right") {
      // Exterior right mirror region, looking right.
      m.tx=0.35; m.ty= 1.18; m.tz=1.36; m.rx=0.0; m.ry=-2.0; m.rz= 90.0;
    } else if (dirName == "Camera Front") {
      m.tx=1.90; m.ty=0.00; m.tz=1.35; m.rx=0.0; m.ry=0.0; m.rz=  0.0;
    } else if (dirName == "Camera Rear") {
      m.tx=-1.90; m.ty=0.00; m.tz=1.35; m.rx=0.0; m.ry=0.0; m.rz=180.0;
    } else if (dirName == "Camera Left") {
      m.tx=0.00; m.ty=-0.90; m.tz=1.40; m.rx=0.0; m.ry=0.0; m.rz=-90.0;
    } else if (dirName == "Camera Right") {
      m.tx=0.00; m.ty= 0.90; m.tz=1.40; m.rx=0.0; m.ry=0.0; m.rz= 90.0;
    } else if (dirName == "Camera Cabin") {
      // Interior RGB camera at the rear-view mirror location, looking into cabin.
      m.tx=0.62; m.ty=0.00; m.tz=1.44; m.rx=0.0; m.ry=-4.0; m.rz=180.0;
    } else if (dirName == "Sonar Front" || dirName == "Radar Front") {
      m.tx=2.50; m.ty=0.00; m.tz=0.50; m.rx=0.0; m.ry=0.0; m.rz=  0.0;
    } else if (dirName == "Sonar Rear"  || dirName == "Radar Rear") {
      m.tx=-2.50; m.ty=0.00; m.tz=0.50; m.rx=0.0; m.ry=0.0; m.rz=180.0;
    } else if (dirName == "Sonar Left"  || dirName == "Radar Left") {
      m.tx=0.00; m.ty=-0.95; m.tz=0.50; m.rx=0.0; m.ry=0.0; m.rz=-90.0;
    } else if (dirName == "Sonar Right" || dirName == "Radar Right") {
      m.tx=0.00; m.ty= 0.95; m.tz=0.50; m.rx=0.0; m.ry=0.0; m.rz= 90.0;
    } else {
      m.tx=1.55; m.ty=0.00; m.tz=1.25; m.rx=0.0; m.ry=0.0; m.rz=0.0;
    }
    return m;
  };

  auto wireCategory = [&](QString categoryName, std::vector<QCheckBox *> &checks, std::vector<QPushButton *> &gears,
                          std::vector<QPushButton *> &pluses, std::vector<QLabel *> &sensor_count_labels,
                          std::vector<int> &sensor_counts, QLabel *countLabel) {
    auto updateCategoryCount = [countLabel, &checks, &sensor_counts, categoryName]() {
      int totalCount = 0;
      for (size_t j = 0; j < checks.size(); ++j) {
        if (checks[j] && checks[j]->isChecked()) {
          totalCount += sensor_counts[j];
        }
      }
      countLabel->setText(QString("×%1").arg(totalCount));
    };

    for (size_t i = 0; i < checks.size(); ++i) {
      QCheckBox *check = checks[i];
      QPushButton *gear = gears[i];
      QPushButton *plus = pluses[i];
      QLabel *sensor_count_label = sensor_count_labels[i];
      QObject::connect(check, &QCheckBox::toggled, &window, [&, i, gear, sensor_count_label, updateCategoryCount](bool checked) {
        gear->setEnabled(checked);
        sensor_count_label->setText(QString("x%1").arg(checked ? sensor_counts[i] : 0));
        const QString sn = checks[i]->property("sensor_name").toString();
        sensor_instance_count[sn] = checked ? sensor_counts[i] : 0;
        updateCategoryCount();
      });
      QObject::connect(plus, &QPushButton::clicked, &window, [&, i, check, sensor_count_label, updateCategoryCount]() {
        sensor_counts[i] += 1;
        const QString sn = check->property("sensor_name").toString();
        const QStringList dirs = kDirectionalSensors.value(sn);
        const int newInst = sensor_counts[i];
        SensorMountConfig newMount;
        if (!dirs.isEmpty() && newInst <= dirs.size()) {
          newMount = directionalMountFor(dirs[newInst - 1]);
        } else {
          newMount = frontCenterMountForFrame("Rear Baselink");
        }
        sensor_mount_configs[sensor_mount_key(sn, newInst)] = newMount;
        sensor_instance_count[sn] = sensor_counts[i];
        if (!check->isChecked()) {
          check->setChecked(true);
        }
        sensor_count_label->setText(QString("x%1").arg(sensor_counts[i]));
        updateCategoryCount();
      });
      QObject::connect(plus, &QPushButton::customContextMenuRequested, &window,
                        [&, i, check, sensor_count_label, updateCategoryCount]() {
        if (sensor_counts[i] <= 0) return;
        sensor_counts[i] -= 1;
        const QString sn = check->property("sensor_name").toString();
        sensor_instance_count[sn] = sensor_counts[i];
        sensor_count_label->setText(QString("x%1").arg(sensor_counts[i]));
        if (sensor_counts[i] == 0 && check->isChecked()) {
          check->setChecked(false);
        } else {
          updateCategoryCount();
        }
      });
    }
    updateCategoryCount();
  };

  wireCategory("Camera", cameraChecks, cameraGears, cameraPluses, cameraSensorCountLabels, cameraSensorCounts, cameraCountLabel);
  wireCategory("RADAR",  radarChecks,  radarGears,  radarPluses,  radarSensorCountLabels,  radarSensorCounts,  radarCountLabel);
  wireCategory("LiDAR",  lidarChecks,  lidarGears,  lidarPluses,  lidarSensorCountLabels,  lidarSensorCounts,  lidarCountLabel);
  wireCategory("NAV", navChecks, navGears, navPluses, navSensorCountLabels, navSensorCounts, navCountLabel);
  wireCategory("GT", gtChecks, gtGears, gtPluses, gtSensorCountLabels, gtSensorCounts, gtCountLabel);

  // Sensor previews open in a window of their own, beside the main window. A plain top-level
  // window, not a dock widget registered with the main window, so moving, double-clicking or
  // resizing it can never dock it over Home (it used to snap back into the main window).
  previewDock = new QWidget(&window, Qt::Window);
  previewDock->setWindowTitle(QStringLiteral("Previews"));
  QWidget *previewDockContent = new QWidget();
  QVBoxLayout *previewDockLayout = new QVBoxLayout(previewDockContent);
  previewDockLayout->setContentsMargins(4, 4, 4, 4);
  previewDockLayout->setSpacing(6);

  QHBoxLayout *previewTopBar = new QHBoxLayout();
  previewTopBar->setContentsMargins(0, 0, 0, 0);
  previewTopBar->setSpacing(4);
  QToolButton *previewFileBtn = new QToolButton(previewDockContent);
  previewFileBtn->setText("Cfg");
  previewFileBtn->setPopupMode(QToolButton::InstantPopup);
  previewWindowFileMenu = new QMenu(previewFileBtn);
  previewFileBtn->setMenu(previewWindowFileMenu);
  previewTopBar->addWidget(previewFileBtn, 0, Qt::AlignLeft | Qt::AlignVCenter);
  previewTopBar->addStretch(1);
  previewDockLayout->addLayout(previewTopBar);

  // Bandwidth bar at the top of the sensor preview window: each preview's share of the link,
  // coloured at 70 % / 90 %, with a one-click Disable / Enable per sensor.
  auto *previewBandwidthBar = new studio::sensors::BandwidthBar(previewDockContent);
  // The bar's capacity is the link to the simulator: the interface's speed for a remote host, the
  // measured loopback throughput for localhost (a loopback has no link speed). A capacity set by
  // hand in the Cfg menu wins until it is cleared there.
  auto updatePreviewLinkCapacity = [&]() {
    QSettings s;
    if (s.contains("preview/bandwidth_capacity_mbps")) {
      previewBandwidthBar->setCapacityMbps(s.value("preview/bandwidth_capacity_mbps").toDouble());
      previewBandwidthBar->setLinkLabel(QStringLiteral("link (set by hand)"));
      return;
    }
    const QString host = targetHost->text().trimmed().isEmpty() ? QStringLiteral("localhost")
                                                                : targetHost->text().trimmed();
    const carla_studio_stats::LinkSample link = carla_studio_stats::sampleLink(host);
    if (link.valid && !link.loopback && link.speedMbps > 0) {
      previewBandwidthBar->setCapacityMbps(double(link.speedMbps));
      previewBandwidthBar->setLinkLabel(link.iface);
      return;
    }
    const double loop = link.valid && link.loopback ? carla_studio_stats::loopbackMbps() : -1.0;
    if (loop > 0) {
      previewBandwidthBar->setCapacityMbps(loop);
      previewBandwidthBar->setLinkLabel(QStringLiteral("loopback (measured)"));
      return;
    }
    previewBandwidthBar->setCapacityMbps(1000.0);
    previewBandwidthBar->setLinkLabel(QStringLiteral("link (speed unknown, 1 Gbps assumed)"));
  };
  updatePreviewLinkCapacity();
  QObject::connect(targetHost, &QLineEdit::editingFinished, &window, [&]() { updatePreviewLinkCapacity(); });
  previewBandwidthBar->setVisible(false);
  previewBandwidthBar->setRowsVisible(false);   // per-sensor shares sit on the tiles instead
  previewDockLayout->addWidget(previewBandwidthBar);
  std::function<void()> refreshBandwidthBar;
  QSet<QString> previewUserDisabled;
  // Opt-in: spawn preview cameras at the sensor preset's resolution and frame rate (heavy)
  // instead of the tile's own small size, so the bar shows the preset's real bandwidth.
  bool previewAtPresetResolution = QSettings().value("preview/at_preset_resolution", false).toBool();

  QWidget *previewGridHost = new QWidget();
  // Row 0:    ego/hero views — up to 4 side-by-side (Ego Driver/Chase/Cockpit/Bird Eye)
  // Rows 1-4: sensor tiles  — column-major, 4×4 = 16 max
  QGridLayout *previewGridLayout = new QGridLayout(previewGridHost);
  previewGridLayout->setContentsMargins(4, 4, 4, 4);
  previewGridLayout->setSpacing(4);
  static constexpr int kPreviewGridRows = 5;
  static constexpr int kPreviewGridCols = 4;
  static constexpr int kPreviewMaxTiles = kPreviewGridRows * kPreviewGridCols;
  for (int r = 0; r < kPreviewGridRows; ++r) {
    previewGridLayout->setRowStretch(r, 1);
  }
  for (int c = 0; c < kPreviewGridCols; ++c) {
    previewGridLayout->setColumnStretch(c, 1);
  }

  previewDockLayout->addWidget(previewGridHost);

  QHBoxLayout *previewDockButtons = new QHBoxLayout();
  QPushButton *reattachPreviewBtn = new QPushButton("Clear All");
  reattachPreviewBtn->setToolTip("Remove all preview tiles from this window.");
  previewDockButtons->addStretch();
  previewDockButtons->addWidget(reattachPreviewBtn);
  previewDockLayout->addLayout(previewDockButtons);
  auto *previewWindowLayout = new QVBoxLayout(previewDock);
  previewWindowLayout->setContentsMargins(0, 0, 0, 0);
  previewWindowLayout->addWidget(previewDockContent);
  previewDock->hide();
  // First shown just right of the main window, never on top of it.
  previewDock->move(window.geometry().right() + 30, window.geometry().top());   // clear of the pull tab

  {
    QDockWidget *vd = new QDockWidget("Camera Views", &window);
    vd->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
    vd->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetClosable);
    QWidget *vdContent = new QWidget();
    QVBoxLayout *vdLayout = new QVBoxLayout(vdContent);
    vdLayout->setContentsMargins(4, 4, 4, 4);
    vdLayout->setSpacing(6);
    QScrollArea *vdScroll = new QScrollArea(vdContent);
    vdScroll->setWidgetResizable(true);
    vdScroll->setFrameShape(QFrame::NoFrame);
    vdScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget *vdHost = new QWidget();
    viewGridLayout = new QVBoxLayout(vdHost);
    viewGridLayout->setContentsMargins(0, 0, 0, 0);
    viewGridLayout->setSpacing(6);
    viewGridLayout->addStretch(1);
    vdScroll->setWidget(vdHost);
    vdLayout->addWidget(vdScroll, 1);
    vd->setWidget(vdContent);
    window.addDockWidget(Qt::RightDockWidgetArea, vd);
    vd->hide();
    viewDock = vd;
  }

  QMap<QString, QGroupBox *> previewTiles;
  std::vector<QWidget *> detachedPreviewWindows;

  QMap<QString, QLabel *>        previewImageSinks;
  QMap<QString, QPlainTextEdit *> previewTextSinks;
  setPreviewsPaused = [&](bool paused) {
    g_previewsPaused.store(paused);
    for (auto it = previewImageSinks.begin(); it != previewImageSinks.end(); ++it) {
      QLabel *view = it.value();
      if (!view) continue;
      view->setPixmap(QPixmap());
      view->setText(paused ? QStringLiteral("Paused for Assembly") : QStringLiteral("Resuming\u2026"));
    }
    if (previewDock)
      previewDock->setWindowTitle(paused ? QStringLiteral("Previews (paused for Assembly)") : QStringLiteral("Previews"));
  };
  // Per-tile footer labels for live FPS counter and last-updated timestamp.
  QMap<QString, QLabel *> previewFpsLabels;
  QMap<QString, QLabel *> previewTsLabels;
  QMap<QString, QLabel *> previewBandwidthLabels;
  QMap<QString, QLabel *> previewOptimizationLabels;
  QMap<QString, qint64>   previewLastFrameMs;
  QMap<QString, double>   previewFpsEma;
  QMap<QString, double>   previewBandwidthMbps;
  QMap<QString, qint64>   previewBandwidthBytes;
  QMap<QString, qint64>   previewBandwidthWindowStartMs;
  QMap<QString, bool>     previewOptimizedLowBw;
  QMap<QString, QPoint>   previewTileGridPos;
  QStringList             previewTileOrder;
  bool                    previewAutoLayout = true;
  int previewEmptyTileSeq = 1;
  bool studioShuttingDown = false;

  struct SensorDescriptor {
    QString tabName;
    QString blueprintId;
    enum Kind { Camera, CameraDepth, CameraSemantic, CameraInstance, CameraOpticalFlow,
                LidarTopDown, RadarText, GnssText, ImuText,
                CollisionEvt, LaneInvasionEvt, ObstacleEvt, DvsText };
    Kind kind;
    int imgW = 800, imgH = 450;
    double fov = 90.0;
  };
  const QMap<QString, SensorDescriptor> kSensorCatalog = {
    {"RGB",            {"RGB",            "sensor.camera.rgb",                   SensorDescriptor::Camera}},
    {"Depth",          {"Depth",          "sensor.camera.depth",                 SensorDescriptor::CameraDepth}},
    {"Semantic Seg",   {"Semantic Seg",   "sensor.camera.semantic_segmentation", SensorDescriptor::CameraSemantic}},
    {"Instance Seg",   {"Instance Seg",   "sensor.camera.instance_segmentation", SensorDescriptor::CameraInstance}},
    {"DVS",            {"DVS",            "sensor.camera.dvs",                   SensorDescriptor::DvsText}},
    {"Optical Flow",   {"Optical Flow",   "sensor.camera.optical_flow",          SensorDescriptor::CameraOpticalFlow}},
    // Quality-oriented preview defaults for 1080p operator displays.
    // These keep tiles visibly sharp when the preview window is maximized.
    {"Fisheye",        {"Fisheye",        "sensor.camera.rgb_fisheye",           SensorDescriptor::Camera, 640, 640, 180.0}},
    {"Fisheye Front",  {"Fisheye Front",  "sensor.camera.rgb_fisheye",           SensorDescriptor::Camera, 640, 640, 180.0}},
    {"Fisheye Rear",   {"Fisheye Rear",   "sensor.camera.rgb_fisheye",           SensorDescriptor::Camera, 640, 640, 180.0}},
    {"Fisheye Left",   {"Fisheye Left",   "sensor.camera.rgb_fisheye",           SensorDescriptor::Camera, 640, 640, 180.0}},
    {"Fisheye Right",  {"Fisheye Right",  "sensor.camera.rgb_fisheye",           SensorDescriptor::Camera, 640, 640, 180.0}},
    // Ego/hero RGB cameras — always placed in row 0 (hero row) of the preview grid.
    {"Ego Driver",   {"Ego Driver",   "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Ego Chase",    {"Ego Chase",    "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Ego Cockpit",  {"Ego Cockpit",  "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Ego Bird Eye", {"Ego Bird Eye", "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    // Standard RGB cameras at 4 vehicle sides, 90° FoV.
    {"Camera Front", {"Camera Front", "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Camera Rear",  {"Camera Rear",  "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Camera Left",  {"Camera Left",  "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Camera Right", {"Camera Right", "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    {"Camera Cabin", {"Camera Cabin", "sensor.camera.rgb", SensorDescriptor::Camera, 960, 540, 90.0}},
    // Radar array — 4 sides of the vehicle.
    {"Radar Front", {"Radar Front", "sensor.other.radar", SensorDescriptor::RadarText}},
    {"Radar Rear",  {"Radar Rear",  "sensor.other.radar", SensorDescriptor::RadarText}},
    {"Radar Left",  {"Radar Left",  "sensor.other.radar", SensorDescriptor::RadarText}},
    {"Radar Right", {"Radar Right", "sensor.other.radar", SensorDescriptor::RadarText}},
    // Ultrasonic/sonar array — obstacle detector, 4 sides + generic entry.
    {"Sonar",       {"Sonar",       "sensor.other.obstacle", SensorDescriptor::ObstacleEvt}},
    {"Sonar Front", {"Sonar Front", "sensor.other.obstacle", SensorDescriptor::ObstacleEvt}},
    {"Sonar Rear",  {"Sonar Rear",  "sensor.other.obstacle", SensorDescriptor::ObstacleEvt}},
    {"Sonar Left",  {"Sonar Left",  "sensor.other.obstacle", SensorDescriptor::ObstacleEvt}},
    {"Sonar Right", {"Sonar Right", "sensor.other.obstacle", SensorDescriptor::ObstacleEvt}},
    // All 12 ultrasonic sensors of a park-assist ring in one tile, drawn around the car.
    {"Ultrasonic Ring", {"Ultrasonic Ring", "sensor.other.obstacle", SensorDescriptor::ObstacleEvt}},
    {"Front",          {"Front",          "sensor.other.radar",                  SensorDescriptor::RadarText}},
    {"Rear",           {"Rear",           "sensor.other.radar",                  SensorDescriptor::RadarText}},
    {"Long-Range",     {"Long-Range",     "sensor.other.radar",                  SensorDescriptor::RadarText}},
    {"Ray Cast",       {"Ray Cast",       "sensor.lidar.ray_cast",               SensorDescriptor::LidarTopDown}},
    {"Semantic",       {"Semantic",       "sensor.lidar.ray_cast_semantic",      SensorDescriptor::LidarTopDown}},
    {"Roof 360",       {"Roof 360",       "sensor.lidar.ray_cast",               SensorDescriptor::LidarTopDown}},
    // CARLA 1.0 sensors; servers without these blueprints skip them at spawn.
    {"RT Lens",        {"RT Lens",        "sensor.camera.rt_lens",               SensorDescriptor::Camera, 640, 640, 90.0}},
    {"HSS Lidar",      {"HSS Lidar",      "sensor.lidar.hss_lidar",              SensorDescriptor::LidarTopDown}},
    {"GNSS",           {"GNSS",           "sensor.other.gnss",                   SensorDescriptor::GnssText}},
    {"IMU",            {"IMU",            "sensor.other.imu",                    SensorDescriptor::ImuText}},
    {"Collision",      {"Collision",      "sensor.other.collision",              SensorDescriptor::CollisionEvt}},
    {"Lane Invasion",  {"Lane Invasion",  "sensor.other.lane_invasion",          SensorDescriptor::LaneInvasionEvt}},
    {"Obstacle",       {"Obstacle",       "sensor.other.obstacle",               SensorDescriptor::ObstacleEvt}},
  };

  auto sensor_is_text_kind = [&](const SensorDescriptor &d) {
    if (d.tabName == QLatin1String("Ultrasonic Ring")) return false;   // drawn as a picture
    return d.kind == SensorDescriptor::GnssText ||
           d.kind == SensorDescriptor::ImuText ||
           d.kind == SensorDescriptor::CollisionEvt ||
           d.kind == SensorDescriptor::LaneInvasionEvt ||
           d.kind == SensorDescriptor::ObstacleEvt ||
           d.kind == SensorDescriptor::DvsText;
  };

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  std::shared_ptr<cc::Client> previewClient;
  carla::SharedPtr<cc::Actor> previewParent;
  previewEgoNow = [&]() { return std::make_pair(previewClient, previewParent); };
  QMap<QString, carla::SharedPtr<cc::Sensor>> activePreviewSensors;
  std::vector<carla::SharedPtr<cc::Actor>> appliedSensorActors;
  QStringList pendingPreviewSensors;  // queued while waiting for connection
  // Synchronous-mode tick thread.  Uses a SEPARATE client connection so that
  // Tick() calls never share a socket with the spawn/listen RPC calls on
  // previewClient (libcarla is not thread-safe for concurrent calls on the
  // same client object).  Started once the preview connection is up; stopped
  // (and async mode restored) in stopAllPreviews.
  std::shared_ptr<cc::Client> previewTickClient;
  std::atomic<bool> previewTickRunning{false};
  std::thread previewTickThread;

  // Optional CLI capture of all previewed image streams:
  //   --capture-preview-images <output-dir>
  // Saves PNG (8-bit RGB) frames at up to 30 fps per stream.
  bool capturePreviewImagesEnabled = false;
  QString capturePreviewImagesDir;
  QMap<QString, qint64> previewCaptureLastMs;
  QMap<QString, int> previewCaptureSeq;
  {
    const QStringList startupArgs = QApplication::arguments();
    const qsizetype capIdx = startupArgs.indexOf("--capture-preview-images");
    if (capIdx >= 0) {
      if (capIdx + 1 < startupArgs.size()) {
        capturePreviewImagesDir = startupArgs.at(static_cast<int>(capIdx + 1)).trimmed();
        if (!capturePreviewImagesDir.isEmpty()) {
          QDir().mkpath(capturePreviewImagesDir);
          capturePreviewImagesEnabled = true;
          fprintf(stderr, "[preview-capture] enabled: %s\n",
                  capturePreviewImagesDir.toUtf8().constData());
        }
      } else {
        fprintf(stderr,
                "[cli] WARNING: --capture-preview-images requires an output directory\n");
      }
    }
  }
#endif

  refreshBandwidthBar = [&]() {
    QList<studio::sensors::BandwidthEntry> es;
    for (auto it = previewTiles.constBegin(); it != previewTiles.constEnd(); ++it) {
      studio::sensors::BandwidthEntry e;
      e.name = it.key();
      e.mbps = previewBandwidthMbps.value(e.name, 0.0);
#ifdef CARLA_STUDIO_WITH_LIBCARLA
      e.active = activePreviewSensors.contains(e.name) && !previewUserDisabled.contains(e.name);
#endif
      if (e.active || previewUserDisabled.contains(e.name)) es.append(e);
    }
    previewBandwidthBar->setEntries(es);
    // Each tile shows its own share of the link at the right of its title line; its Mbps is on the
    // image already, so the bar keeps no per-sensor rows.
    const double capacity = previewBandwidthBar->capacityMbps();
    for (auto it = previewTiles.constBegin(); it != previewTiles.constEnd(); ++it) {
      auto *tile = dynamic_cast<DraggablePreviewTile *>(it.value());
      if (!tile) continue;
      const double mbps = previewBandwidthMbps.value(it.key(), 0.0);
      const double pct = capacity > 0 ? 100.0 * mbps / capacity : 0.0;
      tile->setShareText(mbps > 0 ? QString("%1%").arg(pct, 0, 'f', pct < 1.0 ? 2 : 1) : QString());
    }
  };

  QObject::connect(previewBandwidthBar, &studio::sensors::BandwidthBar::toggleRequested, &window,
                   [&](const QString &name, bool enable) {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    if (enable) {
      previewUserDisabled.remove(name);
      if (startSensorPreview) startSensorPreview(name);
    } else {
      previewUserDisabled.insert(name);
      auto it = activePreviewSensors.find(name);
      if (it != activePreviewSensors.end()) {
        try { if (it.value()) { it.value()->Stop(); it.value()->Destroy(); } } catch (...) {}
        activePreviewSensors.erase(it);
      }
      pendingPreviewSensors.removeAll(name);
      for (auto extra = activePreviewSensors.begin(); extra != activePreviewSensors.end();) {   // a ring's other sensors
        if (extra.key().startsWith(name + QLatin1String(" #"))) {
          try { if (extra.value()) { extra.value()->Stop(); extra.value()->Destroy(); } } catch (...) {}
          extra = activePreviewSensors.erase(extra);
        } else { ++extra; }
      }
      previewBandwidthMbps[name] = 0.0;
      netPreviewMbpsByName.remove(name);
      previewBandwidthBytes.remove(name);
      previewBandwidthWindowStartMs.remove(name);
      if (QLabel *l = previewBandwidthLabels.value(name, nullptr)) l->setText("disabled");
    }
    refreshBandwidthBar();
#else
    Q_UNUSED(name);
    Q_UNUSED(enable);
#endif
  });

  auto stopAllPreviews = [&]() {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    // ── 1. Signal and join the tick thread ───────────────────────────────
    previewTickRunning.store(false);
    if (previewTickThread.joinable()) {
      previewTickThread.join();
    }
    // ── 2. Restore asynchronous world settings ───────────────────────────
    // world.ApplySettings() internally calls WaitForTick().  The tick thread
    // was just stopped, so we need to send ONE more Tick via the tick client
    // (from a temporary thread) so ApplySettings() can complete.
    if (previewClient) {
      try {
        auto settings = previewClient->GetWorld().GetSettings();
        settings.synchronous_mode = false;
        settings.fixed_delta_seconds.reset();
        // One-shot tick to unblock ApplySettings's internal WaitForTick.
        std::thread oneshotTick([tc = previewTickClient]() {
          if (tc) {
            try { tc->GetWorld().Tick(carla::time_duration::milliseconds(500)); } catch (...) {}
          }
        });
        try {
          previewClient->GetWorld().ApplySettings(settings, carla::time_duration::seconds(3));
        } catch (...) {}
        if (oneshotTick.joinable()) oneshotTick.join();
      } catch (...) {}
    }
    previewTickClient.reset();
    // ── 3. Stop (and optionally destroy) all preview sensors ─────────────
    for (auto it = activePreviewSensors.begin(); it != activePreviewSensors.end(); ++it) {
      try {
        if (it.value()) {
          it.value()->Stop();
          // During app shutdown, avoid remote destroy RPC churn/races.
          if (!studioShuttingDown) {
            it.value()->Destroy();
          }
        }
      } catch (...) {
      }
    }
    activePreviewSensors.clear();
    pendingPreviewSensors.clear();
    previewParent = nullptr;
    previewClient.reset();
#else
    (void)0;
#endif
  };

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  auto updatePreviewBandwidth = [&](const QString &name, qint64 payloadBytes) {
    if (studioShuttingDown || payloadBytes <= 0) return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    qint64 &winStart = previewBandwidthWindowStartMs[name];
    qint64 &accBytes = previewBandwidthBytes[name];
    if (winStart <= 0) {
      winStart = now;
      accBytes = 0;
    }
    accBytes += payloadBytes;
    const qint64 elapsed = now - winStart;
    if (elapsed >= 1000) {
      const double mbps = (double(accBytes) * 8.0) / (double(elapsed) * 1000.0);
      previewBandwidthMbps[name] = mbps;
      netPreviewMbpsByName[name] = mbps;
      if (QLabel *bwLbl = previewBandwidthLabels.value(name, nullptr))
        bwLbl->setText(QString("%1 Mbps").arg(mbps, 0, 'f', 2));
      if (refreshBandwidthBar) refreshBandwidthBar();
      winStart = now;
      accBytes = 0;
    }
  };

  auto appendPreviewText = [&](const QString &name, const QString &line, bool replace) {
    if (studioShuttingDown) return;
    // Must only access previewTextSinks / fps / ts labels on the Qt main thread.
    QMetaObject::invokeMethod(qApp,
        [name, line, replace, &studioShuttingDown, &previewTextSinks, &previewFpsLabels,
         &previewTsLabels, &previewLastFrameMs, &previewFpsEma]() {
      if (studioShuttingDown) return;
      QPlainTextEdit *sink = previewTextSinks.value(name, nullptr);
      if (!sink) return;
      if (replace) sink->setPlainText(line);
      else {
        sink->appendPlainText(line);
        if (sink->document()->blockCount() > 400) {
          QTextCursor c(sink->document());
          c.movePosition(QTextCursor::Start);
          c.select(QTextCursor::BlockUnderCursor);
          c.removeSelectedText();
          c.deleteChar();
        }
      }
      // ── footer: update-rate + timestamp ─────────────────────────────────
      const qint64 now = QDateTime::currentMSecsSinceEpoch();
      if (QLabel *fpsLbl = previewFpsLabels.value(name, nullptr)) {
        qint64 &last = previewLastFrameMs[name];
        if (last > 0 && now > last) {
          const double instFps = 1000.0 / double(now - last);
          double &ema = previewFpsEma[name];
          ema = (ema <= 0.0) ? instFps : (0.80 * ema + 0.20 * instFps);
          const double shown = std::min(30.0, ema);
          fpsLbl->setText(QString("%1 fps").arg(shown, 0, 'f', 1));
        }
        last = now;
      }
      if (QLabel *tsLbl = previewTsLabels.value(name, nullptr))
        tsLbl->setText(QStringLiteral("Updated: ") +
          QDateTime::fromMSecsSinceEpoch(now)
            .toString(QStringLiteral("HH:mm:ss.zzz")));
    }, Qt::QueuedConnection);
  };

  auto postImageToSink = [&](const QString &name, QImage frame, qint64 payloadBytes = 0) {
    if (studioShuttingDown) return;
    // Must only access previewImageSinks / fps / ts labels on the Qt main thread.
    QMetaObject::invokeMethod(qApp,
        [name, frame, payloadBytes, &studioShuttingDown, &previewImageSinks, &previewFpsLabels,
         &previewTsLabels, &previewLastFrameMs, &previewFpsEma,
         &capturePreviewImagesEnabled, &capturePreviewImagesDir,
         &previewCaptureLastMs, &previewCaptureSeq, &updatePreviewBandwidth]() {
      if (studioShuttingDown || g_previewsPaused.load()) return;   // frames already in flight when paused
      QLabel *sink = previewImageSinks.value(name, nullptr);
      if (!sink) return;
      sink->setPixmap(QPixmap::fromImage(frame).scaled(
        sink->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
      // ── footer: fps + timestamp ──────────────────────────────────────────
      const qint64 now = QDateTime::currentMSecsSinceEpoch();
      if (QLabel *fpsLbl = previewFpsLabels.value(name, nullptr)) {
        qint64 &last = previewLastFrameMs[name];
        if (last > 0 && now > last) {
          const double instFps = 1000.0 / double(now - last);
          double &ema = previewFpsEma[name];
          ema = (ema <= 0.0) ? instFps : (0.80 * ema + 0.20 * instFps);
          const double shown = std::min(30.0, ema);
          fpsLbl->setText(QString("%1 fps").arg(shown, 0, 'f', 1));
        }
        last = now;
      }
      updatePreviewBandwidth(name, payloadBytes);
      if (QLabel *tsLbl = previewTsLabels.value(name, nullptr))
        tsLbl->setText(QStringLiteral("Updated: ") +
          QDateTime::fromMSecsSinceEpoch(now)
            .toString(QStringLiteral("HH:mm:ss.zzz")));

      if (capturePreviewImagesEnabled) {
        // 30 fps cap per stream.
        qint64 &lastCap = previewCaptureLastMs[name];
        if (lastCap <= 0 || (now - lastCap) >= 33) {
          lastCap = now;
          QString slug = name.toLower();
          slug.replace(QRegularExpression("[^a-z0-9_]+"), "_");
          const QString sensorDir = QDir(capturePreviewImagesDir).filePath(slug);
          QDir().mkpath(sensorDir);
          const int seq = previewCaptureSeq[name]++;
          const QString outPath = QDir(sensorDir).filePath(
            QString("%1_%2.png")
              .arg(QDateTime::fromMSecsSinceEpoch(now).toString("yyyyMMdd_HHmmss_zzz"))
              .arg(seq, 6, 10, QChar('0')));
          const QImage toSave = (frame.format() == QImage::Format_RGB888)
            ? frame
            : frame.convertToFormat(QImage::Format_RGB888);
          toSave.save(outPath, "PNG");
        }
      }
    }, Qt::QueuedConnection);
  };

  std::function<void(int)> tryConnectForPreviews;
  tryConnectForPreviews = [&](int attemptsLeft) {
    if (previewClient) return;

    const QString host = targetHost->text().trimmed().isEmpty()
                           ? QStringLiteral("localhost")
                           : targetHost->text().trimmed();
    const int port = portSpin->value();

    try {
      auto client = std::make_shared<cc::Client>(host.toStdString(),
                                                  static_cast<uint16_t>(port));
      client->SetTimeout(std::chrono::seconds(3));
      auto world = client->GetWorld();
      auto actors = world.GetActors();
      auto vehicles = actors->Filter("vehicle.*");

      auto normalizePreferredVehicleBlueprint = [](QString id) {
        id = id.trimmed();
        if (id.isEmpty()) {
          return QStringLiteral("vehicle.lincoln.mkz_2017");
        }
        return id;
      };
      auto mkzBlueprintCandidates = [&](const QString &requested) {
        QStringList cands;
        const QString req = normalizePreferredVehicleBlueprint(requested);
        cands << req;
        if (req == QLatin1String("vehicle.lincoln.mkz_2017")) {
          cands << QStringLiteral("vehicle.lincoln.mkz")
                << QStringLiteral("vehicle.lincoln.mkz_2020");
        } else if (req == QLatin1String("vehicle.lincoln.mkz")) {
          cands << QStringLiteral("vehicle.lincoln.mkz_2017")
                << QStringLiteral("vehicle.lincoln.mkz_2020");
        } else if (req == QLatin1String("vehicle.lincoln.mkz_2020")) {
          cands << QStringLiteral("vehicle.lincoln.mkz_2017")
                << QStringLiteral("vehicle.lincoln.mkz");
        }
        cands.removeDuplicates();
        return cands;
      };
      const QString configuredBlueprint = normalizePreferredVehicleBlueprint(
        QSettings().value("vehicle/blueprint", "vehicle.lincoln.mkz_2017").toString());
      QString preferredBlueprint = configuredBlueprint;
      try {
        auto lib = world.GetBlueprintLibrary();
        if (lib) {
          for (const QString &cand : mkzBlueprintCandidates(configuredBlueprint)) {
            if (lib->Find(cand.toStdString())) {
              preferredBlueprint = cand;
              break;
            }
          }
        }
      } catch (...) {
      }
      if (preferredBlueprint != configuredBlueprint) {
        fprintf(stderr,
                "[preview] preferred blueprint %s unavailable, using %s\n",
                configuredBlueprint.toUtf8().constData(),
                preferredBlueprint.toUtf8().constData());
      }

      auto trySpawnPreferredHero = [&]() -> carla::SharedPtr<cc::Actor> {
        try {
          auto blueprints = world.GetBlueprintLibrary();
          if (!blueprints) return nullptr;
          const auto *bpPtr = blueprints->Find(preferredBlueprint.toStdString());
          if (!bpPtr) return nullptr;
          auto bpCopy = *bpPtr;
          if (bpCopy.ContainsAttribute("role_name")) bpCopy.SetAttribute("role_name", "hero");
          auto map = world.GetMap();
          if (!map) return nullptr;
          const auto spawns = map->GetRecommendedSpawnPoints();
          for (size_t si = 0; si < std::min(spawns.size(), size_t(30)); ++si) {
            try {
              const float zLift[] = {0.0f, 0.5f, 1.5f, 3.0f};
              for (float dz : zLift) {
                auto tr = spawns[si];
                tr.location.z += dz;
                auto spawned = world.TrySpawnActor(bpCopy, tr);
                if (spawned) {
                  fprintf(stderr, "[preview] spawned preferred hero %s id=%u\n",
                          preferredBlueprint.toUtf8().constData(),
                          unsigned(spawned->GetId()));
                  return spawned;
                }
              }
            } catch (...) {
            }
          }
        } catch (...) {
        }
        return nullptr;
      };

      auto isPreferredVehicle = [&](const carla::SharedPtr<cc::Actor> &a) -> bool {
        if (!a || preferredBlueprint.isEmpty()) return false;
        try {
          return QString::fromStdString(a->GetTypeId()) == preferredBlueprint;
        } catch (...) {
          return false;
        }
      };

      auto isHeroVehicle = [&](const carla::SharedPtr<cc::Actor> &a) -> bool {
        if (!a) return false;
        try {
          for (const auto &attr : a->GetAttributes()) {
            if (attr.GetId() == "role_name" && attr.GetValue() == "hero") {
              return true;
            }
          }
          return false;
        } catch (...) {
          return false;
        }
      };

      carla::SharedPtr<cc::Actor> preferredVehicle;
      carla::SharedPtr<cc::Actor> heroVehicle;

      if (!vehicles || vehicles->empty()) {
        // Try to spawn a temporary vehicle so sensors have a proper rigid body.
        if (auto spawnedPreferred = trySpawnPreferredHero()) {
          previewClient = client;
          previewParent = spawnedPreferred;
          goto connected;
        }
        try {
          auto blueprints = world.GetBlueprintLibrary();
          // Prefer the user's selected blueprint; then try other vehicle blueprints.
          std::vector<carla::client::ActorBlueprint> bp_candidates;
          if (blueprints) {
            auto vehBps = blueprints->Filter("vehicle.*");
            if (vehBps && !vehBps->empty()) {
              // 1) Preferred blueprint first.
              for (const auto &bp : *vehBps) {
                if (QString::fromStdString(bp.GetId()) == preferredBlueprint) {
                  bp_candidates.push_back(bp);
                  break;
                }
              }
              // 2) Then all other blueprints.
              for (const auto &bp : *vehBps) {
                const QString id = QString::fromStdString(bp.GetId());
                if (id == preferredBlueprint) continue;
                bp_candidates.push_back(bp);
              }
            }
          }
          if (!bp_candidates.empty()) {
            for (const auto &bpTemplate : bp_candidates) {
              auto bpCopy = bpTemplate;
            if (bpCopy.ContainsAttribute("role_name")) bpCopy.SetAttribute("role_name", "hero");
            auto map = world.GetMap();
            if (map) {
              const auto spawns = map->GetRecommendedSpawnPoints();
              // Try recommended spawn points first.
              for (size_t si = 0; si < std::min(spawns.size(), size_t(30)); ++si) {
                try {
                  // Try a few lifted variants per spawn point to reduce ground collision failures.
                  const float zLift[] = {0.0f, 0.5f, 1.5f, 3.0f};
                  for (float dz : zLift) {
                    auto tr = spawns[si];
                    tr.location.z += dz;
                    auto spawned = world.TrySpawnActor(bpCopy, tr);
                    if (spawned) {
                      previewClient = client;
                      previewParent = spawned;
                      goto connected;
                    }
                  }
                } catch (const std::exception &ex) {
                  fprintf(stderr, "[preview] spawn[%zu]: %s\n", si, ex.what());
                  // Keep trying other recommended spawn points before fallback.
                  continue;
                }
              }
            }
            }
          }
        } catch (...) {}

        // Spawn failed — retry until a vehicle appears (user may spawn one via scenario).
        const bool keepRetrying = (attemptsLeft < 0) || (attemptsLeft > 0);
        if (keepRetrying) {
          for (auto it = previewImageSinks.begin(); it != previewImageSinks.end(); ++it) {
            if (it.value())
              QMetaObject::invokeMethod(it.value(), [label = it.value(), n = it.key()]() {
                if (label) label->setText(QString("%1\nWaiting for vehicle in world…").arg(n));
              }, Qt::QueuedConnection);
          }
          const int nextAttempts = (attemptsLeft < 0) ? -1 : (attemptsLeft - 1);
          QTimer::singleShot(2000, &window, [=]() { tryConnectForPreviews(nextAttempts); });
        }
        return;
      }
      previewClient = client;
      // Priority for preview parent to match Unreal operator view:
      // existing hero > spawn preferred hero if missing > preferred vehicle > first vehicle.
      for (auto a : *vehicles) {
        if (!preferredVehicle && isPreferredVehicle(a)) preferredVehicle = a;
        if (!heroVehicle && isHeroVehicle(a)) heroVehicle = a;
        if (preferredVehicle && heroVehicle) break;
      }
      if (heroVehicle) {
        previewParent = heroVehicle;
      } else if (auto spawnedPreferred = trySpawnPreferredHero()) {
        previewParent = spawnedPreferred;
      } else if (preferredVehicle) {
        previewParent = preferredVehicle;
      } else {
        previewParent = vehicles->at(0u);
      }

      connected:
      // Previews only watch: the vehicle carrying the preview cameras is never driven from here.

      // Clean up any sensors that are attached to previewParent but were NOT
      // spawned in this session (orphaned from previous carla-studio runs that
      // exited before they could call Destroy).  Without this, sensors accumulate
      // across restarts and eventually overwhelm the CARLA server.
      try {
        auto cleanActors = world.GetActors();
        if (cleanActors) {
          const auto parentId = previewParent->GetId();
          for (const auto &actor : *cleanActors) {
            if (!actor) continue;
            if (actor->GetTypeId().substr(0, 7) != "sensor.") continue;
            try {
              auto par = actor->GetParent();
              if (par && par->GetId() == parentId) {
                actor->Destroy();
                fprintf(stderr, "[preview] removed orphaned sensor %u (%s)\n",
                        unsigned(actor->GetId()),
                        actor->GetTypeId().c_str());
              }
            } catch (...) {}
          }
        }
      } catch (...) {}

      // Flush any sensors that were queued before the connection came up.
      // Stagger each spawn by 350 ms: CARLA 0.10.0 needs a game tick between
      // SpawnActor calls; a synchronous burst causes all but the first to fail.
      //
      // Enable synchronous mode BEFORE the flush so the sim advances at
      // fixed_delta=0.05 s (20 Hz) while sensors are being spawned.
      // Mathematical guarantee: with sensor_tick=1.15 s (23 frames) and
      // spawn stagger 350 ms ≈ 7 frames, gcd(7,23)=1 and 23>20 sensors
      // → no two camera sensors ever fire in the same sim frame, eliminating
      // the concurrent RHICopyTexture that triggers VulkanTexture.cpp:2515.
      //
      // The tick thread uses a SEPARATE cc::Client connection (previewTickClient)
      // so that world.Tick() calls never share a socket with the spawn/listen
      // RPC calls made on previewClient from the Qt main thread.
      // libcarla's RPC client is NOT thread-safe; concurrent calls on the same
      // client object corrupt the msgpack stream and throw std::exception.
      if (!previewTickRunning.load()) {
        try {
          const QString tcHost = targetHost->text().trimmed().isEmpty()
                                   ? QStringLiteral("localhost")
                                   : targetHost->text().trimmed();
          const int tcPort = portSpin->value();
          previewTickClient = std::make_shared<cc::Client>(
              tcHost.toStdString(), static_cast<uint16_t>(tcPort));
          previewTickClient->SetTimeout(std::chrono::seconds(3));

          // Enable synchronous mode via the spawn client; the tick client
          // then provides the ticks that allow ApplySettings to complete.
          auto syncWorld = client->GetWorld();
          auto syncSettings = syncWorld.GetSettings();
          syncSettings.synchronous_mode = true;
          syncSettings.fixed_delta_seconds = 0.05;  // 20 Hz

          previewTickRunning.store(true);
          previewTickThread = std::thread([&previewTickRunning,
                                           tc = previewTickClient]() {
            while (previewTickRunning.load()) {
              try {
                tc->GetWorld().Tick(carla::time_duration::seconds(1));
              } catch (...) {
                break;  // connection lost / CARLA restarted
              }
            }
          });

          // Now that the tick thread is running it can satisfy ApplySettings's
          // internal WaitForTick calls — safe because tick client ≠ spawn client.
          syncWorld.ApplySettings(syncSettings, carla::time_duration::seconds(5));
          fprintf(stderr, "[preview] sync mode enabled (fixed_delta=0.05 s, "
                          "tick client on separate socket)\n");
        } catch (const std::exception &e) {
          fprintf(stderr, "[preview] sync mode failed (%s); cameras may crash\n", e.what());
          // Clean up if init partially succeeded
          previewTickRunning.store(false);
          if (previewTickThread.joinable()) previewTickThread.detach();
          previewTickClient.reset();
        }
      }

      const QStringList pending = pendingPreviewSensors;
      pendingPreviewSensors.clear();
      for (int pi = 0; pi < pending.size(); ++pi) {
        const QString pendingName = pending[pi];
        QTimer::singleShot(pi * 350, &window, [&, pendingName]() {
          if (!startSensorPreview) return;
          if (activePreviewSensors.contains(pendingName)) return;
          try {
            startSensorPreview(pendingName);
          } catch (...) {
            fprintf(stderr, "[preview] flush: startSensorPreview(%s) threw, skipping\n",
                    pendingName.toUtf8().constData());
          }
        });
      }

      // Previews never drive a vehicle. One spawned just to carry the preview cameras stands
      // still with the brake and hand brake on; the in-app driver controls its own ego.
      if (previewParent && (!in_app_drive_vehicle || in_app_drive_vehicle->GetId() != previewParent->GetId())) {
        if (auto parked = std::dynamic_pointer_cast<cc::Vehicle>(previewParent)) {
          carla::rpc::VehicleControl hold;
          hold.brake = 1.0f;
          hold.hand_brake = true;
          try { parked->ApplyControl(hold); } catch (...) {}
        }
      }

      return;
    } catch (const std::exception &) {
      const bool keepRetrying = (attemptsLeft < 0) || (attemptsLeft > 0);
      if (keepRetrying) {
        for (auto it = previewImageSinks.begin(); it != previewImageSinks.end(); ++it) {
          if (it.value())
            QMetaObject::invokeMethod(it.value(),
              [label = it.value(), n = it.key(), a = attemptsLeft]() {
                if (label)
                  label->setText(a < 0
                    ? QString("%1\nConnecting to CARLA…").arg(n)
                    : QString("%1\nConnecting to CARLA… (%2 tries left)").arg(n).arg(a));
              }, Qt::QueuedConnection);
        }
        const int nextAttempts = (attemptsLeft < 0) ? -1 : (attemptsLeft - 1);
        QTimer::singleShot(1500, &window, [=]() { tryConnectForPreviews(nextAttempts); });
      } else {
        for (auto it = previewImageSinks.begin(); it != previewImageSinks.end(); ++it) {
          if (it.value())
            QMetaObject::invokeMethod(it.value(),
              [label = it.value(), n = it.key()]() {
                if (label)
                  label->setText(QString("%1\nCARLA unreachable - is the sim up and port set correctly?").arg(n));
              }, Qt::QueuedConnection);
        }
      }
    }
  };
#endif

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  auto spawnAndListen = [&](const SensorDescriptor &desc) {
    if (!previewClient || !previewParent) return;
    if (activePreviewSensors.contains(desc.tabName)) return;


    try {
      auto world = previewClient->GetWorld();
      auto blueprints = world.GetBlueprintLibrary();
      QString resolvedBlueprintId = desc.blueprintId;
      const auto *bp = blueprints ? blueprints->Find(resolvedBlueprintId.toStdString()) : nullptr;
      bool fisheyeFallbackToRgb = false;
      const bool softwareFisheye = (desc.blueprintId == "sensor.camera.rgb_fisheye");
      if (softwareFisheye) {
        // Source perspective camera; distortion is applied in software via
        // Kannala-Brandt model in the preview callback.
        resolvedBlueprintId = QStringLiteral("sensor.camera.rgb");
        bp = blueprints ? blueprints->Find(resolvedBlueprintId.toStdString()) : nullptr;
        fisheyeFallbackToRgb = (bp != nullptr);
      } else if (!bp && desc.blueprintId == "sensor.camera.rgb_fisheye") {
        resolvedBlueprintId = QStringLiteral("sensor.camera.rgb");
        bp = blueprints ? blueprints->Find(resolvedBlueprintId.toStdString()) : nullptr;
        fisheyeFallbackToRgb = (bp != nullptr);
      }
      if (!bp) {
        if (QLabel *sink = previewImageSinks.value(desc.tabName, nullptr))
          sink->setText(QString("%1\nBlueprint %2 not available").arg(desc.tabName, desc.blueprintId));
        if (QPlainTextEdit *sink = previewTextSinks.value(desc.tabName, nullptr))
          sink->setPlainText(QString("Blueprint %1 not available").arg(desc.blueprintId));
        return;
      }
      auto bpCopy = *bp;
      if (desc.tabName == QLatin1String("Ultrasonic Ring")) {
        QSettings ringStore;   // the Sonar settings from Assembly's Sensor Characteristics
        const double ringRangeM = ringStore.value("sensorAttrs/Sonar/distance", kUltrasonicRangeM).toDouble();
        // Twelve obstacle sensors around the bumpers, one picture: the car from above with each
        // sensor's cone filled to the distance it reports (red under 0.6 m, orange under 1.5 m,
        // yellow under 3 m, green beyond). A sensor that has reported nothing for 0.3 s is clear.
        struct Ring {
          std::mutex m;
          std::array<double, 12> dist;
          std::array<qint64, 12> at{};
        };
        auto ring = std::make_shared<Ring>();
        ring->dist.fill(-1.0);
        int spawnedCount = 0;
        for (int k = 0; k < 12; ++k) {
          auto b = *bp;
          if (b.ContainsAttribute("distance")) b.SetAttribute("distance", QString::number(ringRangeM).toStdString());
          if (b.ContainsAttribute("hit_radius"))
            b.SetAttribute("hit_radius", QString::number(ringStore.value("sensorAttrs/Sonar/hit_radius", 0.25).toDouble()).toStdString());
          if (b.ContainsAttribute("only_dynamics"))
            b.SetAttribute("only_dynamics", ringStore.value("sensorAttrs/Sonar/only_dynamics", 0).toInt() ? "true" : "false");
          if (b.ContainsAttribute("sensor_tick")) b.SetAttribute("sensor_tick", "0.1");
          const UltrasonicSpot &u = kUltrasonic12[k];
          const cg::Transform at{cg::Location{float(u.x), float(u.y), 0.5f}, cg::Rotation{0.0f, float(u.yaw), 0.0f}};
          auto s = std::static_pointer_cast<cc::Sensor>(world.SpawnActor(b, at, previewParent.get()));
          if (!s) continue;
          activePreviewSensors.insert(k == 0 ? desc.tabName : QString("%1 #%2").arg(desc.tabName).arg(k + 1), s);
          ++spawnedCount;
          s->Listen([ring, k](carla::SharedPtr<carla::sensor::SensorData> data) {
            try {
              auto e = std::static_pointer_cast<csd::ObstacleDetectionEvent>(data);
              if (!e) return;
              std::lock_guard<std::mutex> lock(ring->m);
              ring->dist[size_t(k)] = e->GetDistance();
              ring->at[size_t(k)] = QDateTime::currentMSecsSinceEpoch();
            } catch (...) {}
          });
        }
        fprintf(stderr, "[preview] spawned Ultrasonic Ring (%d of 12 sensors)\n", spawnedCount);
        QLabel *sink = previewImageSinks.value(desc.tabName, nullptr);
        if (!sink) return;
        for (QTimer *old : sink->findChildren<QTimer *>(QStringLiteral("ultrasonicRingDraw"), Qt::FindDirectChildrenOnly))
          old->deleteLater();   // a restarted ring replaces the previous one's drawing
        auto *drawTimer = new QTimer(sink);
        drawTimer->setObjectName(QStringLiteral("ultrasonicRingDraw"));
        drawTimer->setInterval(100);
        const QString tab = desc.tabName;
        QObject::connect(drawTimer, &QTimer::timeout, sink, [ring, tab, ringRangeM, &postImageToSink]() {
          if (g_previewsPaused.load()) return;
          std::array<double, 12> d;
          {
            std::lock_guard<std::mutex> lock(ring->m);
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            for (size_t k = 0; k < 12; ++k) d[k] = (ring->at[k] > 0 && now - ring->at[k] < 300) ? ring->dist[k] : -1.0;
          }
          const int W = 360, H = 300;
          const double s = 22.0;   // pixels per metre
          QImage img(W, H, QImage::Format_RGB888);
          img.fill(QColor(14, 16, 22));
          QPainter p(&img);
          p.setRenderHint(QPainter::Antialiasing);
          const QPointF c(W / 2.0, H / 2.0);
          auto toScreen = [&](double x, double y) { return QPointF(c.x() + y * s, c.y() - x * s); };
          double nearest = std::numeric_limits<double>::infinity();
          for (int k = 0; k < 12; ++k) {
            const UltrasonicSpot &u = kUltrasonic12[k];
            const QPointF o = toScreen(u.x, u.y);
            const double qtAngle = 90.0 - u.yaw;
            const double full = ringRangeM * s;
            p.setPen(QPen(QColor(60, 70, 80), 1));
            p.setBrush(Qt::NoBrush);
            p.drawPie(QRectF(o.x() - full, o.y() - full, 2 * full, 2 * full), int((qtAngle - 20) * 16), 40 * 16);
            if (d[size_t(k)] >= 0) {
              const double m = d[size_t(k)];
              nearest = std::min(nearest, m);
              const QColor col = m < 0.6 ? QColor(240, 70, 60) : m < 1.5 ? QColor(250, 150, 40)
                               : m < 3.0 ? QColor(240, 220, 60) : QColor(90, 210, 100);
              const double r = std::max(4.0, m * s);
              p.setPen(Qt::NoPen);
              p.setBrush(QColor(col.red(), col.green(), col.blue(), 170));
              p.drawPie(QRectF(o.x() - r, o.y() - r, 2 * r, 2 * r), int((qtAngle - 20) * 16), 40 * 16);
            }
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(200, 200, 210));
            p.drawEllipse(o, 2.2, 2.2);
          }
          // The car: 4.9 m by 1.85 m, windscreen marked so the front reads at a glance.
          p.setPen(QPen(QColor(200, 200, 210), 1.2));
          p.setBrush(QColor(45, 50, 60));
          p.drawRoundedRect(QRectF(toScreen(2.45, -0.92), toScreen(-2.45, 0.92)), 8, 8);
          p.setBrush(QColor(80, 110, 140));
          p.drawRect(QRectF(toScreen(1.1, -0.75), toScreen(0.6, 0.75)));
          p.setPen(QColor(220, 220, 220));
          QFont small = p.font(); small.setPointSizeF(8.5); p.setFont(small);
          p.drawText(QPointF(8, 16), std::isfinite(nearest) ? QString("nearest %1 m").arg(nearest, 0, 'f', 2)
                                                            : QString("all clear (%1 m)").arg(ringRangeM, 0, 'f', 1));
          p.end();
          postImageToSink(tab, img, 12 * qint64(sizeof(float)));
        });
        drawTimer->start();
        return;
      }

      static constexpr double kPreviewDefaultFps = 10.0;
      static constexpr double kPreviewMaxFps = 30.0;
      static constexpr double kPreviewDefaultTickSec = 1.0 / kPreviewDefaultFps; // 0.100000
      static constexpr double kPreviewMinTickSec = 1.0 / kPreviewMaxFps;         // ~0.033333

      auto trySet = [&](const char *k, const QString &v) {
        if (!bpCopy.ContainsAttribute(k)) return;
        if (QString::fromLatin1(k) == QStringLiteral("sensor_tick")) {
          bool ok = false;
          const double requestedTick = v.toDouble(&ok);
          // Hard rule: preview sensors must never exceed 30 fps.
          // If parsing fails/non-positive, fall back to 10 fps default.
          const double safeTick = (!ok || requestedTick <= 0.0)
            ? kPreviewDefaultTickSec
            : std::max(requestedTick, kPreviewMinTickSec);
          bpCopy.SetAttribute(k, QString::number(safeTick, 'f', 6).toStdString());
          return;
        }
        bpCopy.SetAttribute(k, v.toStdString());
      };
      // Stagger each sensor's tick phase by 0.06 s (slightly > one UE5 sim step
      // at 20 Hz = 0.05 s) so that no two camera sensors ever render on the
      // same game frame.  Simultaneous camera captures trigger a Vulkan layout
      // assert in UE5 5.5 (VulkanTexture.cpp:2515) which crashes CARLA after
      // the 9th sensor.  Unique tick values prevent the collision entirely.
      const int spawnSeq = activePreviewSensors.size(); // 0-based index (kept for future use)
      (void)spawnSeq;
      switch (desc.kind) {
        case SensorDescriptor::Camera:
        case SensorDescriptor::CameraDepth:
        case SensorDescriptor::CameraSemantic:
        case SensorDescriptor::CameraInstance:
        case SensorDescriptor::CameraOpticalFlow:
        case SensorDescriptor::DvsText:
          trySet("image_size_x", QString::number(desc.imgW));
          trySet("image_size_y", QString::number(desc.imgH));
          previewOptimizedLowBw[desc.tabName] = false;
          if (QLabel *status = previewOptimizationLabels.value(desc.tabName, nullptr)) {
            status->setVisible(false);
          }
          trySet("fov",          QString::number(desc.fov));
          // Keep camera previews at 10 fps by default.
          trySet("sensor_tick", QString::number(kPreviewDefaultTickSec, 'f', 6));
          if (cameraOpticsByName.contains(desc.tabName)) {
            const auto opt = cameraOpticsByName.value(desc.tabName);
            // Normally the tile keeps its own size and tick; the opt-in mode uses the preset's.
            applyCameraOptics(bpCopy, opt, previewAtPresetResolution && !opt.sensorPresetId.isEmpty());
          }
          break;
        case SensorDescriptor::LidarTopDown:
          trySet("range",             "50.0");
          trySet("channels",          "32");
          trySet("points_per_second", "100000");
          trySet("rotation_frequency","10");
          trySet("sensor_tick",       "0.50");
          break;
        case SensorDescriptor::RadarText:
          trySet("horizontal_fov", desc.tabName == QLatin1String("Long-Range") ? "18" : "35");
          trySet("vertical_fov",   "20");
          trySet("range",          desc.tabName == QLatin1String("Long-Range") ? "150.0" : "80.0");
          trySet("sensor_tick",    "0.20");
          break;
        case SensorDescriptor::GnssText:
        case SensorDescriptor::ImuText:
          trySet("sensor_tick", "0.25");
          break;
        case SensorDescriptor::CollisionEvt:
        case SensorDescriptor::LaneInvasionEvt:
        case SensorDescriptor::ObstacleEvt:
          previewOptimizedLowBw[desc.tabName] = false;
          if (QLabel *status = previewOptimizationLabels.value(desc.tabName, nullptr)) {
            status->setVisible(false);
          }
          break;
      }

      const bool isFisheye = resolvedBlueprintId == "sensor.camera.rgb_fisheye";
      if (isFisheye) {
        // Use equidistant fisheye projection so the image shows the
        // characteristic circular barrel-distortion of a real fisheye lens.
        // Without this, camera_model defaults to "perspective" which cannot
        // represent a 180° FOV and produces a broken/black image.
        trySet("camera_model", "equidistant");
        // Show the inscribed fisheye circle with a small soft edge fade.
        // The four square corners outside the 180° cone are masked black.
        trySet("fov_mask",      "true");
        trySet("fov_fade_size", "0.03");
        // Disable all motion blur and cinematic post effects so fisheye
        // preview tiles show a clean, recognisable scene image.
        // CARLA Bool attributes use lowercase "true"/"false" strings.
        trySet("enable_postprocess_effects", "true");  // keep enabled so blur attrs are honoured
        trySet("motion_blur_intensity",             "0.0");
        trySet("motion_blur_max_distortion",         "0.0");
        trySet("motion_blur_min_object_screen_size", "0.0");
        trySet("lens_flare_intensity",               "0.0");
        trySet("bloom_intensity",                    "0.0");
        // Apply the same 10 fps tick as regular cameras.
        trySet("sensor_tick", QString::number(kPreviewDefaultTickSec, 'f', 6));
        trySet("shutter_speed", "1000.0"); // very fast shutter = no exposure blur
      } else if (fisheyeFallbackToRgb || softwareFisheye) {
        // Software Kannala-Brandt fisheye uses regular RGB source frames.
        trySet("fov", "120");
        trySet("sensor_tick", QString::number(kPreviewDefaultTickSec, 'f', 6));
        if (QPlainTextEdit *sink = previewTextSinks.value(desc.tabName, nullptr)) {
          sink->setPlainText(QStringLiteral(
            "Kannala-Brandt fisheye distortion active (source: sensor.camera.rgb)"));
        }
      }

      // The Sense sensor this tile shows, and the Sensor Characteristics saved for it in Assembly.
      // Only values the user changed are applied; resolution and tick follow the tile unless
      // "preview at preset resolution" is on, and a fisheye tile keeps its 120° source frame.
      const QString senseName = senseSensorForTile(desc.tabName);
      double tileRangeM = 0.0, tileHfovDeg = 0.0;
      if (!senseName.isEmpty()) {
        QSettings attrStore;
        for (const SensorAttrSpec &a : sensorAttributeSpecs(senseName)) {
          const QString key = QString("sensorAttrs/%1/%2").arg(senseName, QLatin1String(a.name));
          const QString name = QString::fromLatin1(a.name);
          if (name == "range" || name == "distance") tileRangeM = attrStore.value(key, a.def).toDouble();
          if (name == "horizontal_fov") tileHfovDeg = attrStore.value(key, a.def).toDouble();
          if (!attrStore.contains(key)) continue;
          if (!previewAtPresetResolution && (name == "image_size_x" || name == "image_size_y" || name == "sensor_tick")) continue;
          if (senseName == "Fisheye" && name == "fov") continue;
          const double v = attrStore.value(key).toDouble();
          trySet(a.name, a.type == 'b' ? QString(v != 0.0 ? "true" : "false")
                        : a.type == 'i' ? QString::number(qint64(v)) : QString::number(v, 'f', 6));
        }
      }

      // Camera mount positions tuned for Lincoln MKZ 2017
      // (CARLA axes: X=forward, Y=right, Z=up; origin at vehicle centre, ground level).
      // MKZ 2017: ~4.92 m long, ~1.87 m wide, ~1.48 m tall.
      //   Front bumper  ≈ X +2.46 m   Rear bumper ≈ X -2.46 m
      //   Door mirrors  ≈ Y ±1.05 m   Roof        ≈ Z  1.48 m
      cg::Transform attach{
        cg::Location{-5.5f, 0.0f, 2.6f}, cg::Rotation{-12.0f, 0.0f, 0.0f}};
      if (desc.tabName == "Fisheye Front") {
        // Exterior front-center, above grille line, facing forward.
        attach = cg::Transform{cg::Location{ 2.15f,  0.00f, 1.32f}, cg::Rotation{-2.0f,    0.0f, 0.0f}};
      } else if (desc.tabName == "Fisheye Rear") {
        // Exterior rear-center, above trunk line, facing backward.
        attach = cg::Transform{cg::Location{-2.10f, 0.00f, 1.30f}, cg::Rotation{-2.0f,  180.0f, 0.0f}};
      } else if (desc.tabName == "Fisheye Left") {
        // Exterior left mirror region, facing left.
        attach = cg::Transform{cg::Location{ 0.35f, -1.18f, 1.36f}, cg::Rotation{-2.0f,  -90.0f, 0.0f}};
      } else if (desc.tabName == "Fisheye Right") {
        // Exterior right mirror region, facing right.
        attach = cg::Transform{cg::Location{ 0.35f,  1.18f, 1.36f}, cg::Rotation{-2.0f,   90.0f, 0.0f}};
      } else if (desc.tabName == "Ego Driver") {
        // Inside cab at driver eye position, facing forward.
        attach = cg::Transform{cg::Location{ 0.00f, -0.30f, 1.30f}, cg::Rotation{ 0.0f,   0.0f, 0.0f}};
      } else if (desc.tabName == "Ego Chase") {
        // Chase camera: behind and above the vehicle, slight downward pitch.
        attach = cg::Transform{cg::Location{-6.00f,  0.00f, 2.50f}, cg::Rotation{-15.0f,  0.0f, 0.0f}};
      } else if (desc.tabName == "Ego Cockpit") {
        // Dashboard cam: right-of-centre on the dash, slight downward pitch.
        attach = cg::Transform{cg::Location{ 0.50f,  0.30f, 1.25f}, cg::Rotation{-3.0f,   0.0f, 0.0f}};
      } else if (desc.tabName == "Ego Bird Eye") {
        // Overhead bird's-eye view centred above the vehicle.
        attach = cg::Transform{cg::Location{ 0.00f,  0.00f, 8.00f}, cg::Rotation{-90.0f,  0.0f, 0.0f}};
      // RGB cameras at bumper/mirror height, wide FOV facing each side.
      } else if (desc.tabName == "Camera Front") {
        attach = cg::Transform{cg::Location{ 1.90f,  0.00f, 1.35f}, cg::Rotation{ 0.0f,   0.0f, 0.0f}};
      } else if (desc.tabName == "Camera Rear") {
        attach = cg::Transform{cg::Location{-1.90f,  0.00f, 1.35f}, cg::Rotation{ 0.0f, 180.0f, 0.0f}};
      } else if (desc.tabName == "Camera Left") {
        attach = cg::Transform{cg::Location{ 0.00f, -0.90f, 1.40f}, cg::Rotation{ 0.0f, -90.0f, 0.0f}};
      } else if (desc.tabName == "Camera Right") {
        attach = cg::Transform{cg::Location{ 0.00f,  0.90f, 1.40f}, cg::Rotation{ 0.0f,  90.0f, 0.0f}};
      } else if (desc.tabName == "Camera Cabin") {
        // Interior RGB camera mounted near the rear-view mirror, facing rearward.
        attach = cg::Transform{cg::Location{ 0.62f, 0.00f, 1.44f}, cg::Rotation{-4.0f, 180.0f, 0.0f}};
      // Radar units at bumper level, pointing outward on each side.
      } else if (desc.tabName == "Radar Front") {
        attach = cg::Transform{cg::Location{ 2.40f,  0.00f, 0.80f}, cg::Rotation{ 0.0f,   0.0f, 0.0f}};
      } else if (desc.tabName == "Radar Rear") {
        attach = cg::Transform{cg::Location{-2.40f,  0.00f, 0.80f}, cg::Rotation{ 0.0f, 180.0f, 0.0f}};
      } else if (desc.tabName == "Radar Left") {
        attach = cg::Transform{cg::Location{ 0.00f, -0.95f, 0.80f}, cg::Rotation{ 0.0f, -90.0f, 0.0f}};
      } else if (desc.tabName == "Radar Right") {
        attach = cg::Transform{cg::Location{ 0.00f,  0.95f, 0.80f}, cg::Rotation{ 0.0f,  90.0f, 0.0f}};
      // Sonar/ultrasonic units at low bumper level, short-range obstacle detection.
      } else if (desc.tabName == "Sonar Front") {
        attach = cg::Transform{cg::Location{ 2.50f,  0.00f, 0.50f}, cg::Rotation{ 0.0f,   0.0f, 0.0f}};
      } else if (desc.tabName == "Sonar Rear") {
        attach = cg::Transform{cg::Location{-2.50f,  0.00f, 0.50f}, cg::Rotation{ 0.0f, 180.0f, 0.0f}};
      } else if (desc.tabName == "Sonar Left") {
        attach = cg::Transform{cg::Location{ 0.00f, -0.95f, 0.50f}, cg::Rotation{ 0.0f, -90.0f, 0.0f}};
      } else if (desc.tabName == "Sonar Right") {
        attach = cg::Transform{cg::Location{ 0.00f,  0.95f, 0.50f}, cg::Rotation{ 0.0f,  90.0f, 0.0f}};
      }
      auto actor = world.SpawnActor(bpCopy, attach, previewParent.get());
      auto sensor = std::static_pointer_cast<cc::Sensor>(actor);
      if (!sensor) {
        if (QLabel *sink = previewImageSinks.value(desc.tabName, nullptr))
          sink->setText(QString("%1\nFailed to spawn sensor").arg(desc.tabName));
        return;
      }
      fprintf(stderr, "[preview] spawned %s id=%u\n",
              desc.tabName.toUtf8().constData(), unsigned(sensor->GetId()));
      activePreviewSensors.insert(desc.tabName, sensor);

      const QString tab = desc.tabName;
      const bool applyKbFisheye = tab.startsWith("Fisheye");
      const auto kind = desc.kind;
      try {
      sensor->Listen([this_ = &window, tab, kind, applyKbFisheye, tileRangeM, tileHfovDeg,
                      &postImageToSink, &appendPreviewText]
        (carla::SharedPtr<carla::sensor::SensorData> data) {
          Q_UNUSED(this_);
          try {
            if (g_previewsPaused.load()) return;   // Assembly is open: no decoding, no drawing
            switch (kind) {
              case SensorDescriptor::Camera:
              case SensorDescriptor::CameraInstance: {
                auto image = std::static_pointer_cast<csd::Image>(data);
                if (!image) return;
                const int w = int(image->GetWidth()), h = int(image->GetHeight());
                if (w <= 0 || h <= 0) return;
                QImage frame(w, h, QImage::Format_RGB888);
                for (int y = 0; y < h; ++y) {
                  uchar *L = frame.scanLine(y);
                  for (int x = 0; x < w; ++x) {
                    const auto &p = (*image)[size_t(y * w + x)];
                    L[x*3+0] = p.r; L[x*3+1] = p.g; L[x*3+2] = p.b;
                  }
                }
                if (applyKbFisheye)
                  frame = applyKannalaBrandt(frame, 120.0);
                postImageToSink(tab, frame, qint64(image->size()) * qint64(sizeof(csd::Color)));
                break;
              }
              case SensorDescriptor::CameraDepth: {
                auto image = std::static_pointer_cast<csd::Image>(data);
                if (!image) return;
                const int w = int(image->GetWidth()), h = int(image->GetHeight());
                if (w <= 0 || h <= 0) return;
                QImage frame(w, h, QImage::Format_RGB888);
                for (int y = 0; y < h; ++y) {
                  uchar *L = frame.scanLine(y);
                  for (int x = 0; x < w; ++x) {
                    const auto &p = (*image)[size_t(y * w + x)];
                    const double norm =
                      (p.r + p.g * 256.0 + p.b * 65536.0) / (256.0*256.0*256.0 - 1.0);
                    const double shade = std::pow(norm, 0.35);
                    const uchar g = uchar(std::min(255.0, shade * 255.0));
                    L[x*3+0] = g; L[x*3+1] = g; L[x*3+2] = g;
                  }
                }
                postImageToSink(tab, frame, qint64(image->size()) * qint64(sizeof(csd::Color)));
                break;
              }
              case SensorDescriptor::CameraSemantic: {
                auto image = std::static_pointer_cast<csd::Image>(data);
                if (!image) return;
                const int w = int(image->GetWidth()), h = int(image->GetHeight());
                if (w <= 0 || h <= 0) return;
                QImage frame(w, h, QImage::Format_RGB888);
                auto colorFor = [](uchar cls) {
                  const uint32_t h_ = uint32_t(cls) * 2654435761u;
                  return std::tuple<uchar,uchar,uchar>(uchar((h_>>16)&0xFF),
                                                       uchar((h_>>8)&0xFF),
                                                       uchar(h_&0xFF));
                };
                for (int y = 0; y < h; ++y) {
                  uchar *L = frame.scanLine(y);
                  for (int x = 0; x < w; ++x) {
                    const auto &p = (*image)[size_t(y * w + x)];
                    auto [r,g,b] = colorFor(p.r);
                    L[x*3+0] = r; L[x*3+1] = g; L[x*3+2] = b;
                  }
                }
                postImageToSink(tab, frame, qint64(image->size()) * qint64(sizeof(csd::Color)));
                break;
              }
              case SensorDescriptor::CameraOpticalFlow: {
                auto flow = std::static_pointer_cast<csd::OpticalFlowImage>(data);
                if (!flow) return;
                const int w = int(flow->GetWidth()), h = int(flow->GetHeight());
                if (w <= 0 || h <= 0) return;

                double maxMag = 1e-6;
                for (size_t i = 0; i < flow->size(); ++i) {
                  const auto &p = (*flow)[i];
                  const double m = std::sqrt(double(p.x) * double(p.x) + double(p.y) * double(p.y));
                  if (m > maxMag) maxMag = m;
                }

                QImage frame(w, h, QImage::Format_RGB888);
                for (int y = 0; y < h; ++y) {
                  uchar *L = frame.scanLine(y);
                  for (int x = 0; x < w; ++x) {
                    const auto &p = (*flow)[size_t(y * w + x)];
                    const double mag = std::sqrt(double(p.x) * double(p.x) + double(p.y) * double(p.y));
                    const double ang = std::atan2(double(p.y), double(p.x));
                    const double hue = (ang + M_PI) / (2.0 * M_PI);
                    const double sat = std::min(1.0, mag / maxMag);
                    const QColor c = QColor::fromHsvF(static_cast<float>(hue), static_cast<float>(sat), 1.0f);
                    L[x*3+0] = static_cast<uchar>(c.red()); L[x*3+1] = static_cast<uchar>(c.green()); L[x*3+2] = static_cast<uchar>(c.blue());
                  }
                }
                postImageToSink(tab, frame, qint64(flow->size()) * qint64(sizeof(csd::OpticalFlowPixel)));
                break;
              }
              case SensorDescriptor::LidarTopDown: {
                auto measurement =
                  std::static_pointer_cast<carla::sensor::data::LidarMeasurement>(data);
                if (!measurement) return;
                const int W = 360, H = 360;
                const double range = tileRangeM > 0.0 ? std::min(tileRangeM, 200.0) : 50.0;
                QImage frame(W, H, QImage::Format_RGB888);
                frame.fill(QColor(18, 18, 24));
                for (const auto &pt : *measurement) {
                  const double px = pt.point.x, py = pt.point.y;
                  const int u = int(W/2 + (px / range) * (W/2));
                  const int v = int(H/2 - (py / range) * (H/2));
                  if (u < 0 || u >= W || v < 0 || v >= H) continue;
                  uchar *L = frame.scanLine(v);
                  const int idx = u * 3;
                  L[idx+0] = 0x6E; L[idx+1] = 0xE6; L[idx+2] = 0x6E;
                }
                postImageToSink(tab, frame, qint64(measurement->size()) * qint64(sizeof(carla::sensor::data::LidarDetection)));
                break;
              }
              case SensorDescriptor::RadarText: {
                auto meas = std::static_pointer_cast<carla::sensor::data::RadarMeasurement>(data);
                if (!meas) return;
                const bool lr = (tab == QLatin1String("Long-Range"));
                const QImage frame = radarPicture(*meas, tileRangeM > 0.0 ? tileRangeM : (lr ? 150.0 : 80.0),
                                                  tileHfovDeg > 0.0 ? tileHfovDeg : (lr ? 18.0 : 35.0));
                postImageToSink(tab, frame, qint64(meas->size()) * qint64(sizeof(carla::sensor::data::RadarDetection)));
                break;
              }
              case SensorDescriptor::GnssText: {
                auto m = std::static_pointer_cast<carla::sensor::data::GnssMeasurement>(data);
                if (!m) return;
                appendPreviewText(tab,
                  QString("lat=%1  lon=%2  alt=%3 m")
                    .arg(m->GetLatitude(), 0, 'f', 6)
                    .arg(m->GetLongitude(), 0, 'f', 6)
                    .arg(m->GetAltitude(), 0, 'f', 2),
                  true);
                break;
              }
              case SensorDescriptor::ImuText: {
                auto m = std::static_pointer_cast<carla::sensor::data::IMUMeasurement>(data);
                if (!m) return;
                const auto a = m->GetAccelerometer();
                const auto g = m->GetGyroscope();
                appendPreviewText(tab,
                  QString("accel=(%1,%2,%3)  gyro=(%4,%5,%6)  compass=%7°")
                    .arg(a.x, 0, 'f', 2).arg(a.y, 0, 'f', 2).arg(a.z, 0, 'f', 2)
                    .arg(g.x, 0, 'f', 2).arg(g.y, 0, 'f', 2).arg(g.z, 0, 'f', 2)
                    .arg(static_cast<double>(m->GetCompass()) * 180.0 / M_PI, 0, 'f', 1),
                  true);
                break;
              }
              case SensorDescriptor::CollisionEvt: {
                auto e = std::static_pointer_cast<csd::CollisionEvent>(data);
                if (!e) return;
                const auto imp = e->GetNormalImpulse();
                const auto other = e->GetOtherActor();
                const QString otherName = other
                  ? QString::fromStdString(other->GetTypeId())
                  : QStringLiteral("<unknown>");
                appendPreviewText(tab,
                  QString("[%1] ↯ %2  impulse=%3")
                    .arg(QTime::currentTime().toString("HH:mm:ss"))
                    .arg(otherName)
                    .arg(std::sqrt(double(imp.x)*double(imp.x) + double(imp.y)*double(imp.y) + double(imp.z)*double(imp.z)), 0, 'f', 1),
                  false);
                break;
              }
              case SensorDescriptor::LaneInvasionEvt: {
                auto e = std::static_pointer_cast<csd::LaneInvasionEvent>(data);
                if (!e) return;
                const auto &markings = e->GetCrossedLaneMarkings();
                appendPreviewText(tab,
                  QString("[%1] lane invasion, %2 marking(s) crossed")
                    .arg(QTime::currentTime().toString("HH:mm:ss"))
                    .arg(int(markings.size())),
                  false);
                break;
              }
              case SensorDescriptor::ObstacleEvt: {
                auto e = std::static_pointer_cast<csd::ObstacleDetectionEvent>(data);
                if (!e) return;
                const auto other = e->GetOtherActor();
                const QString otherName = other
                  ? QString::fromStdString(other->GetTypeId())
                  : QStringLiteral("<unknown>");
                appendPreviewText(tab,
                  QString("[%1] %2 at %3 m")
                    .arg(QTime::currentTime().toString("HH:mm:ss"))
                    .arg(otherName)
                    .arg(e->GetDistance(), 0, 'f', 2),
                  false);
                break;
              }
              case SensorDescriptor::DvsText: {
                auto events = std::static_pointer_cast<csd::DVSEventArray>(data);
                if (!events) return;
                int pos = 0, neg = 0;
                for (const auto &e : *events) {
                  if (e.pol) ++pos; else ++neg;
                }
                appendPreviewText(tab,
                  QString("[%1] %2 events  (+%3 / -%4)")
                    .arg(QTime::currentTime().toString("HH:mm:ss.zzz"))
                    .arg(int(events->size())).arg(pos).arg(neg),
                  true);
                break;
              }
            }
          } catch (...) {
          }
        });
      } catch (const std::exception &listenEx) {
        fprintf(stderr, "[preview] Listen(%s) failed: %s\n",
                desc.tabName.toUtf8().constData(), listenEx.what());
      } catch (...) {
        fprintf(stderr, "[preview] Listen(%s) failed: unknown\n",
                desc.tabName.toUtf8().constData());
      }
    } catch (const std::exception &e) {
      fprintf(stderr, "[preview] SpawnActor(%s) failed: %s\n",
              desc.tabName.toUtf8().constData(), e.what());
      if (QLabel *sink = previewImageSinks.value(desc.tabName, nullptr))
        sink->setText(QString("%1\n%2").arg(desc.tabName, QString::fromLocal8Bit(e.what())));
      if (QPlainTextEdit *sink = previewTextSinks.value(desc.tabName, nullptr))
        sink->setPlainText(QString::fromLocal8Bit(e.what()));
    } catch (...) {
      fprintf(stderr, "[preview] spawnAndListen(%s) failed: unknown exception\n",
              desc.tabName.toUtf8().constData());
      if (QLabel *sink = previewImageSinks.value(desc.tabName, nullptr))
        sink->setText(QString("%1\nSpawn failed (unknown error)").arg(desc.tabName));
      if (QPlainTextEdit *sink = previewTextSinks.value(desc.tabName, nullptr))
        sink->setPlainText(QStringLiteral("Spawn failed (unknown error)"));
    }
  };
#endif

  restartTilesForSensor = [&](const QString &sense) {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    for (const QString &tile : previewTiles.keys()) {
      if (senseSensorForTile(tile) != sense || previewUserDisabled.contains(tile)) continue;
      if (!activePreviewSensors.contains(tile)) continue;   // not streaming: it picks the settings up when it starts
      for (auto it = activePreviewSensors.begin(); it != activePreviewSensors.end();) {
        if (it.key() == tile || it.key().startsWith(tile + QLatin1String(" #"))) {
          try { if (it.value()) { it.value()->Stop(); it.value()->Destroy(); } } catch (...) {}
          it = activePreviewSensors.erase(it);
        } else { ++it; }
      }
      if (startSensorPreview) startSensorPreview(tile);
    }
#else
    Q_UNUSED(sense);
#endif
  };

  startSensorPreview = [&](const QString &sensor_name) {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    const SensorDescriptor desc = kSensorCatalog.value(sensor_name);
    if (desc.blueprintId.isEmpty()) return;

    if (!previewClient || !previewParent) {
      // Enqueue the sensor; tryConnectForPreviews flushes the queue once both
      // the connection and a hero vehicle are ready.  This replaces the old
      // one-shot 2.5 s timer that silently dropped sensors when CARLA was slow.
      if (!pendingPreviewSensors.contains(sensor_name))
        pendingPreviewSensors.append(sensor_name);
      tryConnectForPreviews(-1);
      return;
    }
    spawnAndListen(desc);
#else
    Q_UNUSED(sensor_name);
#endif
  };

  // A detached tile goes back into the first free cell of the Previews grid (defined further down).
  std::function<void(const QString &)> reattachPreviewTile;
  auto createPreviewTile = [&](const QString &sensor_name) -> QGroupBox * {
    DraggablePreviewTile *tile = new DraggablePreviewTile(sensor_name);
    tile->setTileName(sensor_name);
    tile->setProperty("sensor_name", sensor_name);
    tile->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tile->setToolTip(QStringLiteral("Drag to rearrange this preview tile"));
    tile->setStyleSheet(
      "QGroupBox { font-weight: bold; border: 1px solid #3a3a3a; "
      "border-radius: 4px; margin-top: 8px; padding-top: 4px; }"
      "QGroupBox::title { subcontrol-origin: margin; left: 8px; "
      "padding: 0 4px 0 4px; }");

    QVBoxLayout *tileLayout = new QVBoxLayout(tile);
    tileLayout->setContentsMargins(4, 4, 4, 4);
    tileLayout->setSpacing(2);

    const SensorDescriptor desc = kSensorCatalog.value(sensor_name);
    const bool isText = !desc.blueprintId.isEmpty() && sensor_is_text_kind(desc);

    QWidget *surface = new QWidget(tile);
    surface->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QGridLayout *surfaceGrid = new QGridLayout(surface);
    surfaceGrid->setContentsMargins(0, 0, 0, 0);
    surfaceGrid->setSpacing(0);

    if (isText) {
      QPlainTextEdit *textView = new QPlainTextEdit(surface);
      textView->setReadOnly(true);
      textView->setPlaceholderText(QStringLiteral("waiting for data"));
      textView->setStyleSheet(
        "QPlainTextEdit { font-family: monospace; background: #111; "
        "color: #0F0; border: 1px solid #006600; }");
      textView->setMinimumHeight(90);
      textView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
      previewTextSinks[sensor_name] = textView;
      surfaceGrid->addWidget(textView, 0, 0);
    } else {
      QLabel *previewLabel = new QLabel(QStringLiteral("Ready to stream"), surface);
      previewLabel->setAlignment(Qt::AlignCenter);
      previewLabel->setStyleSheet(
        "QLabel { border: 1px solid #006600; background: #111; color: #0F0; "
        "font-weight: bold; }");
      // Ego/hero tiles use 16:9 landscape; fisheye/sensor tiles are near-square.
      const bool isEgoTile = sensor_name.startsWith(QLatin1String("Ego "));
      if (isEgoTile) {
        previewLabel->setMinimumSize(220, 124);
      } else {
        previewLabel->setMinimumSize(170, 170);
      }
      // Ignored, not Expanding: a frame scaled to the label must never change the label's size hint,
      // or the grid re-fits the columns to every frame and the tiles sway without settling.
      previewLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
      previewLabel->setScaledContents(false);
      previewImageSinks[sensor_name] = previewLabel;
      surfaceGrid->addWidget(previewLabel, 0, 0);
    }

    QWidget *topRightOverlay = new QWidget(surface);
    QVBoxLayout *topRightLay = new QVBoxLayout(topRightOverlay);
    topRightLay->setContentsMargins(0, 0, 0, 0);
    topRightLay->setSpacing(2);
    QLabel *bwLbl = new QLabel(QStringLiteral("0.00 Mbps"), topRightOverlay);
    bwLbl->setStyleSheet(
      "font-size: 10px; font-family: monospace; "
      "background: rgba(20,20,20,170); color: #d8f5ff; border: 1px solid #555; "
      "padding: 1px 4px;");
    bwLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    topRightLay->addWidget(bwLbl, 0, Qt::AlignRight);

    QLabel *optLbl = new QLabel(QStringLiteral("Optimized: for low network BW"), topRightOverlay);
    optLbl->setStyleSheet(
      "font-size: 10px; "
      "background: rgba(20,20,20,170); color: #ffe08a; border: 1px solid #555; "
      "padding: 1px 4px;");
    optLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    optLbl->setVisible(false);
    topRightLay->addWidget(optLbl, 0, Qt::AlignRight);

    QPushButton *detachBtn = new QPushButton("Detach", topRightOverlay);
    detachBtn->setMaximumWidth(70);
    detachBtn->setStyleSheet(
      "QPushButton { font-size: 10px; padding: 1px 5px; "
      "background: rgba(20,20,20,170); color: #ddd; border: 1px solid #555; }");
    QPushButton *moveBtn = new QPushButton("Move", topRightOverlay);
    moveBtn->setMaximumWidth(70);
    moveBtn->setToolTip(QStringLiteral("Drag to rearrange this tile"));
    moveBtn->setStyleSheet(
      "QPushButton { font-size: 10px; padding: 1px 5px; "
      "background: rgba(20,20,20,170); color: #ddd; border: 1px solid #555; }");
    topRightLay->addWidget(moveBtn, 0, Qt::AlignRight);
    topRightLay->addWidget(detachBtn, 0, Qt::AlignRight);
    surfaceGrid->addWidget(topRightOverlay, 0, 0, Qt::AlignTop | Qt::AlignRight);

    // Detach opens the tile in a window of its own and turns into Re-attach, which puts it back into
    // the grid; closing the detached window puts it back too.
    tile->installEventFilter(new CloseInterceptor([&, sensor_name]() {
      if (reattachPreviewTile) reattachPreviewTile(sensor_name);
    }, tile));
    QObject::connect(detachBtn, &QPushButton::clicked, tile, [&, sensor_name, detachBtn]() {
      QGroupBox *src = previewTiles.value(sensor_name, nullptr);
      if (!src) return;
      if (src->isWindow()) {
        if (reattachPreviewTile) reattachPreviewTile(sensor_name);
        return;
      }
      detachBtn->setText(QStringLiteral("Re-attach"));
      detachBtn->setMaximumWidth(80);
      previewGridLayout->removeWidget(src);
      previewTileGridPos.remove(sensor_name);
      previewTileOrder.removeAll(sensor_name);
      if (previewAutoLayout) relayoutPreviewTiles();
      src->setParent(nullptr);
      src->setWindowTitle(QString("CARLA Preview - %1").arg(sensor_name));
      src->setWindowFlag(Qt::Window, true);
      src->setMinimumWidth(320);
      src->resize(360, 400);
      detachedPreviewWindows.push_back(src);
      src->show();
    });

    QObject::connect(moveBtn, &QPushButton::pressed, tile, [tile]() {
      tile->startTileDrag();
    });

    QPushButton *dragLeftBtn = new QPushButton("||", surface);
    dragLeftBtn->setMaximumWidth(24);
    dragLeftBtn->setToolTip(QStringLiteral("Drag tile"));
    dragLeftBtn->setStyleSheet(
      "QPushButton { font-size: 10px; padding: 1px 3px; "
      "background: rgba(20,20,20,170); color: #ddd; border: 1px solid #555; }");
    surfaceGrid->addWidget(dragLeftBtn, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);

    QPushButton *dragRightBtn = new QPushButton("||", surface);
    dragRightBtn->setMaximumWidth(24);
    dragRightBtn->setToolTip(QStringLiteral("Drag tile"));
    dragRightBtn->setStyleSheet(
      "QPushButton { font-size: 10px; padding: 1px 3px; "
      "background: rgba(20,20,20,170); color: #ddd; border: 1px solid #555; }");
    surfaceGrid->addWidget(dragRightBtn, 0, 0, Qt::AlignRight | Qt::AlignVCenter);

    QObject::connect(dragLeftBtn, &QPushButton::pressed, tile, [tile]() {
      tile->startTileDrag();
    });
    QObject::connect(dragRightBtn, &QPushButton::pressed, tile, [tile]() {
      tile->startTileDrag();
    });

    auto adjustTileMinSize = [tile](int dw, int dh) {
      const int newW = std::max(120, tile->minimumWidth() + dw);
      const int newH = std::max(90,  tile->minimumHeight() + dh);
      tile->setMinimumSize(newW, newH);
    };

    auto makeCornerBtn = [&](const QString &txt, const QString &tip) {
      QPushButton *b = new QPushButton(txt, surface);
      b->setMaximumSize(22, 18);
      b->setToolTip(tip);
      b->setStyleSheet(
        "QPushButton { font-size: 10px; padding: 0; "
        "background: rgba(20,20,20,170); color: #ddd; border: 1px solid #555; }");
      return b;
    };
    QPushButton *cornerTL = makeCornerBtn(QStringLiteral("↖"), QStringLiteral("Shrink tile"));
    QPushButton *cornerTR = makeCornerBtn(QStringLiteral("↗"), QStringLiteral("Wider tile"));
    QPushButton *cornerBL = makeCornerBtn(QStringLiteral("↙"), QStringLiteral("Taller tile"));
    QPushButton *cornerBR = makeCornerBtn(QStringLiteral("↘"), QStringLiteral("Enlarge tile"));
    surfaceGrid->addWidget(cornerTL, 0, 0, Qt::AlignLeft | Qt::AlignTop);
    surfaceGrid->addWidget(cornerTR, 0, 0, Qt::AlignRight | Qt::AlignTop);
    surfaceGrid->addWidget(cornerBL, 0, 0, Qt::AlignLeft | Qt::AlignBottom);
    surfaceGrid->addWidget(cornerBR, 0, 0, Qt::AlignRight | Qt::AlignBottom);

    QObject::connect(cornerTL, &QPushButton::clicked, tile, [adjustTileMinSize]() {
      adjustTileMinSize(-24, -16);
    });
    QObject::connect(cornerTR, &QPushButton::clicked, tile, [adjustTileMinSize]() {
      adjustTileMinSize(24, 0);
    });
    QObject::connect(cornerBL, &QPushButton::clicked, tile, [adjustTileMinSize]() {
      adjustTileMinSize(0, 16);
    });
    QObject::connect(cornerBR, &QPushButton::clicked, tile, [adjustTileMinSize]() {
      adjustTileMinSize(24, 16);
    });

    tile->onTileDropped = [&, sensor_name](const QString &sourceName, const QString &targetName) {
      Q_UNUSED(sensor_name);
      if (sourceName.isEmpty() || targetName.isEmpty() || sourceName == targetName) return;
      int from = static_cast<int>(previewTileOrder.indexOf(sourceName));
      if (from < 0) {
        previewTileOrder << sourceName;
        from = static_cast<int>(previewTileOrder.indexOf(sourceName));
      }
      int to = static_cast<int>(previewTileOrder.indexOf(targetName));
      if (to < 0) {
        previewTileOrder << targetName;
        to = static_cast<int>(previewTileOrder.indexOf(targetName));
      }
      if (from < 0 || to < 0 || from == to) return;
      previewTileOrder.move(from, to);
      previewAutoLayout = true;
      relayoutPreviewTiles();
      if (previewDock) {
        previewDock->show();
        previewDock->raise();
      }
    };

    QWidget *overlayBar = new QWidget(surface);
    overlayBar->setStyleSheet(
      "background: rgba(8,8,8,140); border: 0; border-top: 1px solid rgba(255,255,255,25);");
    overlayBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QHBoxLayout *overlayLay = new QHBoxLayout(overlayBar);
    overlayLay->setContentsMargins(6, 2, 6, 2);
    overlayLay->setSpacing(6);
    QLabel *fpsLbl = new QLabel(QStringLiteral("—"), overlayBar);
    fpsLbl->setStyleSheet(
      "font-size: 10px; font-family: monospace; color: rgba(220,220,220,200);");
    QLabel *tsLbl = new QLabel(QStringLiteral("—"), overlayBar);
    tsLbl->setStyleSheet(
      "font-size: 10px; font-family: monospace; color: rgba(220,220,220,200);");
    tsLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    overlayLay->addWidget(fpsLbl, 0, Qt::AlignLeft | Qt::AlignVCenter);
    overlayLay->addStretch(1);
    overlayLay->addWidget(tsLbl, 0, Qt::AlignRight | Qt::AlignVCenter);
    surfaceGrid->addWidget(overlayBar, 0, 0, Qt::AlignLeft | Qt::AlignRight | Qt::AlignBottom);

    tileLayout->addWidget(surface, 1);
    previewFpsLabels[sensor_name] = fpsLbl;
    previewTsLabels[sensor_name]  = tsLbl;
    previewBandwidthLabels[sensor_name] = bwLbl;
    previewOptimizationLabels[sensor_name] = optLbl;

    if (QLabel *status = previewOptimizationLabels.value(sensor_name, nullptr)) {
      status->setVisible(previewOptimizedLowBw.value(sensor_name, false));
    }

    return tile;
  };

  auto findFirstFreePreviewCell = [&](bool preferHeroRow) -> QPoint {
    auto isFree = [&](int r, int c) {
      for (auto it = previewTileGridPos.constBegin(); it != previewTileGridPos.constEnd(); ++it) {
        if (it.value().x() == r && it.value().y() == c) return false;
      }
      return true;
    };
    if (preferHeroRow) {
      for (int c = 0; c < kPreviewGridCols; ++c)
        if (isFree(0, c)) return QPoint(0, c);
    }
    // Keep sensor previews vertically stacked by default.
    for (int r = 0; r < kPreviewGridRows; ++r) {
      if (isFree(r, 0)) return QPoint(r, 0);
    }
    for (int c = 1; c < kPreviewGridCols; ++c) {
      for (int r = 0; r < kPreviewGridRows; ++r) {
        if (isFree(r, c)) return QPoint(r, c);
      }
    }
    return QPoint(-1, -1);
  };

  relayoutPreviewTiles = [&]() {
    if (!previewAutoLayout) return;
    QStringList active;
    for (const QString &name : previewTileOrder) {
      QGroupBox *tile = previewTiles.value(name, nullptr);
      if (!tile) continue;
      if (tile->parent() == previewGridHost) active << name;
    }
    if (active.isEmpty()) return;

    const int count = static_cast<int>(active.size());
    const int rows = std::max(1, std::min(kPreviewGridRows, count));
    const int cols = std::max(1, std::min(kPreviewGridCols, (count + rows - 1) / rows));
    for (int r = 0; r < kPreviewGridRows; ++r) {
      previewGridLayout->setRowStretch(r, 0);
    }
    for (int c = 0; c < kPreviewGridCols; ++c) {
      previewGridLayout->setColumnStretch(c, 0);
    }
    for (int c = 0; c < cols; ++c) previewGridLayout->setColumnStretch(c, 1);
    for (int r = 0; r < rows; ++r) previewGridLayout->setRowStretch(r, 1);

    for (int i = 0; i < count; ++i) {
      const int row = i % rows;
      const int col = i / rows;
      QGroupBox *tile = previewTiles.value(active.at(i), nullptr);
      if (!tile) continue;
      previewGridLayout->removeWidget(tile);
      previewGridLayout->addWidget(tile, row, col);
      previewTileGridPos[active.at(i)] = QPoint(row, col);
    }
  };

  // The Sense panel follows the Previews window: a sensor with preview tiles is ticked and counts at
  // least its tiles (a directional sensor such as Fisheye counts each of its Front, Rear, Left and
  // Right tiles), and its category's ×N follows. Ego views are not Sense sensors.
  auto syncSenseWithPreviews = [&]() {
    struct Category {
      std::vector<QCheckBox *> *checks;
      std::vector<QPushButton *> *gears;
      std::vector<QLabel *> *countLabels;
      std::vector<int> *counts;
      QLabel *total;
    };
    const Category categories[] = {
      {&cameraChecks, &cameraGears, &cameraSensorCountLabels, &cameraSensorCounts, cameraCountLabel},
      {&radarChecks,  &radarGears,  &radarSensorCountLabels,  &radarSensorCounts,  radarCountLabel},
      {&lidarChecks,  &lidarGears,  &lidarSensorCountLabels,  &lidarSensorCounts,  lidarCountLabel},
      {&navChecks,    &navGears,    &navSensorCountLabels,    &navSensorCounts,    navCountLabel},
      {&gtChecks,     &gtGears,     &gtSensorCountLabels,     &gtSensorCounts,     gtCountLabel},
      {&sonarChecks,  &sonarGears,  &sonarSensorCountLabels,  &sonarSensorCounts,  sonarCountLabel},
    };
    for (const Category &c : categories) {
      bool changed = false;
      for (size_t i = 0; i < c.checks->size(); ++i) {
        QCheckBox *check = (*c.checks)[i];
        if (!check) continue;
        const QString sn = check->property("sensor_name").toString();
        int tiles = previewTiles.contains(sn) ? 1 : 0;
        for (const QString &dir : kDirectionalSensors.value(sn))
          if (previewTiles.contains(dir)) ++tiles;
        if (tiles == 0) continue;
        // Each instance of a directional sensor (Fisheye, RGB, Sonar) gets its own direction's mount,
        // as the + button gives it; an instance still on the untouched default mount is replaced too.
        const QStringList directions = kDirectionalSensors.value(sn);
        const SensorMountConfig untouched = frontCenterMountForFrame("Rear Baselink");
        for (int inst = 1; inst <= std::min<int>(std::max((*c.counts)[i], tiles), int(directions.size())); ++inst) {
          const QString key = sensor_mount_key(sn, inst);
          const auto have = sensor_mount_configs.constFind(key);
          const bool isDefault = have != sensor_mount_configs.constEnd()
              && have->framePreset == untouched.framePreset && have->tx == untouched.tx && have->ty == untouched.ty
              && have->tz == untouched.tz && have->rx == 0.0 && have->ry == 0.0 && have->rz == 0.0;
          if (have == sensor_mount_configs.constEnd() || isDefault)
            sensor_mount_configs[key] = directionalMountFor(directions[inst - 1]);
        }
        if (check->isChecked() && (*c.counts)[i] >= tiles) continue;
        (*c.counts)[i] = std::max((*c.counts)[i], tiles);
        sensor_instance_count[sn] = (*c.counts)[i];
        { QSignalBlocker block(check); check->setChecked(true); }
        if ((*c.gears)[i]) (*c.gears)[i]->setEnabled(true);   // the configure button, as a tick enables it
        (*c.countLabels)[i]->setText(QString("x%1").arg((*c.counts)[i]));
        changed = true;
      }
      if (!changed) continue;
      int total = 0;
      for (size_t i = 0; i < c.checks->size(); ++i)
        if ((*c.checks)[i] && (*c.checks)[i]->isChecked()) total += (*c.counts)[i];
      c.total->setText(QString("×%1").arg(total));
    }
  };

  syncSenseNow = [&]() { syncSenseWithPreviews(); };
  auto placePreviewTileAt = [&](const QString &sensor_name, int row, int col) {
    if (row < 0 || col < 0 || row >= kPreviewGridRows || col >= kPreviewGridCols) return;
    QGroupBox *tile = previewTiles.value(sensor_name, nullptr);
    if (!tile) {
      tile = createPreviewTile(sensor_name);
      previewTiles.insert(sensor_name, tile);
    }
    previewGridLayout->removeWidget(tile);
    previewGridLayout->addWidget(tile, row, col);
    previewTileGridPos[sensor_name] = QPoint(row, col);
    QTimer::singleShot(0, &window, [&]() { syncSenseWithPreviews(); });   // once per batch of tiles
  };

  reattachPreviewTile = [&](const QString &sensor_name) {
    QGroupBox *tile = previewTiles.value(sensor_name, nullptr);
    if (!tile || !tile->isWindow()) return;
    const QPoint slot = findFirstFreePreviewCell(sensor_name.startsWith(QLatin1String("Ego ")));
    if (slot.x() < 0 || slot.y() < 0) return;   // grid full: it stays in its own window
    detachedPreviewWindows.erase(std::remove(detachedPreviewWindows.begin(), detachedPreviewWindows.end(), tile),
                                 detachedPreviewWindows.end());
    tile->hide();
    tile->setWindowFlag(Qt::Window, false);
    tile->setParent(previewGridHost);
    tile->setMinimumWidth(0);
    for (QPushButton *b : tile->findChildren<QPushButton *>())
      if (b->text() == QLatin1String("Re-attach")) { b->setText(QStringLiteral("Detach")); b->setMaximumWidth(70); }
    placePreviewTileAt(sensor_name, slot.x(), slot.y());
    if (!previewTileOrder.contains(sensor_name)) previewTileOrder << sensor_name;
    if (previewAutoLayout) relayoutPreviewTiles();
    tile->show();
    previewDock->show();
    previewDock->raise();
  };

  addPreviewTileByName = [&](const QString &sensor_name) {
    if (previewTiles.contains(sensor_name)) return;
    const QPoint slot = findFirstFreePreviewCell(sensor_name.startsWith(QLatin1String("Ego ")));
    if (slot.x() < 0 || slot.y() < 0) {
      QMessageBox::warning(&window, "Preview limit",
        QString("Maximum %1 preview tiles reached.").arg(kPreviewMaxTiles));
      return;
    }
    placePreviewTileAt(sensor_name, slot.x(), slot.y());
    if (!previewTileOrder.contains(sensor_name)) {
      previewTileOrder << sensor_name;
    }
    if (previewAutoLayout) relayoutPreviewTiles();
    // Keep the Interfaces tab in sync: auto-check the matching sensor checkbox.
    auto doCheckSync = [&]() {
      for (auto *vec : {&cameraChecks, &radarChecks, &lidarChecks,
                        &navChecks, &gtChecks, &sonarChecks}) {
        for (QCheckBox *cb : *vec) {
          if (cb && cb->property("sensor_name").toString() == sensor_name) {
            cb->setChecked(true);
            return;
          }
        }
      }
    };
    doCheckSync();
    // Resize the floating window to exactly fit the new content.
    QTimer::singleShot(0, previewDock, [previewDock]() { previewDock->adjustSize(); });
  };

  auto clearPreviewLayout = [&](bool stopStreams) {
    if (stopStreams) {
      stopAllPreviews();
    }
    for (QWidget *w : detachedPreviewWindows) {
      if (w) w->deleteLater();   // close() would put a detached tile back into the grid
    }
    detachedPreviewWindows.clear();
    while (QLayoutItem *item = previewGridLayout->takeAt(0)) {
      if (QWidget *w = item->widget()) w->deleteLater();
      delete item;
    }
    previewTiles.clear();
    previewImageSinks.clear();
    previewTextSinks.clear();
    previewFpsLabels.clear();
    previewTsLabels.clear();
    previewBandwidthLabels.clear();
    previewOptimizationLabels.clear();
    previewLastFrameMs.clear();
    previewFpsEma.clear();
    previewBandwidthMbps.clear();
    previewBandwidthBytes.clear();
    previewBandwidthWindowStartMs.clear();
    previewOptimizedLowBw.clear();
    netPreviewMbpsByName.clear();
    previewTileGridPos.clear();
    previewTileOrder.clear();
    previewAutoLayout = true;
    previewEmptyTileSeq = 1;
  };

  auto addEmptyPreviewSlot = [&]() {
    QString slotName;
    do {
      slotName = QStringLiteral("Empty Slot %1").arg(previewEmptyTileSeq++);
    } while (previewTiles.contains(slotName));
    addPreviewTileByName(slotName);
    previewDock->show();
    previewDock->raise();
  };

  auto applyBevFisheyeCrossPreset = [&]() {
    clearPreviewLayout(true);
    previewAutoLayout = false;

    const QString bev = QStringLiteral("Ego Bird Eye");
    const QString fFront = QStringLiteral("Fisheye Front");
    const QString fRear = QStringLiteral("Fisheye Rear");
    const QString fLeft = QStringLiteral("Fisheye Left");
    const QString fRight = QStringLiteral("Fisheye Right");

    previewTileOrder << bev << fFront << fRear << fLeft << fRight;
    placePreviewTileAt(bev, 2, 1);
    placePreviewTileAt(fFront, 1, 1);
    placePreviewTileAt(fRear, 3, 1);
    placePreviewTileAt(fLeft, 2, 0);
    placePreviewTileAt(fRight, 2, 2);

    previewDock->show();
    previewDock->raise();
    previewDock->activateWindow();

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    const QStringList names = { bev, fFront, fRear, fLeft, fRight };
    int spawnIdx = 0;
    for (const QString &name : names) {
      QTimer::singleShot(spawnIdx * 350, &window, [&, name]() {
        startSensorPreview(name);
      });
      ++spawnIdx;
    }
#else
    const QStringList names = { bev, fFront, fRear, fLeft, fRight };
    for (const QString &name : names) {
      if (QLabel *sink = previewImageSinks.value(name, nullptr)) {
        sink->setText("LibCarla unavailable\\nin this build");
      }
    }
#endif
  };

  auto applyBevCabinSixCamPreset = [&]() {
    clearPreviewLayout(true);
    previewAutoLayout = false;

    const QString bev = QStringLiteral("Ego Bird Eye");
    const QString front = QStringLiteral("Fisheye Front");
    const QString left = QStringLiteral("Fisheye Left");
    const QString cabin = QStringLiteral("Camera Cabin");
    const QString right = QStringLiteral("Fisheye Right");
    const QString rear = QStringLiteral("Fisheye Rear");

    // Sketch layout:
    // row0: [BEV spans 3 cols]
    // row1: [Front centered]
    // row2: [Left | Cabin | Right]
    // row3: [Rear centered]
    previewTileOrder << bev << front << left << cabin << right << rear;
    placePreviewTileAt(bev, 0, 0);
    if (QGroupBox *bevTile = previewTiles.value(bev, nullptr)) {
      previewGridLayout->removeWidget(bevTile);
      previewGridLayout->addWidget(bevTile, 0, 0, 1, 3);
      previewTileGridPos[bev] = QPoint(0, 0);
    }
    placePreviewTileAt(front, 1, 1);
    placePreviewTileAt(left, 2, 0);
    placePreviewTileAt(cabin, 2, 1);
    placePreviewTileAt(right, 2, 2);
    placePreviewTileAt(rear, 3, 1);

    previewDock->show();
    previewDock->raise();
    previewDock->activateWindow();

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    const QStringList names = { bev, front, left, cabin, right, rear };
    int spawnIdx = 0;
    for (const QString &name : names) {
      QTimer::singleShot(spawnIdx * 350, &window, [&, name]() {
        startSensorPreview(name);
      });
      ++spawnIdx;
    }
#else
    const QStringList names = { bev, front, left, cabin, right, rear };
    for (const QString &name : names) {
      if (QLabel *sink = previewImageSinks.value(name, nullptr)) {
        sink->setText("LibCarla unavailable\\nin this build");
      }
    }
#endif
  };

  auto selectedAllSensors = [&]() -> QStringList {
    QStringList selected;
    auto collectChecked = [&](const std::vector<QCheckBox *> &checks) {
      for (QCheckBox *check : checks) {
        // Note: checkbox text is cleared (setText("")) so the sensor name
        // is stored in the "sensor_name" property instead.
        if (check && check->isChecked()) {
          const QString sn = check->property("sensor_name").toString();
          if (!sn.isEmpty()) selected << sn;
        }
      }
    };
    collectChecked(cameraChecks);
    collectChecked(radarChecks);
    collectChecked(lidarChecks);
    collectChecked(navChecks);
    collectChecked(gtChecks);
    collectChecked(sonarChecks);
    selected.removeDuplicates();
    return selected;
  };

  QObject::connect(previewSensorsBtn, &QPushButton::clicked, &window, [&]() {
    QStringList selectedSensors = selectedAllSensors();
    for (const QString &sensor_name : selectedSensors) {
      addPreviewTileByName(sensor_name);
    }
    if (!selectedSensors.isEmpty()) {
      previewDock->show();
      previewDock->raise();
    }

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    // Stagger spawns by 350 ms each: CARLA 0.10.0 needs at least one game-tick
    // between SpawnActor calls; spawning 16+ sensors simultaneously causes all
    // but the first to fail with std::exception.
    {
      int spawnIdx = 0;
      for (const QString &sensor_name : selectedSensors) {
        if (activePreviewSensors.contains(sensor_name)) continue;
        QTimer::singleShot(spawnIdx * 350, &window, [&, sensor_name]() {
          startSensorPreview(sensor_name);
        });
        ++spawnIdx;
      }
    }
#else
    for (const QString &sensor_name : selectedSensors) {
      if (QLabel *sink = previewImageSinks.value(sensor_name, nullptr)) {
        sink->setText("LibCarla unavailable\nin this build");
      }
      if (QPlainTextEdit *sink = previewTextSinks.value(sensor_name, nullptr)) {
        sink->setPlainText("LibCarla integration unavailable in this build");
      }
    }
#endif
  });

  auto openFisheyePreviews = [&]() {
    const QStringList fisheyeTiles = {
      QStringLiteral("Fisheye Front"),
      QStringLiteral("Fisheye Rear"),
      QStringLiteral("Fisheye Left"),
      QStringLiteral("Fisheye Right")
    };

    for (const QString &name : fisheyeTiles) {
      addPreviewTileByName(name);
    }
    previewDock->show();
    previewDock->raise();
    previewDock->activateWindow();

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    for (const QString &name : fisheyeTiles) {
      startSensorPreview(name);
    }
#else
    for (const QString &name : fisheyeTiles) {
      if (QLabel *sink = previewImageSinks.value(name, nullptr)) {
        sink->setText("LibCarla unavailable\nin this build");
      }
    }
#endif
  };

  auto openEgoPreviews = [&]() {
    const QStringList egoTiles = {
      QStringLiteral("Ego Driver"),
      QStringLiteral("Ego Chase"),
      QStringLiteral("Ego Cockpit"),
      QStringLiteral("Ego Bird Eye")
    };
    for (const QString &name : egoTiles) {
      addPreviewTileByName(name);
    }
    previewDock->show();
    previewDock->raise();
    previewDock->activateWindow();

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    // Stagger ego camera spawns by 350 ms each.
    {
      int spawnIdx = 0;
      for (const QString &name : egoTiles) {
        if (activePreviewSensors.contains(name)) continue;
        QTimer::singleShot(spawnIdx * 350, &window, [&, name]() {
          startSensorPreview(name);
        });
        ++spawnIdx;
      }
    }
#else
    for (const QString &name : egoTiles) {
      if (QLabel *sink = previewImageSinks.value(name, nullptr)) {
        sink->setText("LibCarla unavailable\nin this build");
      }
    }
#endif
  };

  openDriverPreviewInGrid = [&](const QString &mode) {
    QString tileName;
    if (mode == "FPV") {
      tileName = QStringLiteral("Ego Driver");
    } else if (mode == "CPV") {
      tileName = QStringLiteral("Ego Cockpit");
    } else if (mode == "BEV") {
      tileName = QStringLiteral("Ego Bird Eye");
    } else {
      tileName = QStringLiteral("Ego Chase");
    }

    // The view opens inside the home tab's box (no preview tile, no pop-out); picking another view
    // replaces the camera, so only one ego view streams at a time.
    if (!homeViewSensor.isEmpty() && homeViewSensor != tileName) {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
      auto it = activePreviewSensors.find(homeViewSensor);
      if (it != activePreviewSensors.end()) {
        try { if (it.value()) { it.value()->Stop(); it.value()->Destroy(); } } catch (...) {}
        activePreviewSensors.erase(it);
      }
      pendingPreviewSensors.removeAll(homeViewSensor);
#endif
      previewImageSinks.remove(homeViewSensor);
    }
    homeViewSensor = tileName;
    previewImageSinks[tileName] = homeViewLabel;
    homeViewLabel->setPixmap(QPixmap());
    homeViewLabel->setText(QStringLiteral("Waiting for the ego vehicle…"));
    homeViewStack->setCurrentWidget(homeViewLabel);
    integrationsGroup->setTitle(QString());   // the view itself, no title above it

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    startSensorPreview(tileName);
#else
    homeViewLabel->setText("LibCarla unavailable\nin this build");
#endif
  };

  closeHomeView = [&]() {
    if (homeViewSensor.isEmpty()) return;
    previewImageSinks.remove(homeViewSensor);
    homeViewSensor.clear();
    homeViewLabel->setPixmap(QPixmap());
    homeViewStack->setCurrentIndex(0);
    integrationsGroup->setTitle(QString());
    viewBtnGroup->setExclusive(false);   // an exclusive group never lets every button go unchecked
    for (QPushButton *b : {fpvBtn, tpvBtn, cpvBtn, bevBtn}) {
      QSignalBlocker block(b);
      b->setChecked(false);
    }
    viewBtnGroup->setExclusive(true);
  };

  QObject::connect(applySensorsBtn, &QPushButton::clicked, &window, [&]() {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    const QString host = targetHost->text().trimmed().isEmpty()
                          ? QStringLiteral("localhost")
                          : targetHost->text().trimmed();
    const int port = portSpin->value();
    std::shared_ptr<cc::Client> c;
    try {
      c = std::make_shared<cc::Client>(host.toStdString(), static_cast<uint16_t>(port));
      c->SetTimeout(std::chrono::seconds(8));
      (void)c->GetClientVersion();
    } catch (...) {
      QMessageBox::warning(&window, "CARLA unreachable",
        QString("Couldn't connect to %1:%2 - is the sim up?").arg(host).arg(port));
      return;
    }

    auto world = c->GetWorld();
    auto actorList = world.GetActors();
    auto vehicleList = actorList ? actorList->Filter("vehicle.*") : nullptr;
    carla::SharedPtr<cc::Actor> hero;
    if (vehicleList) {
      for (auto a : *vehicleList) {
        if (!a) continue;
        for (const auto &attr : a->GetAttributes()) {
          if (attr.GetId() == "role_name" && attr.GetValue() == "hero") { hero = a; break; }
        }
        if (hero) break;
      }
      if (!hero && !vehicleList->empty()) hero = (*vehicleList)[0];
    }
    if (!hero) {
      QMessageBox::warning(&window, "No hero vehicle",
        "Spawn a hero vehicle first (Home tab → START).");
      return;
    }

    for (auto &a : appliedSensorActors) {
      try { if (a) a->Destroy(); } catch (...) {}
    }
    appliedSensorActors.clear();

    auto bps = world.GetBlueprintLibrary();
    if (!bps) {
      QMessageBox::warning(&window, "No blueprints", "Blueprint library unavailable.");
      return;
    }

    int totalSpawned = 0, totalRequested = 0;

    auto applyCategory = [&](std::vector<QCheckBox *> &checks,
                              std::vector<int> &counts) {
      for (size_t i = 0; i < checks.size(); ++i) {
        if (!checks[i] || !checks[i]->isChecked()) continue;
        if (counts[i] <= 0) continue;
        const QString name = checks[i]->property("sensor_name").toString();
        if (name.isEmpty()) continue;

        // Directional sensors expand to N named instances.
        const QStringList dirs = kDirectionalSensors.value(name);
        const int spawnCount = dirs.isEmpty() ? counts[i] : std::min(counts[i], static_cast<int>(dirs.size()));

        for (int k = 0; k < spawnCount; ++k) {
          // For directional sensors use the kth direction name; else use the base name.
          const QString spawnName = (!dirs.isEmpty() && k < dirs.size()) ? dirs[k] : name;
          const auto descIt = kSensorCatalog.find(spawnName);
          if (descIt == kSensorCatalog.end()) continue;
          const SensorDescriptor &desc = descIt.value();
          const auto *bp = bps->Find(desc.blueprintId.toStdString());
          if (!bp) continue;

          // Use the per-instance mount (set by + button handler) or directional preset.
          SensorMountConfig mount;
          if (!dirs.isEmpty()) {
            mount = directionalMountFor(spawnName);
          } else {
            mount = getOrCreateSensorMount(sensor_mount_key(name, k + 1));
          }
          const cg::Location loc = mountInActorFrame(mount.framePreset, mount.tx, mount.ty, mount.tz);
          cg::Rotation rot(static_cast<float>(mount.ry), static_cast<float>(mount.rz), static_cast<float>(mount.rx));
          cg::Transform tr(loc, rot);

          auto bpCopy = *bp;
          if (isCameraSensorName(spawnName)) {
            const CameraOptics o = cameraOpticsByName.value(spawnName,
                cameraOpticsByName.value(name, CameraOptics{}));
            applyCameraOptics(bpCopy, o, true);
          }
          ++totalRequested;
          auto actor = world.TrySpawnActor(bpCopy, tr, hero.get());
          if (actor) {
            appliedSensorActors.push_back(actor);
            ++totalSpawned;
          }
        }
      }
    };
    applyCategory(cameraChecks,    cameraSensorCounts);
    applyCategory(radarChecks,     radarSensorCounts);
    applyCategory(lidarChecks,     lidarSensorCounts);
    applyCategory(navChecks,       navSensorCounts);
    applyCategory(gtChecks,        gtSensorCounts);

    QMessageBox::information(&window, "Sensors applied",
      QString("Spawned %1 / %2 sensors attached to hero.").arg(totalSpawned).arg(totalRequested));
#else
    QMessageBox::warning(&window, "LibCarla not linked", "This build cannot reach CARLA.");
#endif
  });

  auto walkSensors = [&](std::function<void(const QString &, bool, int)> cb) {
    auto walk = [&](std::vector<QCheckBox *> &checks, std::vector<int> &counts) {
      for (size_t i = 0; i < checks.size(); ++i) {
        if (!checks[i]) continue;
        cb(checks[i]->text(), checks[i]->isChecked(), counts[i]);
      }
    };
    walk(cameraChecks, cameraSensorCounts);
    walk(radarChecks,  radarSensorCounts);
    walk(lidarChecks,  lidarSensorCounts);
    walk(navChecks,    navSensorCounts);
    walk(gtChecks,     gtSensorCounts);
  };

  QObject::connect(saveLayoutBtn, &QPushButton::clicked, &window, [&, walkSensors]() {
    const QString dir = QDir::homePath() + "/.carla-studio/sensor_layouts";
    QDir().mkpath(dir);
    const QString path = QFileDialog::getSaveFileName(&window, "Save sensor layout",
      dir + "/layout.json", "Sensor JSON (*.json)");
    if (path.isEmpty()) return;
    QJsonObject root;
    root["version"] = 1;
    QJsonArray sensors;
    walkSensors([&](const QString &name, bool enabled, int count) {
      QJsonObject e;
      e["name"] = name;
      e["enabled"] = enabled;
      e["count"] = count;
      const SensorMountConfig m = getOrCreateSensorMount(name);
      QJsonObject mo;
      mo["frame"] = m.framePreset;
      mo["x"] = m.tx; mo["y"] = m.ty; mo["z"] = m.tz;
      mo["roll"] = m.rx; mo["pitch"] = m.ry; mo["yaw"] = m.rz;
      e["mount"] = mo;
      if (isCameraSensorName(name)) {
        const CameraOptics o = cameraOpticsByName.value(name, CameraOptics{});
        QJsonObject oo;
        oo["preset"] = o.preset;
        oo["image_size_x"] = o.imgW;
        oo["image_size_y"] = o.imgH;
        oo["fov"] = o.fov;
        oo["lens_k"] = o.lensK;
        oo["lens_kcube"] = o.lensKcube;
        oo["lens_x_size"] = o.lensXSize;
        oo["lens_y_size"] = o.lensYSize;
        oo["lens_circle_falloff"] = o.lensCircleFalloff;
        oo["lens_circle_multiplier"] = o.lensCircleMultiplier;
        oo["chromatic_aberration_intensity"] = o.chromaticAberration;
        oo["sensor_preset_id"] = o.sensorPresetId;
        oo["post_process_profile"] = o.profile;
        oo["sensor_tick"] = o.sensorTick;
        e["optics"] = oo;
      }
      sensors.append(e);
    });
    root["sensors"] = sensors;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
      QMessageBox::warning(&window, "Save failed", "Cannot write " + path);
      return;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    QMessageBox::information(&window, "Saved", "Layout saved to:\n" + path);
  });

  QObject::connect(loadLayoutBtn, &QPushButton::clicked, &window, [&]() {
    const QString dir = QDir::homePath() + "/.carla-studio/sensor_layouts";
    const QString path = QFileDialog::getOpenFileName(&window, "Load sensor layout",
      dir, "Sensor JSON (*.json)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
      QMessageBox::warning(&window, "Load failed", "Cannot read " + path);
      return;
    }
    QJsonParseError err;
    const auto doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
      QMessageBox::warning(&window, "Load failed", "Invalid JSON: " + err.errorString());
      return;
    }
    const auto sensors = doc.object().value("sensors").toArray();
    QMap<QString, QJsonObject> byName;
    for (const auto &v : sensors) byName.insert(v.toObject().value("name").toString(), v.toObject());
    auto restore = [&](std::vector<QCheckBox *> &checks,
                        std::vector<int> &counts,
                        std::vector<QLabel *> &countLabels) {
      for (size_t i = 0; i < checks.size(); ++i) {
        if (!checks[i]) continue;
        const QJsonObject e = byName.value(checks[i]->text());
        if (e.isEmpty()) continue;
        checks[i]->setChecked(e.value("enabled").toBool());
        counts[i] = e.value("count").toInt(0);
        if (countLabels[i]) countLabels[i]->setText(QString("x%1").arg(counts[i]));
        const auto mo = e.value("mount").toObject();
        if (!mo.isEmpty()) {
          SensorMountConfig m;
          m.framePreset = mo.value("frame").toString("Rear Baselink");
          m.tx = mo.value("x").toDouble();
          m.ty = mo.value("y").toDouble();
          m.tz = mo.value("z").toDouble();
          m.rx = mo.value("roll").toDouble();
          m.ry = mo.value("pitch").toDouble();
          m.rz = mo.value("yaw").toDouble();
          sensor_mount_configs[checks[i]->text()] = m;
        }
        const auto oo = e.value("optics").toObject();
        if (!oo.isEmpty()) {
          CameraOptics o;
          o.preset = oo.value("preset").toString("(Default rectilinear)");
          o.imgW = oo.value("image_size_x").toInt(800);
          o.imgH = oo.value("image_size_y").toInt(450);
          o.fov = oo.value("fov").toDouble(90.0);
          o.lensK = oo.value("lens_k").toDouble();
          o.lensKcube = oo.value("lens_kcube").toDouble();
          o.lensXSize = oo.value("lens_x_size").toDouble(0.08);
          o.lensYSize = oo.value("lens_y_size").toDouble(0.08);
          o.lensCircleFalloff = oo.value("lens_circle_falloff").toDouble(5.0);
          o.lensCircleMultiplier = oo.value("lens_circle_multiplier").toDouble(1.0);
          o.chromaticAberration = oo.value("chromatic_aberration_intensity").toDouble();
          o.sensorPresetId = oo.value("sensor_preset_id").toString();
          o.profile = oo.value("post_process_profile").toString();
          o.sensorTick = oo.value("sensor_tick").toDouble();
          cameraOpticsByName[checks[i]->text()] = o;
        }
      }
    };
    restore(cameraChecks, cameraSensorCounts, cameraSensorCountLabels);
    restore(radarChecks,  radarSensorCounts,  radarSensorCountLabels);
    restore(lidarChecks,  lidarSensorCounts,  lidarSensorCountLabels);
    restore(navChecks,    navSensorCounts,    navSensorCountLabels);
    restore(gtChecks,     gtSensorCounts,     gtSensorCountLabels);
    saveSensorMountConfigs();
    QMessageBox::information(&window, "Loaded", "Layout loaded from:\n" + path);
  });

  QObject::connect(exportYamlBtn, &QPushButton::clicked, &window, [&, walkSensors]() {
    const QString path = QFileDialog::getSaveFileName(&window,
      "Export sensors as Scenario Runner YAML",
      QDir::homePath() + "/sensors.yaml", "YAML (*.yaml *.yml)");
    if (path.isEmpty()) return;
    QString out;
    out += "# Generated by CARLA Studio - sensors block for Scenario Runner.\n";
    out += "sensors:\n";
    int instance_counter = 0;
    walkSensors([&](const QString &name, bool enabled, int count) {
      if (!enabled || count <= 0) return;
      const auto descIt = kSensorCatalog.find(name);
      if (descIt == kSensorCatalog.end()) return;
      const SensorDescriptor &desc = descIt.value();
      const SensorMountConfig m = getOrCreateSensorMount(name);
      const QString slug = QString(name).replace(' ', '_').replace('-', '_').toLower();
      for (int k = 0; k < count; ++k) {
        out += QString("  - id: %1_%2\n").arg(slug).arg(instance_counter++);
        out += QString("    type: %1\n").arg(desc.blueprintId);
        out += QString("    transform: { x: %1, y: %2, z: %3, roll: %4, pitch: %5, yaw: %6 }\n")
                 .arg(m.tx).arg(m.ty).arg(m.tz).arg(m.rx).arg(m.ry).arg(m.rz);
        if (isCameraSensorName(name)) {
          const CameraOptics o = cameraOpticsByName.value(name, CameraOptics{});
          out += QString("    image_size_x: %1\n").arg(o.imgW);
          out += QString("    image_size_y: %1\n").arg(o.imgH);
          out += QString("    fov: %1\n").arg(o.fov);
          out += QString("    lens_k: %1\n").arg(o.lensK);
          out += QString("    lens_kcube: %1\n").arg(o.lensKcube);
          if (o.sensorTick > 0.0) out += QString("    sensor_tick: %1\n").arg(o.sensorTick);
          if (!o.profile.isEmpty()) out += QString("    post_process_profile: %1\n").arg(o.profile);
        }
      }
    });
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
      QMessageBox::warning(&window, "Export failed", "Cannot write " + path);
      return;
    }
    f.write(out.toUtf8());
    QMessageBox::information(&window, "Exported", "YAML saved to:\n" + path);
  });

  QObject::connect(reattachPreviewBtn, &QPushButton::clicked, &window, [&]() {
    clearPreviewLayout(false);
  });

  QTimer *signalCleanupTimer = nullptr;
  bool exitCleanupRan = false;
  auto cleanupStudioLaunchedProcesses = [&]() {
    if (exitCleanupRan) {
      return;
    }
    exitCleanupRan = true;
    studioShuttingDown = true;

    if (signalCleanupTimer) {
      signalCleanupTimer->stop();
    }

    setSimulationStatus("Shutdown cleanup in progress...");

    // Proactively stop child QProcess instances so their finish signals don't
    // race with teardown of captured UI state.
    const auto childProcs = window.findChildren<QProcess *>();
    for (QProcess *proc : childProcs) {
      if (!proc) continue;
      proc->disconnect();
      if (proc->state() == QProcess::NotRunning) continue;
      proc->terminate();
      if (!proc->waitForFinished(150)) {
        proc->kill();
        proc->waitForFinished(150);
      }
    }

    stopInAppDriver();
    stopAllPreviews();

    QList<qint64> launchedPids;
    for (qint64 pid : trackedCarlaPids)
      if (studioStartedPids.contains(pid)) launchedPids.append(pid);
    for (qint64 pid : launchedPids) {
      if (pid > 0) {
        QProcess::execute("/bin/bash", QStringList() << "-lc" << QString("kill -TERM %1 2>/dev/null || true").arg(pid));
      }
    }

    QProcess::execute("/bin/bash", QStringList() << "-lc" << "sleep 1");

    for (qint64 pid : launchedPids) {
      if (pid > 0) {
        QProcess::execute("/bin/bash", QStringList() << "-lc" << QString("kill -0 %1 2>/dev/null && kill -KILL %1 2>/dev/null || true").arg(pid));
      }
    }

    trackedCarlaPids.clear();
    refreshRememberedPidList();
  };

  signalCleanupTimer = new QTimer(&window);
  signalCleanupTimer->setInterval(100);
  QObject::connect(signalCleanupTimer, &QTimer::timeout, &window, [&]() {
    if (g_shutdownSignalRequested == 0) {
      return;
    }
    cleanupStudioLaunchedProcesses();
    app.quit();
  });
  signalCleanupTimer->start();

  QObject::connect(&app, &QApplication::aboutToQuit, &window, [&]() {
    cleanupStudioLaunchedProcesses();
  });

  QWidget *w3 = new QWidget();
  QVBoxLayout *w3Outer = new QVBoxLayout(w3);
  w3Outer->setContentsMargins(0, 0, 0, 0);
  QScrollArea *w3Scroll = new QScrollArea();
  w3Scroll->setWidgetResizable(true);
  w3Scroll->setFrameShape(QFrame::NoFrame);
  QWidget *w3Inner = new QWidget();
  w3Scroll->setWidget(w3Inner);
  w3Outer->addWidget(w3Scroll);
  QVBoxLayout *l3 = new QVBoxLayout(w3Inner);
  l3->setContentsMargins(10, 10, 10, 10);
  l3->setSpacing(8);

  QLabel *scenarioIntro = new QLabel(
    "Build, save and run CARLA scenarios. Buttons prefixed with <b>⚡</b> "
    "need a reachable CARLA server (Endpoint on the Home tab).");
  scenarioIntro->setWordWrap(true);
  scenarioIntro->setTextFormat(Qt::RichText);
  l3->addWidget(scenarioIntro);

  QPlainTextEdit *scenarioLog = new QPlainTextEdit();
  scenarioLog->setReadOnly(true);
  scenarioLog->setMaximumBlockCount(500);
  scenarioLog->setPlaceholderText("Scenario builder log will appear here.");
  {
    const QFontMetrics fm(scenarioLog->font());
    scenarioLog->setMaximumHeight(fm.lineSpacing() * 2 + 14);
  }

  auto scenarioLogLine = [scenarioLog](const QString &s) {
    scenarioLog->appendPlainText(s);
  };

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  auto scenarioConnectClient = [&]() -> std::shared_ptr<cc::Client> {
    const QString host = targetHost->text().trimmed().isEmpty()
                           ? QStringLiteral("localhost")
                           : targetHost->text().trimmed();
    const int port = portSpin->value();
    try {
      auto c = std::make_shared<cc::Client>(host.toStdString(),
                                             static_cast<uint16_t>(port));
      c->SetTimeout(std::chrono::seconds(5));
      (void)c->GetClientVersion();
      return c;
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ CARLA unreachable at %1:%2 - %3")
                        .arg(host).arg(port).arg(e.what()));
    } catch (...) {
      scenarioLogLine(QString("✗ CARLA unreachable at %1:%2").arg(host).arg(port));
    }
    return nullptr;
  };
#endif

  QGroupBox *mapGroup = new QGroupBox("Map Browser");
  QVBoxLayout *mapLayout = new QVBoxLayout();
  QHBoxLayout *mapRow1 = new QHBoxLayout();
  QComboBox *mapCombo = new QComboBox();
  mapCombo->addItem("(press Refresh to query sim)");
  mapCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  mapCombo->setMinimumContentsLength(20);
  QPushButton *mapRefreshBtn = new QPushButton("⚡ ⟳ Refresh");
  simRequiredButtons.push_back(mapRefreshBtn);
  mapRefreshBtn->setToolTip("Query the running CARLA for installed maps.");
  mapRow1->addWidget(mapCombo, 1);
  mapRow1->addWidget(mapRefreshBtn);
  mapLayout->addLayout(mapRow1);

  QHBoxLayout *mapRow2 = new QHBoxLayout();
  QPushButton *mapLoadBtn = new QPushButton("⚡ Load");
  simRequiredButtons.push_back(mapLoadBtn);
  mapLoadBtn->setToolTip("Load the selected map into the running CARLA.");
  QPushButton *mapReloadBtn = new QPushButton("⚡ Reload");
  simRequiredButtons.push_back(mapReloadBtn);
  mapReloadBtn->setToolTip("Reload the current world (drops all actors).");
  QPushButton *mapInstallBtn = new QPushButton("Install more…");
  mapInstallBtn->setToolTip("Open the AdditionalMaps installer dialog.");
  mapRow2->addWidget(mapLoadBtn);
  mapRow2->addWidget(mapReloadBtn);
  mapRow2->addWidget(mapInstallBtn);
  mapLayout->addLayout(mapRow2);
  mapGroup->setLayout(mapLayout);

  QGroupBox *xodrGroup = new QGroupBox("OpenDRIVE Tools (XODR + OSM)");
  QVBoxLayout *xodrLayout = new QVBoxLayout();
  QHBoxLayout *xodrPathRow = new QHBoxLayout();
  xodrPathRow->addWidget(new QLabel("File:"));
  QLineEdit *xodrPath = new QLineEdit();
  xodrPath->setPlaceholderText("/path/to/map.xodr");
  QPushButton *xodrBrowseBtn = new QPushButton("Browse…");
  xodrPathRow->addWidget(xodrPath, 1);
  xodrPathRow->addWidget(xodrBrowseBtn);
  xodrLayout->addLayout(xodrPathRow);

  QHBoxLayout *xodrBtnRow = new QHBoxLayout();
  QPushButton *xodrValidateBtn = new QPushButton("Validate");
  xodrValidateBtn->setToolTip("Offline XML validation of the OpenDRIVE file.");
  QPushButton *xodrImportBtn = new QPushButton("⚡ Import");
  simRequiredButtons.push_back(xodrImportBtn);
  xodrImportBtn->setToolTip("Load this XODR into the running CARLA as a "
                              "standalone-OpenDRIVE world.");
  QPushButton *xodrExportBtn = new QPushButton("⚡ Export");
  simRequiredButtons.push_back(xodrExportBtn);
  xodrExportBtn->setToolTip("Save the running world's XODR to disk.");
  xodrBtnRow->addWidget(xodrValidateBtn);
  xodrBtnRow->addWidget(xodrImportBtn);
  xodrBtnRow->addWidget(xodrExportBtn);
  xodrLayout->addLayout(xodrBtnRow);

  QHBoxLayout *osmRow = new QHBoxLayout();
  osmRow->addWidget(new QLabel("OSM →"));
  QLineEdit *osmPath = new QLineEdit();
  osmPath->setPlaceholderText("/path/to/area.osm  (Convert via Python carla.Osm2Odr)");
  QPushButton *osmBrowseBtn  = new QPushButton("Browse…");
  QPushButton *osmConvertBtn = new QPushButton("Convert → XODR");
  osmConvertBtn->setToolTip(
    "Run Python carla.Osm2Odr.convert() on the selected OSM file.\n"
    "Requires the carla module to be importable from python3 - set\n"
    "PYTHONPATH to your CARLA PythonAPI dist/ directory if it's not\n"
    "system-installed. Health Check's PythonAPI row covers this.");
  osmRow->addWidget(osmPath, 1);
  osmRow->addWidget(osmBrowseBtn);
  osmRow->addWidget(osmConvertBtn);
  xodrLayout->addLayout(osmRow);

  xodrGroup->setLayout(xodrLayout);

  QGroupBox *cfgGroup = new QGroupBox("Scenario Config");
  {
    QFormLayout *cfgForm = new QFormLayout();
    cfgForm->addRow("Vehicles to spawn:",   cfgVehicles);
    cfgForm->addRow("Pedestrians to spawn:", cfgPedestrians);
    cfgForm->addRow("Random seed:",         cfgSeed);
    cfgGroup->setLayout(cfgForm);
  }

  QGroupBox *fileGroup = new QGroupBox("Scenario File (save / load / apply)");
  QVBoxLayout *fileLayout = new QVBoxLayout();
  QHBoxLayout *nameRow = new QHBoxLayout();
  nameRow->addWidget(new QLabel("Name:"));
  QLineEdit *scenarioName = new QLineEdit();
  scenarioName->setPlaceholderText("my_scenario");
  nameRow->addWidget(scenarioName, 1);
  fileLayout->addLayout(nameRow);
  QHBoxLayout *fileBtnRow = new QHBoxLayout();
  QPushButton *scenSaveBtn = new QPushButton("Save JSON");
  QPushButton *scenLoadBtn = new QPushButton("Load JSON");
  QPushButton *scenApplyBtn = new QPushButton("⚡ Apply");
  simRequiredButtons.push_back(scenApplyBtn);
  scenApplyBtn->setToolTip("Apply weather + spawn the actor counts above to "
                            "the running CARLA.");
  fileBtnRow->addWidget(scenSaveBtn);
  fileBtnRow->addWidget(scenLoadBtn);
  fileBtnRow->addWidget(scenApplyBtn);
  fileLayout->addLayout(fileBtnRow);
  fileGroup->setLayout(fileLayout);

  QGroupBox *examplesGroup = new QGroupBox("Quickstart Examples");
  QVBoxLayout *examplesLayout = new QVBoxLayout();
  QLabel *examplesIntro = new QLabel(
    "One-click demos. The XODR examples ship inside the app and load via "
    "the Standalone-OpenDRIVE pipeline (no Unreal rebuild). The scenario "
    "example fills in the form fields above with a ready-to-Apply preset.");
  examplesIntro->setWordWrap(true);
  examplesIntro->setStyleSheet("color: #666; font-size: 11px;");
  examplesLayout->addWidget(examplesIntro);

  QHBoxLayout *examplesBtnRow = new QHBoxLayout();
  QPushButton *exFlatBtn   = new QPushButton("⚡ Flat XODR");
  simRequiredButtons.push_back(exFlatBtn);
  QPushButton *exRuralBtn  = new QPushButton("⚡ OSM rural");
  simRequiredButtons.push_back(exRuralBtn);
  QPushButton *exTown01Btn = new QPushButton("Town01 preset");
  exFlatBtn->setToolTip(
    "Load a 1 km straight OpenDRIVE road as a standalone world.");
  exRuralBtn->setToolTip(
    "Load a hand-crafted rural T-junction OpenDRIVE - emulates the "
    "carla.Osm2Odr.convert() pipeline that issue #9565 fixed for 0.9.16.");
  exTown01Btn->setToolTip(
    "Populate the Scenario File form with a ClearNoon Town01 + 30 vehicle / "
    "50 pedestrian preset. Click 'Apply to sim' afterwards to run it.");
  examplesBtnRow->addWidget(exFlatBtn);
  examplesBtnRow->addWidget(exRuralBtn);
  examplesBtnRow->addWidget(exTown01Btn);
  examplesLayout->addLayout(examplesBtnRow);
  examplesGroup->setLayout(examplesLayout);

  auto materializeBundledExample = [&, scenarioLogLine](const QString &resourcePath,
                                                         const QString &outName) -> QString {
    QFile in(resourcePath);
    if (!in.open(QIODevice::ReadOnly)) {
      scenarioLogLine(QString("✗ bundled resource missing: %1").arg(resourcePath));
      return {};
    }
    const QString dir = QDir::tempPath() + "/carla-studio-examples";
    QDir().mkpath(dir);
    const QString outPath = dir + "/" + outName;
    QFile out(outPath);
    if (!out.open(QIODevice::WriteOnly)) {
      scenarioLogLine("✗ cannot write " + outPath);
      return {};
    }
    out.write(in.readAll());
    return outPath;
  };

  auto loadBundledXodr = [&, materializeBundledExample, scenarioLogLine]
      (const QString &resourcePath, const QString &outName, const QString &friendly) {
    const QString diskPath = materializeBundledExample(resourcePath, outName);
    if (diskPath.isEmpty()) return;
    xodrPath->setText(diskPath);
    scenarioLogLine(QString("→ loaded bundled %1 → %2").arg(friendly, diskPath));
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    QFile f(diskPath);
    if (!f.open(QIODevice::ReadOnly)) {
      scenarioLogLine("✗ re-read failed: " + diskPath); return;
    }
    const QByteArray xml = f.readAll();
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      carla::rpc::OpendriveGenerationParameters params;
      c->GenerateOpenDriveWorld(xml.toStdString(), params);
      scenarioLogLine(QString("✓ %1 imported (%2 bytes)").arg(friendly).arg(xml.size()));
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ GenerateOpenDriveWorld failed: %1").arg(e.what()));
    }
#endif
  };

  QObject::connect(exFlatBtn, &QPushButton::clicked, &window, [&, loadBundledXodr]() {
    loadBundledXodr(":/maps/empty_flat.xodr", "empty_flat.xodr", "empty flat XODR");
  });

  QObject::connect(exRuralBtn, &QPushButton::clicked, &window, [&, loadBundledXodr]() {
    loadBundledXodr(":/maps/sample_osm_rural.xodr", "sample_osm_rural.xodr",
                    "OSM rural sample");
  });

  QObject::connect(exTown01Btn, &QPushButton::clicked, &window,
                    [&, scenarioLogLine]() {
    QFile in(":/maps/scenario_town01_demo.json");
    if (!in.open(QIODevice::ReadOnly)) {
      scenarioLogLine("✗ bundled scenario JSON missing");
      return;
    }
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(in.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
      scenarioLogLine("✗ bundled scenario JSON invalid: " + err.errorString());
      return;
    }
    const auto o = doc.object();
    scenarioName->setText(o.value("name").toString());
    const QString mapName = o.value("map").toString();
    if (!mapName.isEmpty()) {
      if (mapCombo->findText(mapName) < 0) mapCombo->insertItem(0, mapName);
      mapCombo->setCurrentText(mapName);
    }
    {
      const QString canonical = o.value("weather").toString("Default");
      const int idx = weatherCombo->findData(canonical);
      if (idx >= 0) weatherCombo->setCurrentIndex(idx);
    }
    cfgVehicles->setValue(o.value("vehicles").toInt(30));
    cfgPedestrians->setValue(o.value("pedestrians").toInt(50));
    cfgSeed->setValue(o.value("seed").toInt(42));
    scenarioLogLine("✓ Town01 demo populated - click 'Apply to sim' to run it");
  });

  QGroupBox *previewGroup = new QGroupBox("2D Map Preview");
  QVBoxLayout *previewLayout = new QVBoxLayout();
  QHBoxLayout *previewBtnRow = new QHBoxLayout();
  QPushButton *previewRefreshBtn = new QPushButton("⚡ ⟳ Render");
  simRequiredButtons.push_back(previewRefreshBtn);
  previewRefreshBtn->setToolTip("Fetch topology + spawn points from the "
                                  "running CARLA and render them.");
  QPushButton *previewPopoutBtn = new QPushButton("⇱ Pop out");
  previewPopoutBtn->setToolTip("Open the same scene in a resizable detached "
                                "window. The docked preview keeps updating "
                                "in sync (same QGraphicsScene).");
  QLabel *previewLegend = new QLabel(
    "<span style='color:#888'>● topology</span> &nbsp; "
    "<span style='color:#2FA66B'>● spawn points</span>");
  previewLegend->setTextFormat(Qt::RichText);
  previewBtnRow->addWidget(previewRefreshBtn);
  previewBtnRow->addWidget(previewPopoutBtn);
  previewBtnRow->addWidget(previewLegend, 1);
  previewLayout->addLayout(previewBtnRow);

  QGraphicsScene *previewScene = new QGraphicsScene(&window);
  QGraphicsView *preview_view = new QGraphicsView(previewScene);
  preview_view->setMaximumHeight(140);
  preview_view->setRenderHint(QPainter::Antialiasing);
  preview_view->setMinimumHeight(110);
  preview_view->setBackgroundBrush(QColor(245, 245, 247));
  preview_view->setDragMode(QGraphicsView::ScrollHandDrag);
  previewLayout->addWidget(preview_view);

  auto previewPopoutHolder = std::make_shared<QPointer<QDialog>>(nullptr);
  QObject::connect(previewPopoutBtn, &QPushButton::clicked, &window,
                    [&, previewPopoutHolder]() {
    if (previewPopoutHolder->isNull()) {
      auto *dlg = new QDialog(&window);
      dlg->setAttribute(Qt::WA_DeleteOnClose);
      dlg->setWindowTitle("CARLA Studio · Map Preview (popout)");
      dlg->resize(720, 600);
      auto *l = new QVBoxLayout(dlg);
      l->setContentsMargins(6, 6, 6, 6);
      auto *popoutView = new QGraphicsView(previewScene);
      popoutView->setRenderHint(QPainter::Antialiasing);
      popoutView->setBackgroundBrush(QColor(245, 245, 247));
      popoutView->setDragMode(QGraphicsView::ScrollHandDrag);
      l->addWidget(popoutView);
      const QRectF r = previewScene->sceneRect();
      if (!r.isEmpty()) popoutView->fitInView(r, Qt::KeepAspectRatio);
      *previewPopoutHolder = dlg;
    }
    previewPopoutHolder->data()->show();
    previewPopoutHolder->data()->raise();
    previewPopoutHolder->data()->activateWindow();
  });
  previewGroup->setLayout(previewLayout);

  l3->addWidget(examplesGroup);
  l3->addWidget(mapGroup);
  l3->addWidget(xodrGroup);
  l3->addWidget(previewGroup);
  l3->addWidget(cfgGroup);
  l3->addWidget(fileGroup);

  l3->addWidget(scenarioLog);
  l3->addStretch();

  QObject::connect(mapRefreshBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      auto maps = c->GetAvailableMaps();
      mapCombo->clear();
      for (const auto &m : maps) mapCombo->addItem(QString::fromStdString(m));
      scenarioLogLine(QString("✓ %1 maps available from sim").arg(maps.size()));
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ GetAvailableMaps failed: %1").arg(e.what()));
    }
#else
    scenarioLogLine("✗ LibCarla not linked in this build");
#endif
  });

  QObject::connect(mapLoadBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifndef CARLA_STUDIO_WITH_LIBCARLA
    Q_UNUSED(scenarioLogLine);
#else
    const QString m = mapCombo->currentText();
    if (m.isEmpty() || m.startsWith("(")) {
      scenarioLogLine("✗ select a map first (press Refresh)");
      return;
    }
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      c->LoadWorld(m.toStdString());
      scenarioLogLine(QString("✓ loaded %1").arg(m));
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ LoadWorld failed: %1").arg(e.what()));
    }
#endif
  });

  QObject::connect(mapReloadBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifndef CARLA_STUDIO_WITH_LIBCARLA
    Q_UNUSED(scenarioLogLine);
#else
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      c->ReloadWorld();
      scenarioLogLine("✓ world reloaded");
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ ReloadWorld failed: %1").arg(e.what()));
    }
#endif
  });

  QObject::connect(mapInstallBtn, &QPushButton::clicked, &window, [&]() {
    openInstallerDialog(InstallerMode::InstallAdditionalMaps);
  });

  QObject::connect(xodrBrowseBtn, &QPushButton::clicked, &window, [&]() {
    const QString f = QFileDialog::getOpenFileName(&window,
      "Select OpenDRIVE file", QDir::homePath(),
      "OpenDRIVE (*.xodr *.xml);;All files (*)");
    if (!f.isEmpty()) xodrPath->setText(f);
  });

  QObject::connect(xodrValidateBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
    const QString path = xodrPath->text().trimmed();
    if (path.isEmpty()) { scenarioLogLine("✗ no XODR file selected"); return; }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
      scenarioLogLine("✗ cannot read " + path); return;
    }
    QXmlStreamReader xml(&f);
    int roads = 0, junctions = 0;
    bool sawOpenDrive = false;
    while (!xml.atEnd()) {
      xml.readNext();
      if (!xml.isStartElement()) continue;
      const auto n = xml.name();
      if (n == QStringLiteral("OpenDRIVE")) sawOpenDrive = true;
      else if (n == QStringLiteral("road")) ++roads;
      else if (n == QStringLiteral("junction")) ++junctions;
    }
    if (xml.hasError()) {
      scenarioLogLine(QString("✗ XML error: %1").arg(xml.errorString()));
    } else if (!sawOpenDrive) {
      scenarioLogLine("✗ root element is not <OpenDRIVE>");
    } else {
      scenarioLogLine(QString("✓ valid OpenDRIVE: %1 roads, %2 junctions")
                        .arg(roads).arg(junctions));
    }
  });

  QObject::connect(xodrImportBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifndef CARLA_STUDIO_WITH_LIBCARLA
    Q_UNUSED(scenarioLogLine);
#else
    const QString path = xodrPath->text().trimmed();
    if (path.isEmpty()) { scenarioLogLine("✗ no XODR file selected"); return; }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
      scenarioLogLine("✗ cannot read " + path); return;
    }
    const QByteArray xml = f.readAll();
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      carla::rpc::OpendriveGenerationParameters params;
      c->GenerateOpenDriveWorld(xml.toStdString(), params);
      scenarioLogLine(QString("✓ imported %1 bytes of XODR as standalone world")
                        .arg(xml.size()));
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ GenerateOpenDriveWorld failed: %1").arg(e.what()));
    }
#endif
  });

  QObject::connect(xodrExportBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifndef CARLA_STUDIO_WITH_LIBCARLA
    Q_UNUSED(scenarioLogLine);
#else
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      auto world = c->GetWorld();
      auto m = world.GetMap();
      const std::string xml = m->GetOpenDrive();
      QString outPath = xodrPath->text().trimmed();
      if (outPath.isEmpty()) {
        outPath = QFileDialog::getSaveFileName(&window, "Export current world XODR",
          QDir::homePath() + "/carla-world.xodr", "OpenDRIVE (*.xodr)");
        if (outPath.isEmpty()) return;
        xodrPath->setText(outPath);
      }
      QFile out(outPath);
      if (!out.open(QIODevice::WriteOnly)) {
        scenarioLogLine("✗ cannot write " + outPath); return;
      }
      out.write(QByteArray::fromStdString(xml));
      scenarioLogLine(QString("✓ exported %1 bytes → %2").arg(xml.size()).arg(outPath));
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ export failed: %1").arg(e.what()));
    }
#endif
  });

  QObject::connect(osmBrowseBtn, &QPushButton::clicked, &window, [&]() {
    const QString f = QFileDialog::getOpenFileName(&window,
      "Select OpenStreetMap file", QDir::homePath(),
      "OpenStreetMap (*.osm *.xml *.osm.xml);;All files (*)");
    if (!f.isEmpty()) osmPath->setText(f);
  });

  QObject::connect(osmConvertBtn, &QPushButton::clicked, &window,
                    [&, scenarioLogLine]() {
    const QString inPath = osmPath->text().trimmed();
    if (inPath.isEmpty()) {
      scenarioLogLine("✗ no OSM file selected");
      return;
    }
    if (!QFileInfo(inPath).exists()) {
      scenarioLogLine("✗ OSM file not found: " + inPath);
      return;
    }
    const QString out_dir = QDir::tempPath() + "/carla-studio-osm";
    QDir().mkpath(out_dir);
    const QString outPath = out_dir + "/" + QFileInfo(inPath).baseName() + ".xodr";

    scenarioLogLine("→ Converting " + inPath + " via Python carla.Osm2Odr…");
    osmConvertBtn->setEnabled(false);

    static const char kProgram[] =
      "import sys\n"
      "try:\n"
      "    import carla\n"
      "except Exception as e:\n"
      "    sys.stderr.write('carla import failed: ' + repr(e) + '\\n')\n"
      "    sys.exit(2)\n"
      "with open(sys.argv[1], 'r') as f: osm = f.read()\n"
      "settings = carla.Osm2OdrSettings()\n"
      "settings.use_offsets = False\n"
      "settings.center_map = True\n"
      "xodr = carla.Osm2Odr.convert(osm, settings)\n"
      "with open(sys.argv[2], 'w') as f: f.write(xodr)\n"
      "print('OK ' + str(len(xodr)))\n";

    auto *py = new QProcess(&window);
    py->setProcessChannelMode(QProcess::SeparateChannels);
    {
      const QString activeDist = QSettings().value(
        QStringLiteral("python/active_dist")).toString();
      if (!activeDist.isEmpty()) {
        QProcessEnvironment penv = QProcessEnvironment::systemEnvironment();
        const QString existing = penv.value("PYTHONPATH");
        penv.insert("PYTHONPATH",
          existing.isEmpty() ? activeDist : (activeDist + ":" + existing));
        py->setProcessEnvironment(penv);
        scenarioLogLine("→ using PythonAPI dist: " + activeDist);
      }
    }
    QObject::connect(py,
      static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
      &window, [py, outPath, scenarioLogLine,
                xodrPathPtr = xodrPath, btn = osmConvertBtn]
                (int rc, QProcess::ExitStatus) {
        const QString stderrOut =
          QString::fromLocal8Bit(py->readAllStandardError()).trimmed();
        const QString stdoutOut =
          QString::fromLocal8Bit(py->readAllStandardOutput()).trimmed();
        py->deleteLater();
        btn->setEnabled(true);
        if (rc == 2) {
          scenarioLogLine(
            "✗ Python `import carla` failed. Set up the PythonAPI:\n"
            "    pip install carla              (recommended)\n"
            "  OR set PYTHONPATH to <CARLA_ROOT>/PythonAPI/carla/dist/<egg or wheel>\n"
            "  Health Check → PythonAPI row reports the dist/ location.");
          if (!stderrOut.isEmpty()) scenarioLogLine("  detail: " + stderrOut);
          return;
        }
        if (rc != 0) {
          scenarioLogLine(QString("✗ OSM conversion failed (rc=%1): %2")
                            .arg(rc).arg(stderrOut.isEmpty() ? stdoutOut : stderrOut));
          return;
        }
        scenarioLogLine(QString("✓ converted (%1) → %2").arg(stdoutOut, outPath));
        scenarioLogLine("→ XODR path set; click 'Import to sim' to load it.");
        xodrPathPtr->setText(outPath);
      });
    QObject::connect(py, &QProcess::errorOccurred, &window,
      [scenarioLogLine, btn = osmConvertBtn](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
          scenarioLogLine("✗ python3 not found on PATH - install Python 3 or set PATH.");
          btn->setEnabled(true);
        }
      });
    py->start("python3", QStringList() << "-c"
                << QString::fromLatin1(kProgram) << inPath << outPath);
  });

#ifdef CARLA_STUDIO_WITH_LIBCARLA
  auto weatherByName = [](const QString &name) -> carla::rpc::WeatherParameters {
    using W = carla::rpc::WeatherParameters;
    if (name == "Default")         return W::Default;
    if (name == "ClearNoon")       return W::ClearNoon;
    if (name == "CloudyNoon")      return W::CloudyNoon;
    if (name == "WetNoon")         return W::WetNoon;
    if (name == "WetCloudyNoon")   return W::WetCloudyNoon;
    if (name == "MidRainyNoon")    return W::MidRainyNoon;
    if (name == "HardRainNoon")    return W::HardRainNoon;
    if (name == "SoftRainNoon")    return W::SoftRainNoon;
    if (name == "ClearSunset")     return W::ClearSunset;
    if (name == "CloudySunset")    return W::CloudySunset;
    if (name == "WetSunset")       return W::WetSunset;
    if (name == "WetCloudySunset") return W::WetCloudySunset;
    if (name == "MidRainSunset")   return W::MidRainSunset;
    if (name == "HardRainSunset")  return W::HardRainSunset;
    if (name == "SoftRainSunset")  return W::SoftRainSunset;
    if (name == "ClearNight")      return W::ClearNight;
    if (name == "CloudyNight")     return W::CloudyNight;
    if (name == "WetNight")        return W::WetNight;
    if (name == "WetCloudyNight")  return W::WetCloudyNight;
    if (name == "SoftRainNight")   return W::SoftRainNight;
    return W::Default;
  };
#endif

  QObject::connect(scenSaveBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
    const QString name = scenarioName->text().trimmed().isEmpty()
                           ? QStringLiteral("scenario")
                           : scenarioName->text().trimmed();
    const QString dir = QDir::homePath() + "/.carla-studio/scenarios";
    QDir().mkpath(dir);
    const QString path = QFileDialog::getSaveFileName(&window, "Save scenario",
      dir + "/" + name + ".json", "Scenario JSON (*.json)");
    if (path.isEmpty()) return;
    QJsonObject obj;
    obj["name"]        = name;
    obj["map"]         = mapCombo->currentText();
    obj["weather"]     = weatherCombo->currentData().toString();
    obj["vehicles"]    = cfgVehicles->value();
    obj["pedestrians"] = cfgPedestrians->value();
    obj["seed"]        = cfgSeed->value();
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
      scenarioLogLine("✗ cannot write " + path); return;
    }
    f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    scenarioLogLine("✓ saved → " + path);
  });

  QObject::connect(scenLoadBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
    const QString dir = QDir::homePath() + "/.carla-studio/scenarios";
    const QString path = QFileDialog::getOpenFileName(&window, "Load scenario",
      dir, "Scenario JSON (*.json)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
      scenarioLogLine("✗ cannot read " + path); return;
    }
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
      scenarioLogLine("✗ invalid JSON: " + err.errorString()); return;
    }
    const auto o = doc.object();
    scenarioName->setText(o.value("name").toString());
    const QString mapName = o.value("map").toString();
    if (!mapName.isEmpty()) {
      if (mapCombo->findText(mapName) < 0) mapCombo->insertItem(0, mapName);
      mapCombo->setCurrentText(mapName);
    }
    {
      const QString canonical = o.value("weather").toString("Default");
      const int idx = weatherCombo->findData(canonical);
      if (idx >= 0) weatherCombo->setCurrentIndex(idx);
    }
    cfgVehicles->setValue(o.value("vehicles").toInt(30));
    cfgPedestrians->setValue(o.value("pedestrians").toInt(50));
    cfgSeed->setValue(o.value("seed").toInt(42));
    scenarioLogLine("✓ loaded ← " + path);
  });

  QObject::connect(scenApplyBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    auto c = scenarioConnectClient();
    if (!c) return;
    c->SetTimeout(std::chrono::seconds(15));
    try {
      auto world = c->GetWorld();

      const QString wname  = weatherCombo->currentData().toString();
      const QString wlabel = weatherCombo->currentText();
      world.SetWeather(weatherByName(wname));
      scenarioLogLine(QString("✓ weather applied: %1 (%2)").arg(wlabel, wname));

      const int wantVehicles = cfgVehicles->value();
      const int wantPedestrians = cfgPedestrians->value();
      const int seed = cfgSeed->value();

      auto bps = world.GetBlueprintLibrary();
      if (!bps) { scenarioLogLine("✗ blueprint library unavailable"); return; }

      std::mt19937 rng(static_cast<uint32_t>(seed));

      int vSpawned = 0;
      if (wantVehicles > 0) {
        auto vehicleBps = bps->Filter("vehicle.*");
        auto m = world.GetMap();
        const auto &spawns = m->GetRecommendedSpawnPoints();
        if (!vehicleBps || vehicleBps->empty()) {
          scenarioLogLine("⚠ no vehicle blueprints available - skipping vehicles");
        } else if (spawns.empty()) {
          scenarioLogLine("⚠ map has no spawn points - skipping vehicles");
        } else {
          std::vector<size_t> idx(spawns.size());
          std::iota(idx.begin(), idx.end(), 0);
          std::shuffle(idx.begin(), idx.end(), rng);

          const size_t target = std::min(
              static_cast<size_t>(std::max(0, wantVehicles)), idx.size());
          std::uniform_int_distribution<size_t> bpDist(0, vehicleBps->size() - 1);
          for (size_t i = 0; i < target; ++i) {
            auto bp = vehicleBps->at(bpDist(rng));
            if (bp.ContainsAttribute("color")) {
              const auto colorAttr = bp.GetAttribute("color");
              const auto recs = colorAttr.GetRecommendedValues();
              if (!recs.empty()) {
                std::uniform_int_distribution<size_t> cDist(0, recs.size() - 1);
                bp.SetAttribute("color", recs[cDist(rng)]);
              }
            }
            if (bp.ContainsAttribute("role_name")) {
              bp.SetAttribute("role_name", "scenario_traffic");
            }
            auto actor = world.TrySpawnActor(bp, spawns[idx[static_cast<size_t>(i)]]);
            if (!actor) continue;
            try {
              auto v = std::static_pointer_cast<cc::Vehicle>(actor);
              if (v) v->SetAutopilot(true);
            } catch (...) {
            }
            ++vSpawned;
          }
        }
      }
      scenarioLogLine(QString("✓ vehicles spawned: %1 / %2 requested")
                        .arg(vSpawned).arg(wantVehicles));

      int pSpawned = 0;
      if (wantPedestrians > 0) {
        auto walkerBps = bps->Filter("walker.pedestrian.*");
        const auto *controllerBp = bps->Find("controller.ai.walker");
        if (!walkerBps || walkerBps->empty()) {
          scenarioLogLine("⚠ no walker.pedestrian.* blueprints - skipping pedestrians");
        } else if (!controllerBp) {
          scenarioLogLine("⚠ controller.ai.walker blueprint missing - skipping pedestrians");
        } else {
          std::uniform_int_distribution<size_t> bpDist(0, walkerBps->size() - 1);
          for (int i = 0; i < wantPedestrians; ++i) {
            auto loc = world.GetRandomLocationFromNavigation();
            if (!loc) continue;
            cg::Transform tr;
            tr.location = *loc;
            auto bp = walkerBps->at(bpDist(rng));
            if (bp.ContainsAttribute("is_invincible")) {
              bp.SetAttribute("is_invincible", "false");
            }
            if (bp.ContainsAttribute("role_name")) {
              bp.SetAttribute("role_name", "scenario_pedestrian");
            }
            auto walker = world.TrySpawnActor(bp, tr);
            if (!walker) continue;
            auto controllerBpCopy = *controllerBp;
            auto controller = world.TrySpawnActor(
              controllerBpCopy, cg::Transform(), walker.get());
            if (!controller) continue;
            try {
              auto aiCtrl = std::static_pointer_cast<cc::WalkerAIController>(controller);
              if (aiCtrl) {
                aiCtrl->Start();
                auto target = world.GetRandomLocationFromNavigation();
                if (target) aiCtrl->GoToLocation(*target);
              }
              ++pSpawned;
            } catch (...) {
            }
          }
        }
      }
      scenarioLogLine(QString("✓ pedestrians spawned: %1 / %2 requested")
                        .arg(pSpawned).arg(wantPedestrians));

      if ((vSpawned > 0 || pSpawned > 0)
          && (vSpawned < wantVehicles || pSpawned < wantPedestrians)) {
        scenarioLogLine("ℹ Spawn shortfalls usually mean the spawn points were "
                        "already busy or the navmesh isn't ready. Click 'Reload "
                        "[sim]' for a clean slate, then re-apply.");
      }
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ apply failed: %1").arg(e.what()));
    } catch (...) {
      scenarioLogLine("✗ apply failed: unknown error");
    }
#else
    scenarioLogLine("✗ LibCarla not linked in this build");
#endif
  });

  QObject::connect(previewRefreshBtn, &QPushButton::clicked, &window, [&, scenarioLogLine]() {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    auto c = scenarioConnectClient();
    if (!c) return;
    try {
      auto world = c->GetWorld();
      auto m = world.GetMap();
      auto topology = m->GetTopology();
      const auto &spawns = m->GetRecommendedSpawnPoints();

      previewScene->clear();

      double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
      auto grow = [&](double x, double y) {
        minX = std::min(minX, x); maxX = std::max(maxX, x);
        minY = std::min(minY, y); maxY = std::max(maxY, y);
      };
      for (const auto &pair : topology) {
        if (!pair.first || !pair.second) continue;
        const auto loc1 = pair.first->GetTransform().location;
        const auto loc2 = pair.second->GetTransform().location;
        grow(loc1.x, loc1.y);
        grow(loc2.x, loc2.y);
      }
      for (const auto &tr : spawns) {
        grow(tr.location.x, tr.location.y);
      }
      if (minX > maxX) {
        scenarioLogLine("✗ empty topology - is a map loaded?");
        return;
      }

      QPen topoPen(QColor(150, 150, 150));
      topoPen.setWidthF(0);
      for (const auto &pair : topology) {
        if (!pair.first || !pair.second) continue;
        const auto loc1 = pair.first->GetTransform().location;
        const auto loc2 = pair.second->GetTransform().location;
        previewScene->addLine(loc1.x, -loc1.y, loc2.x, -loc2.y, topoPen);
      }

      const double r = std::max(1.5, (std::max(maxX - minX, maxY - minY)) / 300.0);
      QPen spawnPen(QColor(47, 166, 107));
      spawnPen.setWidthF(0);
      QBrush spawnBrush(QColor(47, 166, 107, 200));
      for (const auto &tr : spawns) {
        previewScene->addEllipse(static_cast<double>(tr.location.x) - r, -static_cast<double>(tr.location.y) - r,
                                 2 * r, 2 * r, spawnPen, spawnBrush);
      }

      const double pad = 5.0;
      const QRectF bounds(minX - pad, -maxY - pad,
                          (maxX - minX) + 2 * pad, (maxY - minY) + 2 * pad);
      previewScene->setSceneRect(bounds);
      preview_view->fitInView(bounds, Qt::KeepAspectRatio);

      scenarioLogLine(QString("✓ topology: %1 edges, %2 spawn points (bounds %3 × %4 m)")
                        .arg(topology.size())
                        .arg(spawns.size())
                        .arg(maxX - minX, 0, 'f', 1)
                        .arg(maxY - minY, 0, 'f', 1));
    } catch (const std::exception &e) {
      scenarioLogLine(QString("✗ topology fetch failed: %1").arg(e.what()));
    }
#else
    scenarioLogLine("✗ LibCarla not linked in this build");
#endif
  });
  QAction *openThirdParty = nullptr;
  QAction *openComputeHpc = nullptr;

  QGroupBox *pyGroup = new QGroupBox("Python API Environment");
  QVBoxLayout *pyLayout = new QVBoxLayout();
  QLabel *pyDesc = new QLabel(
    "Detected CARLA PythonAPI distributions. The chosen one is prepended "
    "to <code>PYTHONPATH</code> for any Python helper the app shells out "
    "(e.g. the OSM → XODR converter on the Scenario Builder tab).");
  pyDesc->setWordWrap(true);
  pyDesc->setTextFormat(Qt::RichText);
  pyLayout->addWidget(pyDesc);

  QHBoxLayout *pyTopRow = new QHBoxLayout();
  pyTopRow->addWidget(new QLabel("Active version:"));
  QComboBox *pyActiveCombo = new QComboBox();
  pyActiveCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  pyActiveCombo->setMinimumContentsLength(24);
  pyTopRow->addWidget(pyActiveCombo, 1);

  QPushButton *pyRefreshBtn = new QPushButton("⟳");
  pyRefreshBtn->setFixedSize(28, 28);
  pyRefreshBtn->setToolTip(
    "Re-scan: refresh the list of detected PythonAPI distributions "
    "(<CARLA_ROOT>/PythonAPI/carla/dist + system/pip-installed).");
  pyTopRow->addWidget(pyRefreshBtn);

  QPushButton *pyDeleteBtn = new QPushButton("🗑");
  pyDeleteBtn->setFixedSize(28, 28);
  pyDeleteBtn->setToolTip(
    "Delete the selected PythonAPI distribution. Wheels / eggs removed "
    "as files; pip-installed entries via `pip uninstall -y carla`. "
    "Disabled until you select a row in the list below.");
  pyDeleteBtn->setEnabled(false);
  pyTopRow->addWidget(pyDeleteBtn);

  pyLayout->addLayout(pyTopRow);

  QHBoxLayout *pyDetectedHeaderRow = new QHBoxLayout();
  QLabel *pyDetectedHeader = new QLabel("All detected:");
  pyDetectedHeader->setStyleSheet("color:#888; font-size:10px; padding-top: 4px;");
  pyDetectedHeaderRow->addWidget(pyDetectedHeader);
  pyDetectedHeaderRow->addStretch();
  pyLayout->addLayout(pyDetectedHeaderRow);

  QListWidget *pyDetectedList = new QListWidget();
  pyDetectedList->setMaximumHeight(140);
  pyDetectedList->setSelectionMode(QAbstractItemView::SingleSelection);
  pyDetectedList->setStyleSheet("QListWidget { font-family: monospace; font-size: 10px; }");
  pyLayout->addWidget(pyDetectedList);
  QObject::connect(pyDetectedList, &QListWidget::itemSelectionChanged, pyDetectedList,
    [pyDetectedList, pyDeleteBtn]() {
      auto *item = pyDetectedList->currentItem();
      const QString path = item ? item->data(Qt::UserRole).toString() : QString();
      pyDeleteBtn->setEnabled(!path.isEmpty());
    });

  QLabel *pyHint = new QLabel(
    "<i>If you have a source-built PythonAPI in a non-standard location, "
    "either pip-install <code>carla</code> or point <code>$PYTHONPATH</code> "
    "at the egg / wheel before launching CARLA Studio.</i>");
  pyHint->setWordWrap(true);
  pyHint->setTextFormat(Qt::RichText);
  pyHint->setStyleSheet("color:#666; font-size:10px;");
  pyLayout->addWidget(pyHint);

  pyGroup->setLayout(pyLayout);
  if (healthCheckPageOuterLayout) {
    healthCheckPageOuterLayout->addWidget(pyGroup);
  } else {
    pyGroup->setParent(healthCheckPage);
    pyGroup->setVisible(false);
  }
  QWidget *w6 = new QWidget();
  QVBoxLayout *l6 = new QVBoxLayout();
  l6->setContentsMargins(12, 12, 12, 12);
  l6->setSpacing(10);

  QLabel *reconHeader = new QLabel(
    "<h3>Scenario Re-Construction</h3>"
    "<p style='color:#555'>Rebuild scenes from real-world captures via "
    "NVIDIA's reconstruction stack.</p>");
  reconHeader->setTextFormat(Qt::RichText);
  reconHeader->setWordWrap(true);
  l6->addWidget(reconHeader);

  carla_studio::utils::SystemProbe reconProbe;

  QGroupBox *rendererCard = new QGroupBox("Renderer");
  QVBoxLayout *rendererCardLay = new QVBoxLayout();
  rendererCardLay->setContentsMargins(10, 10, 10, 10);
  QLabel *rendererBlurb = new QLabel(
    "<b>Default</b>: Unreal real-time. <b>NuRec</b>: NVIDIA neural "
    "reconstruction (≥ 24 GB VRAM, CUDA 12.8+).");
  rendererBlurb->setWordWrap(true);
  rendererBlurb->setTextFormat(Qt::RichText);
  rendererCardLay->addWidget(rendererBlurb);

  QHBoxLayout *rendererRow = new QHBoxLayout();
  rendererRow->addWidget(new QLabel("Active:"));
  QComboBox *rendererCombo = new QComboBox();
  rendererCombo->addItem("Default (Unreal Engine)", "default");
  rendererCombo->addItem("NuRec (neural rendering)", "nurec");
  {
    const QString saved = QSettings().value("addon/renderer", "default").toString();
    const int idx = rendererCombo->findData(saved);
    rendererCombo->setCurrentIndex(idx >= 0 ? idx : 0);
  }
  {
    const auto fit = carla_studio::utils::evaluate(
        carla_studio::utils::Tool::NuRec, reconProbe);
    if (fit.verdict == carla_studio::utils::Eligibility::HardGrey) {
      QStandardItemModel *model = qobject_cast<QStandardItemModel *>(
          rendererCombo->model());
      if (model) {
        const int nurecIdx = rendererCombo->findData("nurec");
        if (nurecIdx >= 0) {
          QStandardItem *item = model->item(nurecIdx);
          if (item) {
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
            QString tip = QString("NuRec disabled - %1")
                              .arg(fit.minimum_spec_pretty);
            if (!fit.reasons.isEmpty()) tip += "\n• " + fit.reasons.join("\n• ");
            if (!fit.suggestion.isEmpty()) tip += "\n→ " + fit.suggestion;
            item->setToolTip(tip);
          }
        }
      }
    }
  }
  rendererCombo->setToolTip(
    "Default: Unreal Engine real-time renderer (everyday CARLA).\n"
    "NuRec: NVIDIA Neural Reconstruction - photoreal playback of NCore-"
    "captured scenes. Requires ≥ 24 GB VRAM + CUDA 12.8+. The CARLA-side "
    "integration is open-source MIT; the renderer container itself is "
    "proprietary NVIDIA software, free to pull from NGC under their "
    "AI Enterprise EULA.");
  QObject::connect(rendererCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
    &window, [rendererCombo](int) {
      QSettings().setValue("addon/renderer", rendererCombo->currentData().toString());
    });
  rendererRow->addWidget(rendererCombo, 1);
  rendererCardLay->addLayout(rendererRow);
  rendererCard->setLayout(rendererCardLay);
  l6->addWidget(rendererCard);

  QLabel *paiHint = new QLabel(
    "<small>📦 Tools consume the "
    "<a href=\"https://huggingface.co/datasets/nvidia/PhysicalAI-Autonomous-Vehicles\">"
    "Physical AI AV</a> dataset - fetch via <i>Cfg → HF Datasets</i> "
    "(gated repo).</small>");
  paiHint->setTextFormat(Qt::RichText);
  paiHint->setOpenExternalLinks(true);
  paiHint->setWordWrap(true);
  paiHint->setStyleSheet("color:#555; padding: 2px 4px;");
  l6->addWidget(paiHint);

  auto buildReconTile = [&](const QString &name,
                             const QString &desc,
                             const QString &repoUrl,
                             carla_studio::utils::Tool tool) -> QGroupBox * {
    QGroupBox *card = new QGroupBox();
    card->setTitle(name);
    QVBoxLayout *cl = new QVBoxLayout();
    cl->setContentsMargins(10, 10, 10, 10);
    cl->setSpacing(6);

    QLabel *body = new QLabel(desc);
    body->setWordWrap(true);
    cl->addWidget(body);

    QLabel *repo = new QLabel(QString(
      "<small><a href=\"%1\">%1</a></small>").arg(repoUrl));
    repo->setTextFormat(Qt::RichText);
    repo->setOpenExternalLinks(true);
    cl->addWidget(repo);

    const auto fit = carla_studio::utils::evaluate(tool, reconProbe);
    QString badgeColor;
    QString badgeText;
    switch (fit.verdict) {
      case carla_studio::utils::Eligibility::Eligible:
        badgeColor = "#1b5e20"; badgeText = "● Eligible on this machine";
        break;
      case carla_studio::utils::Eligibility::SoftWarn:
        badgeColor = "#f57f17"; badgeText = "● Runs with reduced fidelity";
        break;
      case carla_studio::utils::Eligibility::HardGrey:
        badgeColor = "#b71c1c"; badgeText = "● Local hardware insufficient";
        break;
    }
    QLabel *badge = new QLabel(QString("<small style='color:%1'>%2</small>")
                                 .arg(badgeColor).arg(badgeText));
    badge->setTextFormat(Qt::RichText);
    cl->addWidget(badge);

    QString tip = QString("Minimum: %1").arg(fit.minimum_spec_pretty);
    if (!fit.reasons.isEmpty()) {
      tip += "\n• " + fit.reasons.join("\n• ");
    }
    if (!fit.suggestion.isEmpty()) {
      tip += "\n→ " + fit.suggestion;
    }
    badge->setToolTip(tip);

    QHBoxLayout *btn_row = new QHBoxLayout();
    QPushButton *installBtn = new QPushButton("Install");
    QPushButton *openBtn    = new QPushButton("Open");
    QPushButton *runBtn     = new QPushButton("Run");
    installBtn->setToolTip("Open Cfg → Third-Party Tools to install or "
                            "update this component.");
    openBtn->setToolTip("Open the upstream documentation page.");
    runBtn->setToolTip(tip);
    if (fit.verdict == carla_studio::utils::Eligibility::HardGrey) {
      runBtn->setEnabled(false);
    }
    btn_row->addWidget(installBtn);
    btn_row->addWidget(openBtn);
    btn_row->addWidget(runBtn);
    btn_row->addStretch();
    cl->addLayout(btn_row);
    card->setLayout(cl);

    QObject::connect(installBtn, &QPushButton::clicked, &window, [&]() {
      openThirdParty->trigger();
    });
    QObject::connect(openBtn, &QPushButton::clicked, &window, [repoUrl]() {
      QDesktopServices::openUrl(QUrl(repoUrl));
    });
    QObject::connect(runBtn, &QPushButton::clicked, &window, [&]() {
      openThirdParty->trigger();
    });
    return card;
  };

  QGridLayout *tileGrid = new QGridLayout();
  tileGrid->setHorizontalSpacing(10);
  tileGrid->setVerticalSpacing(10);

  tileGrid->addWidget(buildReconTile(
    "NuRec - Neural Renderer",
    "Re-render NCore captures with NVIDIA's neural reconstructor.",
    "https://carla.readthedocs.io/en/0.9.16/nvidia_nurec/",
    carla_studio::utils::Tool::NuRec), 0, 0);

  tileGrid->addWidget(buildReconTile(
    "Asset-Harvester",
    "Lift sim-ready 3D assets out of real driving logs.",
    "https://github.com/NVIDIA/asset-harvester",
    carla_studio::utils::Tool::AssetHarvester), 0, 1);

  tileGrid->addWidget(buildReconTile(
    "NCore - Data Pipeline",
    "Canonical multi-sensor format. Feeds Asset-Harvester + NuRec.",
    "https://github.com/NVIDIA/ncore",
    carla_studio::utils::Tool::CarlaServer
  ), 1, 0);

  tileGrid->addWidget(buildReconTile(
    "Lyra 2.0 - Generative 3D Worlds",
    "Generate explorable 3D scenes from prompts.",
    "https://github.com/nv-tlabs/lyra",
    carla_studio::utils::Tool::Lyra2Generation), 1, 1);

  l6->addLayout(tileGrid);

  QLabel *reconFooter = new QLabel(QString(
    "<small>Detected GPU: <b>%1</b> · VRAM: <b>%2</b> · CUDA: <b>%3</b></small>")
      .arg(reconProbe.primary_gpu()
            ? reconProbe.primary_gpu()->name.toHtmlEscaped()
            : "none")
      .arg(carla_studio::utils::human_bytes(reconProbe.best_vram_bytes()))
      .arg(reconProbe.cuda_toolkit_version().isEmpty()
            ? "-" : reconProbe.cuda_toolkit_version()));
  reconFooter->setTextFormat(Qt::RichText);
  reconFooter->setStyleSheet("color:#555;");
  l6->addWidget(reconFooter);
  l6->addStretch();
  w6->setLayout(l6);

  QWidget *w7 = new QWidget();
  QVBoxLayout *l7 = new QVBoxLayout();
  l7->setContentsMargins(12, 12, 12, 12);
  l7->setSpacing(10);
  QLabel *lbHeader = new QLabel(
    "Leaderboard. Submit and rank agents on standardised routes - "
    "<a href=\"https://leaderboard.carla.org/\">leaderboard.carla.org</a>. "
    "Plus regulator protocol catalogues (Euro NCAP, NHTSA and other regions, one tab each).");
  lbHeader->setTextFormat(Qt::RichText);
  lbHeader->setOpenExternalLinks(true);
  lbHeader->setWordWrap(true);
  QLabel *lbStatus = new QLabel(
    "<div style='background:#fff8e1; padding:10px; "
    "border:1px solid #ffe082; border-radius:6px;'>"
    "🛣 The regional safety-assessment catalogue below plays ADAS demos in a running simulator. "
    "Leaderboard ranking and submission are roadmap, tracked in the bundled CHANGELOG "
    "(Help → License → CHANGELOG).</div>");
  lbStatus->setTextFormat(Qt::RichText);
  lbStatus->setWordWrap(true);
  l7->addWidget(lbStatus);

  // One tab per region; Euro NCAP and NHTSA are the first two tabs and keep
  // their original protocol names (see testplans/test_plans.cpp).
  // The ADAS and active-safety entries can be played in the running simulator: the default vehicle is
  // driven by the SAE L5 driver, or by you with your own controller (see testplans/adas_runner.h).
  QPlainTextEdit *adasLog = new QPlainTextEdit();
  adasLog->setReadOnly(true);
  adasLog->setMaximumBlockCount(2000);
  adasLog->setMinimumHeight(90);
  adasLog->setPlaceholderText("Demo output appears here.");
  auto adasCancel = std::make_shared<std::atomic<bool>>(false);
  auto adasBusy = std::make_shared<std::atomic<bool>>(false);
  QCheckBox *adasRecord = new QCheckBox("Record a video (kept on this computer)");
  adasRecord->setToolTip("Saved under " + studio::testplans::adas::defaultVideoDir() + ", grouped by scenario, one named file per run.");
  std::vector<std::function<void()>> adasRefreshers;   // re-enable the buttons when a run ends

  QTabWidget *regTabs = new QTabWidget();
  for (const studio::testplans::Region &region : studio::testplans::regions()) {
    QWidget *tab = new QWidget();
    QVBoxLayout *tabLay = new QVBoxLayout(tab);
    QLabel *srcLink = new QLabel(
      QString("<small><a href=\"%1\">%1</a></small>").arg(region.sourceUrl));
    srcLink->setTextFormat(Qt::RichText);
    srcLink->setOpenExternalLinks(true);
    tabLay->addWidget(srcLink);
    QListWidget *list = new QListWidget();
    list->setObjectName("regList_" + region.id);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    QLabel *detail = new QLabel();
    detail->setWordWrap(true);
    detail->setStyleSheet("color:#555;");
    for (const studio::testplans::Protocol &p : region.protocols) {
      QListWidgetItem *item = new QListWidgetItem(p.name);
      item->setData(Qt::UserRole, p.detail);
      item->setToolTip(p.detail);
      const bool demo = studio::testplans::adas::demoFor(region.id, p.name).runnable();
      if (demo) item->setText(p.name + "  ▶");
      list->addItem(item);
    }
    tabLay->addWidget(list, 1);
    tabLay->addWidget(detail);

    QHBoxLayout *runRow = new QHBoxLayout();
    QComboBox *variant = new QComboBox();
    variant->setObjectName("adasVariant_" + region.id);
    variant->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    variant->setMinimumContentsLength(20);
    QPushButton *runL5 = new QPushButton("Run demo (L5 driver)");
    QPushButton *runMine = new QPushButton("Run with my controller");
    QPushButton *adasStopBtn = new QPushButton("Stop");
    runL5->setObjectName("adasRunL5_" + region.id);
    runMine->setObjectName("adasRunManual_" + region.id);
    runRow->addWidget(runL5, 1);
    runRow->addWidget(runMine, 1);
    runRow->addWidget(adasStopBtn);
    tabLay->addWidget(variant);      // its own row: the run descriptions are long
    tabLay->addLayout(runRow);

    const QString regionId = region.id;
    auto refreshButtons = [=]() {
      QListWidgetItem *cur = list->currentItem();
      const QString name = cur ? cur->text().remove("  ▶") : QString();
      const auto demo = studio::testplans::adas::demoFor(regionId, name);
      const bool busy = adasBusy->load();
      QString why;
      if (!cur) why = "Pick a protocol.";
      else if (!demo.runnable()) why = "No demo: " + demo.reason;
      else if (!studio::testplans::adas::runnerAvailable()) why = "This Studio was built without libCARLA (make all CARLA_DIR=...).";
      runMine->setEnabled(!busy && why.isEmpty());
      runMine->setToolTip(why.isEmpty() ? "Sets the scenario up and scores you while you drive the hero vehicle with your controller." : why);
      const bool l5 = studio::testplans::adas::l5DriverAvailable();
      runL5->setEnabled(!busy && why.isEmpty() && l5);
      runL5->setToolTip(!why.isEmpty() ? why : (l5 ? "The SAE L5 driver drives the default vehicle through the scenario."
                                                   : "This client library has no navigation agents, so there is no L5 driver."));
      variant->setEnabled(!busy && demo.runnable());
      adasStopBtn->setEnabled(busy);
    };
    adasRefreshers.push_back(refreshButtons);

    QObject::connect(list, &QListWidget::currentItemChanged, detail,
      [=](QListWidgetItem *cur, QListWidgetItem *) {
        const QString name = cur ? cur->text().remove("  ▶") : QString();
        const auto demo = studio::testplans::adas::demoFor(regionId, name);
        QString text = cur ? cur->data(Qt::UserRole).toString() : QString();
        if (cur && !demo.runnable()) text += "\n\nNo demo: " + demo.reason;
        detail->setText(text);
        variant->clear();
        for (const auto &v : studio::testplans::adas::variantsFor(regionId, name))
          if (const auto *sc = studio::testplans::adas::scenario(v.scenarioId)) {
            QString lab = v.label;
            lab.replace('-', ' ');
            variant->addItem(QString("%1  [%2]").arg(v.label == "default" ? sc->title : sc->title + ", " + lab,
                                                      v.published ? "published values" : "representative values"), v.id);
          }
        refreshButtons();
      });

    auto start = [=, &window](bool manual) {
      if (adasBusy->exchange(true)) return;
      const QString id = variant->currentData().toString();
      const auto *var = studio::testplans::adas::variantById(id);
      const auto *baseSc = var ? studio::testplans::adas::scenario(var->scenarioId) : nullptr;
      if (!var || !baseSc) { adasBusy->store(false); return; }
      const studio::testplans::adas::Scenario applied = studio::testplans::adas::applyVariant(*baseSc, *var);
      const auto *sc = &applied;
      adasCancel->store(false);
      studio::testplans::adas::RunOptions o;
      o.host = targetHost->text().trimmed().isEmpty() ? QStringLiteral("localhost") : targetHost->text().trimmed();
      o.port = portSpin->value();
      o.manual = manual;
      if (adasRecord->isChecked()) {
        o.recordDir = studio::testplans::adas::defaultVideoDir();
        o.recordFolder = studio::testplans::adas::videoFolderFor(var->regionId, var->protocol);
        o.recordName = studio::testplans::adas::videoNameFor(*sc, var->label);
        o.variantNote = QString("%1 | %2 | %3 | %4").arg(var->regionId, var->protocol,
            var->published ? "published values" : "representative values", var->source);
      }
#ifdef CARLA_STUDIO_WITH_LIBCARLA
      if (manual) {
        const QString h = o.host; const int pt = o.port;
        o.onEgoReady = [&window, h, pt, adasLog, &adoptHero]() {
          QMetaObject::invokeMethod(&window, [h, pt, adasLog, &adoptHero]() {
            adasLog->appendPlainText(adoptHero(h, pt) ? "Studio's controls (keys, game controller, wheel) now drive the hero."
                                                      : "Could not take over the hero; drive it with another client.");
          }, Qt::QueuedConnection);
        };
      }
#endif
#ifdef CARLA_STUDIO_WITH_LIBCARLA
      // Demo view: a chase camera on the test's ego in a window of its own, from the moment the ego
      // is spawned until the run ends. (The runner also keeps CARLA's spectator on it, but a headless
      // simulator has no window to show that.)
      struct DemoView {
        QPointer<QWidget> win;
        std::shared_ptr<cc::Client> client;
        carla::SharedPtr<cc::Sensor> camera;
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
      };
      auto demoView = std::make_shared<DemoView>();
      const QString demoTitle = QString("Demo view · %1").arg(sc->title);
      o.onEgoSpawned = [&window, demoView, demoTitle, host = o.host, port = o.port](unsigned egoId) {
        QMetaObject::invokeMethod(&window, [&window, demoView, demoTitle, host, port, egoId]() {
          auto *win = new QWidget(&window, Qt::Window);
          win->setAttribute(Qt::WA_DeleteOnClose);
          win->setWindowTitle(demoTitle);
          win->resize(660, 390);
          auto *lay = new QVBoxLayout(win);
          lay->setContentsMargins(0, 0, 0, 0);
          auto *view = new QLabel(QStringLiteral("Waiting for the first frame…"));
          view->setAlignment(Qt::AlignCenter);
          view->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
          view->setStyleSheet("QLabel { background: #111; color: #AAA; }");
          lay->addWidget(view);
          demoView->win = win;
          win->show();
          try {
            demoView->client = std::make_shared<cc::Client>(host.toStdString(), uint16_t(port));
            demoView->client->SetTimeout(std::chrono::seconds(5));
            auto world = demoView->client->GetWorld();
            auto ego = world.GetActor(egoId);
            const auto *found = world.GetBlueprintLibrary()->Find("sensor.camera.rgb");
            if (!ego || !found) { view->setText(QStringLiteral("The test's vehicle is not visible from here")); return; }
            auto bp = *found;
            bp.SetAttribute("image_size_x", "640");
            bp.SetAttribute("image_size_y", "360");
            bp.SetAttribute("sensor_tick", "0.05");
            // Where the runner holds CARLA's spectator: 9 m behind, 3.8 m up, looking down 14°.
            const cg::Transform chase{cg::Location{-9.0f, 0.0f, 3.8f}, cg::Rotation{-14.0f, 0.0f, 0.0f}};
            demoView->camera = std::static_pointer_cast<cc::Sensor>(world.SpawnActor(bp, chase, ego.get()));
            auto alive = demoView->alive;
            QPointer<QLabel> target(view);
            demoView->camera->Listen([alive, target](carla::SharedPtr<carla::sensor::SensorData> data) {
              if (!alive->load()) return;
              auto image = std::static_pointer_cast<carla::sensor::data::Image>(data);
              if (!image) return;
              const int w = int(image->GetWidth()), h = int(image->GetHeight());
              if (w <= 0 || h <= 0) return;
              QImage frame(w, h, QImage::Format_RGB888);
              for (int y = 0; y < h; ++y) {
                uchar *row = frame.scanLine(y);
                for (int x = 0; x < w; ++x) {
                  const auto &p = (*image)[size_t(y * w + x)];
                  row[x * 3] = p.r; row[x * 3 + 1] = p.g; row[x * 3 + 2] = p.b;
                }
              }
              QMetaObject::invokeMethod(qApp, [alive, target, frame]() {
                if (!alive->load() || !target) return;
                target->setPixmap(QPixmap::fromImage(frame).scaled(target->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
              }, Qt::QueuedConnection);
            });
          } catch (const std::exception &e) {
            view->setText(QString("Demo view unavailable: %1").arg(QString::fromLocal8Bit(e.what())));
          }
        }, Qt::QueuedConnection);
      };
      auto closeDemoView = [demoView]() {
        demoView->alive->store(false);
        if (demoView->camera) {
          try { demoView->camera->Stop(); demoView->camera->Destroy(); } catch (...) {}
          demoView->camera.reset();
        }
        if (demoView->win) demoView->win->close();
      };
#endif
      o.log = [adasLog, &window](const QString &l) {
        QMetaObject::invokeMethod(&window, [adasLog, l]() { adasLog->appendPlainText(l); }, Qt::QueuedConnection);
      };
      o.cancelled = [adasCancel]() { return adasCancel->load(); };
      adasLog->appendPlainText(QString("--- %1 (%2) ---").arg(sc->title, manual ? "my controller" : "L5 driver"));
      refreshButtons();
      std::thread([=, &window, scenarioCopy = *sc]() {
        const auto r = studio::testplans::adas::runScenario(scenarioCopy, o);
        QMetaObject::invokeMethod(&window, [=]() {
          if (!r.error.isEmpty()) adasLog->appendPlainText("ERROR: " + r.error);
#ifdef CARLA_STUDIO_WITH_LIBCARLA
          if (manual) stopInAppDriver();
          closeDemoView();
#endif
          adasBusy->store(false);
          refreshButtons();
        }, Qt::QueuedConnection);
      }).detach();
    };
    QObject::connect(runL5, &QPushButton::clicked, &window, [start]() { start(false); });
    QObject::connect(runMine, &QPushButton::clicked, &window, [start]() { start(true); });
    QObject::connect(adasStopBtn, &QPushButton::clicked, &window, [adasCancel]() { adasCancel->store(true); });
    refreshButtons();
    regTabs->addTab(tab, region.label);
  }
  l7->addWidget(regTabs, 1);
  l7->addWidget(adasRecord);
  l7->addWidget(adasLog);
  l7->addWidget(lbHeader);

  QGroupBox *lbRanking = new QGroupBox("Ranking");
  QVBoxLayout *lbRankingLay = new QVBoxLayout();
  lbRankingLay->addWidget(new QLabel("Browse + filter current submissions."));
  QPushButton *lbOpenWeb = new QPushButton("Open leaderboard.carla.org");
  QObject::connect(lbOpenWeb, &QPushButton::clicked, &window, []() {
    QDesktopServices::openUrl(QUrl("https://leaderboard.carla.org/"));
  });
  lbRankingLay->addWidget(lbOpenWeb);
  lbRanking->setLayout(lbRankingLay);
  l7->addWidget(lbRanking);

  QGroupBox *lbRunner = new QGroupBox("Local agent runner");
  QVBoxLayout *lbRunnerLay = new QVBoxLayout();
  lbRunnerLay->addWidget(new QLabel(
    "Pick a Python agent + route, run it locally, score it."));
  QPushButton *lbRunnerBtn = new QPushButton("Run agent");
  lbRunnerBtn->setEnabled(false);
  lbRunnerBtn->setToolTip("Coming in roadmap - see CHANGELOG.");
  lbRunnerLay->addWidget(lbRunnerBtn);
  lbRunner->setLayout(lbRunnerLay);
  l7->addWidget(lbRunner);

  QGroupBox *lbSubmit = new QGroupBox("Submission helper");
  QVBoxLayout *lbSubmitLay = new QVBoxLayout();
  lbSubmitLay->addWidget(new QLabel(
    "Build the agent container + push to the autograder."));
  QPushButton *lbSubmitBtn = new QPushButton("Submit");
  lbSubmitBtn->setEnabled(false);
  lbSubmitBtn->setToolTip("Coming in roadmap - see CHANGELOG.");
  lbSubmitLay->addWidget(lbSubmitBtn);
  lbSubmit->setLayout(lbSubmitLay);
  l7->addWidget(lbSubmit);

  l7->addStretch();
  w7->setLayout(l7);

  QWidget *w9 = new QWidget();
  QHBoxLayout *l9 = new QHBoxLayout();
  l9->setContentsMargins(12, 12, 12, 12);
  l9->setSpacing(12);

  vehicleGroup->setParent(w9);
  l9->addWidget(vehicleGroup, 0);

  class VehiclePreview : public QFrame {
   public:
    QString blueprintId;
    QColor  bodyColor = QColor("#1E1E1E");
    QString finish    = "standard";
    VehiclePreview() {
      setFrameShape(QFrame::StyledPanel);
      setMinimumSize(320, 220);
      setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    void paintEvent(QPaintEvent *) override {
      QPainter p(this);
      p.setRenderHint(QPainter::Antialiasing);
      QLinearGradient bg(0, 0, 0, height());
      bg.setColorAt(0.0, QColor(245, 247, 250));
      bg.setColorAt(1.0, QColor(220, 225, 232));
      p.fillRect(rect(), bg);
      const QRectF floor(width() * 0.10, height() * 0.72,
                          width() * 0.80, height() * 0.10);
      p.setPen(Qt::NoPen);
      p.setBrush(QColor(0, 0, 0, 50));
      p.drawEllipse(floor);

      const bool isBike = blueprintId.contains("crossbike") ||
                          blueprintId.contains("ninja") ||
                          blueprintId.contains("low_rider") ||
                          blueprintId.contains("yzf") ||
                          blueprintId.contains("century") ||
                          blueprintId.contains("omafiets");
      const bool isTruck = blueprintId.contains("firetruck") ||
                           blueprintId.contains("ambulance") ||
                           blueprintId.contains("carlacola") ||
                           blueprintId.contains("sprinter") ||
                           blueprintId.contains("cybertruck") ||
                           blueprintId.contains("t2");
      const bool isSuv  = blueprintId.contains("wrangler") ||
                          blueprintId.contains("patrol") ||
                          blueprintId.contains("etron");

      const qreal cx = width()  * 0.50;
      const qreal cy = height() * 0.60;
      const qreal w  = width()  * 0.70;
      const qreal h  = isBike  ? height() * 0.18
                       : isTruck ? height() * 0.36
                       : isSuv   ? height() * 0.32
                                 : height() * 0.26;

      QRectF body(cx - w / 2, cy - h / 2, w, h);
      QPainterPath body_path;
      body_path.addRoundedRect(body, h * 0.35, h * 0.35);
      p.setBrush(bodyColor);
      p.setPen(QPen(bodyColor.darker(140), 1.2));
      p.drawPath(body_path);

      if (!isBike) {
        QRectF cabin(body.left() + body.width() * 0.18,
                     body.top()  - body.height() * 0.30,
                     body.width() * 0.55,
                     body.height() * 0.55);
        QPainterPath cabinPath;
        cabinPath.moveTo(cabin.left() + 8,                   cabin.bottom());
        cabinPath.lineTo(cabin.left() + cabin.width() * 0.18, cabin.top() + 4);
        cabinPath.lineTo(cabin.left() + cabin.width() * 0.78, cabin.top() + 4);
        cabinPath.lineTo(cabin.right() - 8,                   cabin.bottom());
        cabinPath.closeSubpath();
        p.setBrush(QColor(0, 0, 0, 35));
        p.setPen(QPen(bodyColor.darker(150), 1.0));
        p.drawPath(cabinPath);
      }

      const qreal wheelR = isBike ? h * 0.55
                          : isTruck ? h * 0.30
                                    : h * 0.27;
      QPointF wheelL(body.left()  + body.width() * (isBike ? 0.18 : 0.20),
                      body.bottom() - 2);
      QPointF wheelR2(body.right() - body.width() * (isBike ? 0.18 : 0.20),
                      body.bottom() - 2);
      p.setBrush(QColor(35, 35, 38));
      p.setPen(QPen(QColor(20, 20, 22), 1.0));
      p.drawEllipse(wheelL,  wheelR, wheelR);
      p.drawEllipse(wheelR2, wheelR, wheelR);
      p.setBrush(QColor(180, 180, 185));
      p.setPen(Qt::NoPen);
      p.drawEllipse(wheelL,  wheelR * 0.25, wheelR * 0.25);
      p.drawEllipse(wheelR2, wheelR * 0.25, wheelR * 0.25);

      if (finish == "matte") {
        p.setBrush(QColor(0, 0, 0, 35));
        p.setPen(Qt::NoPen);
        p.drawPath(body_path);
      } else if (finish == "clearcoat" || finish == "pearl") {
        QLinearGradient sheen(body.left(), body.top(), body.right(), body.bottom());
        sheen.setColorAt(0.0, QColor(255, 255, 255, 0));
        sheen.setColorAt(0.45, QColor(255, 255, 255, finish == "pearl" ? 90 : 60));
        sheen.setColorAt(0.6, QColor(255, 255, 255, 0));
        p.setBrush(sheen);
        p.setPen(Qt::NoPen);
        p.drawPath(body_path);
      } else if (finish == "triplecoat") {
        for (int i = 0; i < 2; ++i) {
          QLinearGradient sheen(body.left() - i * 30, body.top(),
                                  body.right(), body.bottom() + i * 20);
          sheen.setColorAt(0.0, QColor(255, 255, 255, 0));
          sheen.setColorAt(0.5, QColor(255, 255, 255, 70));
          sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
          p.setBrush(sheen);
          p.setPen(Qt::NoPen);
          p.drawPath(body_path);
        }
      }

      p.setPen(QColor(80, 90, 105));
      QFont f = p.font();
      f.setPointSizeF(f.pointSizeF() * 0.95);
      p.setFont(f);
      p.drawText(QRectF(0, height() - 24, width(), 22),
                  Qt::AlignCenter,
                  QString("%1 · %2").arg(
                    blueprintId.isEmpty() ? "vehicle.*" : blueprintId,
                    finish.isEmpty()      ? "standard"  : finish));
    }
  };
  VehiclePreview *vehiclePreview = new VehiclePreview();
  vehiclePreview->blueprintId = vehicleBlueprintCombo->currentText();
  vehiclePreview->bodyColor   =
    QColor(QSettings().value("vehicle/color", "#1E1E1E").toString());
  vehiclePreview->finish      =
    QSettings().value("vehicle/finish", "standard").toString();
  l9->addWidget(vehiclePreview, 1);

  QObject::connect(vehicleBlueprintCombo, &QComboBox::currentTextChanged,
    vehiclePreview, [vehiclePreview](const QString &s) {
      vehiclePreview->blueprintId = s;
      vehiclePreview->update();
    });
  QObject::connect(colorSwatch, &QPushButton::clicked, vehiclePreview,
    [vehiclePreview]() {
      vehiclePreview->bodyColor =
        QColor(QSettings().value("vehicle/color", "#1E1E1E").toString());
      vehiclePreview->update();
    }, Qt::QueuedConnection);
  QObject::connect(vehicleFinishCombo,
    QOverload<int>::of(&QComboBox::currentIndexChanged), vehiclePreview,
    [vehiclePreview, vehicleFinishCombo](int) {
      vehiclePreview->finish = vehicleFinishCombo->currentData().toString();
      vehiclePreview->update();
    });

  w9->setLayout(l9);

  auto detectPythonApiInstalls = [&]() -> QList<QPair<QString, QString>> {
    QList<QPair<QString, QString>> out;
    QSet<QString> seen;
    const QString root = carla_root_path->text().trimmed();
    if (!root.isEmpty()) {
      QDir distDir(root + "/PythonAPI/carla/dist");
      if (distDir.exists()) {
        const QStringList eggs = distDir.entryList(
          QStringList() << "carla-*.egg" << "carla-*.whl", QDir::Files);
        for (const QString &egg : eggs) {
          const QString p = distDir.absoluteFilePath(egg);
          out.append({ egg + "   →   " + p, p });
          seen.insert(p);
        }
      }
    }
    QProcess p;
    p.start("python3", QStringList() << "-c"
      << "import sys\n"
         "try:\n"
         "    import carla, os\n"
         "    print(getattr(carla, '__version__', '?'), os.path.dirname(carla.__file__))\n"
         "except Exception:\n"
         "    sys.exit(1)");
    p.waitForFinished(2500);
    if (p.exitCode() == 0) {
      const QString line = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
      const qsizetype sp = line.indexOf(' ');
      if (sp > 0) {
        const QString ver = line.left(static_cast<int>(sp));
        const QString path = line.mid(static_cast<int>(sp + 1));
        if (!seen.contains(path)) {
          out.append({ QString("carla %1   →   %2 (system / pip)").arg(ver, path), path });
        }
      }
    }
    return out;
  };

  auto refreshPyApiList = [&, detectPythonApiInstalls]() {
    const QString persisted = QSettings().value(
      QStringLiteral("python/active_dist")).toString();
    pyActiveCombo->blockSignals(true);
    pyActiveCombo->clear();
    pyDetectedList->clear();
    pyActiveCombo->addItem("(none - system default)", QString());
    const auto entries = detectPythonApiInstalls();
    for (const auto &[label, path] : entries) {
      pyActiveCombo->addItem(label, path);
      auto *item = new QListWidgetItem(label);
      item->setData(Qt::UserRole, path);
      pyDetectedList->addItem(item);
    }
    if (entries.isEmpty()) {
      pyDetectedList->addItem(new QListWidgetItem(
        "(no carla-*.egg / *.whl found - pip install carla, or set CARLA_ROOT)"));
    }
    int idx = persisted.isEmpty() ? 0 : pyActiveCombo->findData(persisted);
    if (idx < 0) idx = 0;
    pyActiveCombo->setCurrentIndex(idx);
    pyActiveCombo->blockSignals(false);
  };
  QObject::connect(pyRefreshBtn, &QPushButton::clicked, healthCheckPage,
                    [refreshPyApiList]() { refreshPyApiList(); });
  QObject::connect(pyActiveCombo,
    QOverload<int>::of(&QComboBox::currentIndexChanged), healthCheckPage,
    [pyActiveCombo](int) {
      QSettings().setValue(QStringLiteral("python/active_dist"),
                            pyActiveCombo->currentData().toString());
    });

  QObject::connect(pyDeleteBtn, &QPushButton::clicked, healthCheckPage,
    [&, refreshPyApiList, pyDetectedList]() {
      auto *item = pyDetectedList->currentItem();
      if (!item) return;
      const QString path = item->data(Qt::UserRole).toString();
      if (path.isEmpty()) return;

      const bool isFile = path.endsWith(".whl") || path.endsWith(".egg");
      const bool isPipPackage = !isFile &&
                                 (path.contains("/site-packages/carla") ||
                                  path.contains("\\site-packages\\carla"));

      QString summary;
      if (isFile) {
        summary = QString("Delete this CARLA PythonAPI wheel/egg?\n\n%1\n\n"
                          "The file will be removed from disk. The Active "
                          "version dropdown will reset to (none) if it pointed "
                          "here.").arg(path);
      } else if (isPipPackage) {
        summary = QString("Uninstall the pip-installed CARLA package?\n\n%1\n\n"
                          "Studio will run `python3 -m pip uninstall -y carla` "
                          "to remove it cleanly.").arg(path);
      } else {
        summary = QString("Remove this CARLA distribution?\n\n%1\n\n"
                          "Path doesn't match a known installer pattern; the "
                          "directory will be removed recursively. Double-check "
                          "the path before confirming.").arg(path);
      }

      const auto ans = QMessageBox::question(&window,
        "Delete PythonAPI distribution", summary,
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
      if (ans != QMessageBox::Yes) return;

      QString failure;
      if (isFile) {
        if (!QFile::remove(path)) {
          failure = QString("Could not remove %1. Check write permissions.").arg(path);
        }
      } else if (isPipPackage) {
        QProcess pip;
        pip.start("python3", QStringList()
                              << "-m" << "pip" << "uninstall" << "-y" << "carla");
        pip.waitForFinished(20000);
        if (pip.exitStatus() != QProcess::NormalExit || pip.exitCode() != 0) {
          failure = QString("`pip uninstall -y carla` failed.\n\nstderr: %1")
                      .arg(QString::fromLocal8Bit(pip.readAllStandardError()).left(600));
        }
      } else {
        QDir d(path);
        if (!d.removeRecursively()) {
          failure = QString("Could not remove %1 recursively. Check permissions.").arg(path);
        }
      }

      if (!failure.isEmpty()) {
        QMessageBox::warning(&window, "Delete failed", failure);
      }
      if (QSettings().value("python/active_dist").toString() == path) {
        QSettings().remove("python/active_dist");
      }
      refreshPyApiList();
    });

  refreshPyApiList();
  QWidget *w5 = new QWidget();
  QVBoxLayout *l5 = new QVBoxLayout();

  QGroupBox *sshGroup = new QGroupBox("SSH / Remote Settings (Built-in)");
  QVBoxLayout *sshLayout = new QVBoxLayout();

  QPushButton *reloadSavedBtn = new QPushButton("Reload Saved Data");
  sshLayout->addWidget(reloadSavedBtn);

  QListWidget *remoteHostsList = new QListWidget();
  sshLayout->addWidget(new QLabel("Configured remote hosts (remembered):"));
  sshLayout->addWidget(remoteHostsList);

  QHBoxLayout *hostInputLayout = new QHBoxLayout();
  QLineEdit *remoteHostInput = new QLineEdit();
  remoteHostInput->setPlaceholderText("hash-gpu-server");
  QPushButton *addHostBtn = new QPushButton("Add Host");
  hostInputLayout->addWidget(remoteHostInput);
  hostInputLayout->addWidget(addHostBtn);
  sshLayout->addLayout(hostInputLayout);
  QPushButton *removeHostBtn = new QPushButton("Remove Selected Host");
  sshLayout->addWidget(removeHostBtn);

  // Per-host credential editor — shown/updated when a host is selected.
  QGroupBox *credGroup = new QGroupBox("Credentials for selected host");
  QFormLayout *credForm = new QFormLayout();
  QLineEdit *credUserEdit = new QLineEdit();
  credUserEdit->setPlaceholderText("username (e.g. os)");
  QLineEdit *credPassEdit = new QLineEdit();
  credPassEdit->setEchoMode(QLineEdit::Password);
  credPassEdit->setPlaceholderText("password or leave blank for key auth");
  credForm->addRow("User:", credUserEdit);
  credForm->addRow("Password:", credPassEdit);
  QHBoxLayout *credBtnLay = new QHBoxLayout();
  QPushButton *saveCredBtn  = new QPushButton("Save");
  QPushButton *clearCredBtn = new QPushButton("Clear");
  credBtnLay->addWidget(saveCredBtn);
  credBtnLay->addWidget(clearCredBtn);
  credBtnLay->addStretch();
  credForm->addRow(credBtnLay);
  credGroup->setLayout(credForm);
  credGroup->setEnabled(false);
  sshLayout->addWidget(credGroup);

  QHBoxLayout *keyInputLayout = new QHBoxLayout();
  QLineEdit *sshKeyPath = new QLineEdit();
  sshKeyPath->setPlaceholderText("/home/user/.ssh/id_rsa");
  QPushButton *addKeyBtn = new QPushButton("Add Key");
  keyInputLayout->addWidget(sshKeyPath);
  keyInputLayout->addWidget(addKeyBtn);
  sshLayout->addLayout(keyInputLayout);

  QListWidget *sshKeysList = new QListWidget();
  sshLayout->addWidget(new QLabel("Managed SSH keys:"));
  sshLayout->addWidget(sshKeysList);
  QPushButton *removeKeyBtn = new QPushButton("Remove Selected Key");
  sshLayout->addWidget(removeKeyBtn);

  sshGroup->setLayout(sshLayout);
  l5->addWidget(sshGroup);
  l5->addStretch();
  w5->setLayout(l5);
  const int homeTabIndex = tabs->addTab(homeHost, QStringLiteral("⌂"));
  tabs->setTabToolTip(homeTabIndex, "Home");
  const QColor tabIconColor = app.palette().color(QPalette::ButtonText);
  auto makeTabIcon = [tabIconColor](const std::function<void(QPainter &)> &draw) -> QIcon {
    QPixmap pm(22, 22);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(tabIconColor, 1.7));
    p.setBrush(Qt::NoBrush);
    draw(p);
    return QIcon(pm);
  };

  const QIcon healthCheckIcon = makeTabIcon([](QPainter &p) {
    QPainterPath tube;
    tube.moveTo(5, 3);
    tube.lineTo(5, 9);
    tube.cubicTo(5, 14, 14, 14, 14, 9);
    tube.lineTo(14, 3);
    p.drawPath(tube);
    p.drawEllipse(QPointF(14, 16), 3.0, 3.0);
    p.setBrush(p.pen().color());
    p.drawEllipse(QPointF(5, 3), 1.2, 1.2);
    p.drawEllipse(QPointF(14, 3), 1.2, 1.2);
  });

  const QIcon scenarioBuilderIcon = makeTabIcon([](QPainter &p) {
    p.setBrush(p.pen().color());
    QPolygonF peaks;
    peaks << QPointF(2, 19) << QPointF(8, 7) << QPointF(11, 12)
          << QPointF(15, 5) << QPointF(20, 19);
    p.drawPolygon(peaks);
  });

  const QIcon loggingIcon = makeTabIcon([](QPainter &p) {
    QPainterPath doc;
    doc.moveTo(4, 3);
    doc.lineTo(13, 3);
    doc.lineTo(18, 8);
    doc.lineTo(18, 19);
    doc.lineTo(4, 19);
    doc.closeSubpath();
    p.drawPath(doc);
    p.drawLine(QPointF(13, 3), QPointF(13, 8));
    p.drawLine(QPointF(13, 8), QPointF(18, 8));
    p.drawLine(QPointF(7, 11), QPointF(15, 11));
    p.drawLine(QPointF(7, 14), QPointF(15, 14));
    p.drawLine(QPointF(7, 17), QPointF(12, 17));
  });

  const int healthCheckTabIndex = tabs->addTab(healthCheckPage, healthCheckIcon, QString());
  tabs->setTabToolTip(healthCheckTabIndex, "Health Check");
  const int scenarioBuilderTabIndex = tabs->addTab(w3, scenarioBuilderIcon, QString());
  tabs->setTabToolTip(scenarioBuilderTabIndex, "Scenario Builder");

  const QIcon vehicleIcon = makeTabIcon([](QPainter &p) {
    QPen thin = p.pen();
    thin.setWidthF(1.1);
    p.setPen(thin);
    QPainterPath car;
    car.moveTo(5,  14);
    car.lineTo(5,  11);
    car.lineTo(8,  11);
    car.lineTo(9,  7);
    car.lineTo(13, 7);
    car.lineTo(14, 11);
    car.lineTo(17, 11);
    car.lineTo(17, 14);
    car.closeSubpath();
    p.drawPath(car);
    p.drawEllipse(QPointF(8.0,  15.0), 1.6, 1.6);
    p.drawEllipse(QPointF(14.0, 15.0), 1.6, 1.6);
  });
  tabs->setIconSize(QSize(22, 22));

  auto findUnrealEditorBin = [&]() -> QString {
    QStringList candidates;
    const QString ueEnv = QString::fromLocal8Bit(qgetenv("CARLA_UNREAL_ENGINE_PATH")).trimmed();
    if (!ueEnv.isEmpty())
      candidates << ueEnv + "/Engine/Binaries/Linux/UnrealEditor";
    const QString carla_root = carla_root_path ? carla_root_path->text().trimmed() : QString();
    if (!carla_root.isEmpty()) {
      candidates << carla_root + "/Engine/Binaries/Linux/UnrealEditor";
      QDir d(carla_root); d.cdUp();
      candidates << d.absolutePath() + "/Engine/Binaries/Linux/UnrealEditor";
      candidates << d.absolutePath() + "/UnrealEngine/Engine/Binaries/Linux/UnrealEditor";
    }
    for (const QString &p : candidates)
      if (QFileInfo(p).isExecutable()) return p;
    return QString();
  };
  auto findVehicleUproject = [&]() -> QString {
    QStringList roots;
    if (carla_root_path) roots << QDir::cleanPath(carla_root_path->text().trimmed());
    {
      QDir d(QCoreApplication::applicationDirPath());
      for (int i = 0; i < 6; ++i) { roots << d.absolutePath(); if (!d.cdUp()) break; }
    }
    const QString src = QString::fromLocal8Bit(qgetenv("CARLA_SRC_ROOT")).trimmed();
    if (!src.isEmpty()) roots << QDir::cleanPath(src);

    auto hasVehicleImporter = [](const QString &uproj) {
      const QDir d(QFileInfo(uproj).absolutePath());
      return QFileInfo(d.absoluteFilePath(
          "Plugins/CarlaTools/Source/CarlaTools/Public/VehicleImporter.h")).isFile();
    };
    auto hasCarlaPlugin = [](const QString &uproj) {
      const QDir d(QFileInfo(uproj).absolutePath());
      return QFileInfo(d.absoluteFilePath("Plugins/Carla/Carla.uplugin")).isFile();
    };
    QString carla_only, anyUproject;
    for (const QString &root : roots) {
      for (const QString &c : {
          root + "/Unreal/CarlaUnreal/CarlaUnreal.uproject",
          root + "/Unreal/CarlaUE4/CarlaUE4.uproject",
      }) {
        if (!QFileInfo(c).isFile()) continue;
        if (hasCarlaPlugin(c) && hasVehicleImporter(c)) return c;
        if (carla_only.isEmpty()   && hasCarlaPlugin(c)) carla_only   = c;
        if (anyUproject.isEmpty())                       anyUproject = c;
      }
    }
    return !carla_only.isEmpty() ? carla_only : anyUproject;
  };

  auto findCarlaRootForPkg = [&]() -> QString {
    return carla_root_path ? carla_root_path->text().trimmed() : QString();
  };
  auto request_start_carla = [startBtn]() {
    if (startBtn && startBtn->isEnabled()) startBtn->click();
  };
  auto *vehicleImportContainer = new carla_studio::vehicle_import::VehicleImportContainer(
      findUnrealEditorBin, findVehicleUproject, findCarlaRootForPkg,
      request_start_carla);
  vehicleImportContainer->setVisible(false);
  bool vehicleImportTabVisible = false;
  auto setVehicleImportTabVisible = [&, vehicleImportContainer, vehicleIcon](bool on) {
    if (on == vehicleImportTabVisible) return;
    vehicleImportTabVisible = on;
    if (on) {
      vehicleImportContainer->setVisible(true);
      const int idx = tabs->addTab(vehicleImportContainer, vehicleIcon, QString());
      tabs->setTabToolTip(idx, "Vehicle Import");
      tabs->setCurrentIndex(idx);
    } else {
      const int idx = tabs->indexOf(vehicleImportContainer);
      if (idx >= 0) tabs->removeTab(idx);
      vehicleImportContainer->setVisible(false);
    }
  };
  const int loggingTabIndex = -1;
  Q_UNUSED(loggingIcon);

  const QIcon cameraIcon = makeTabIcon([](QPainter &p) {
    QPainterPath body;
    body.addRoundedRect(2.5, 7, 17, 11, 2, 2);
    p.drawPath(body);
    QPainterPath bump;
    bump.addRect(8, 4, 6, 3);
    p.drawPath(bump);
    p.setBrush(p.pen().color());
    p.drawEllipse(QPointF(11, 13), 3.0, 3.0);
    p.setBrush(Qt::NoBrush);
  });

  class SnippingOverlay : public QWidget {
   public:
    std::function<void(const QRect &)> onSelected;
    QPixmap capturedDesktop;
    QPoint pressPt;
    QRect  selection;
    bool   dragging = false;
    SnippingOverlay() {
      setWindowFlags(Qt::FramelessWindowHint
                     | Qt::WindowStaysOnTopHint
                     | Qt::Tool);
      setAttribute(Qt::WA_DeleteOnClose);
      setCursor(Qt::CrossCursor);
      setMouseTracking(true);
    }
    void paintEvent(QPaintEvent *) override {
      QPainter p(this);
      if (!capturedDesktop.isNull()) {
        p.drawPixmap(rect(), capturedDesktop);
      } else {
        p.fillRect(rect(), QColor(20, 20, 24));
      }
      const QColor dim(0, 0, 0, 100);
      if (selection.isNull()) {
        p.fillRect(rect(), dim);
        p.setPen(QColor(255, 255, 255, 230));
        QFont f = p.font(); f.setPointSize(11); p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter,
                   QStringLiteral("Drag to select a region · Esc / right-click to cancel"));
      } else {
        QRegion outside(rect());
        outside -= selection;
        for (const QRect &r : outside) p.fillRect(r, dim);
        p.setPen(QPen(QColor(47, 166, 107), 2));
        p.drawRect(selection);
        p.setPen(QColor(255, 255, 255));
        p.setBrush(QColor(0, 0, 0, 160));
        const QString label = QString("%1 × %2").arg(selection.width()).arg(selection.height());
        const QRect badge(selection.left() + 4, selection.top() + 4, 90, 20);
        p.drawRect(badge);
        p.drawText(badge, Qt::AlignCenter, label);
      }
    }
    void mousePressEvent(QMouseEvent *e) override {
      if (e->button() == Qt::LeftButton) {
        pressPt = e->pos();
        selection = QRect(pressPt, QSize(0, 0));
        dragging = true;
        update();
      } else if (e->button() == Qt::RightButton) {
        close();
      }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
      if (dragging) {
        selection = QRect(pressPt, e->pos()).normalized();
        update();
      }
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
      if (e->button() != Qt::LeftButton || !dragging) return;
      dragging = false;
      const QRect localSel = selection;
      hide();
      if (localSel.width() >= 5 && localSel.height() >= 5 && onSelected) {
        const QRect global(mapToGlobal(localSel.topLeft()), localSel.size());
        onSelected(global);
      }
      close();
    }
    void keyPressEvent(QKeyEvent *e) override {
      if (e->key() == Qt::Key_Escape) close();
    }
  };

  QToolButton *snipBtn = new QToolButton();
  snipBtn->setIcon(cameraIcon);
  snipBtn->setAutoRaise(true);
  snipBtn->setIconSize(QSize(20, 20));
  snipBtn->setToolTip("Snip a screen region - drag to select, the result is "
                      "saved to /tmp/carla_studio_v…/<date>/snippets/ and "
                      "copied to the clipboard.");
  snipBtn->setFixedSize(28, 28);

  QLabel *docsLink = new QLabel(QStringLiteral(
    "<a href='https://carla.readthedocs.io/en/latest/tuto_content_authoring_vehicles/'"
    " style='color:#9BA3B5;'>guide</a>"));
  docsLink->setOpenExternalLinks(true);
  docsLink->setAlignment(Qt::AlignCenter);
  docsLink->setStyleSheet("font-size: 10px;");
  docsLink->setMinimumWidth(28);
  docsLink->setToolTip("Content authoring guide - supported formats and conversion tips.");
  docsLink->setVisible(false);

  QWidget *cornerBox = new QWidget();
  QVBoxLayout *cornerLayout = new QVBoxLayout(cornerBox);
  cornerLayout->setContentsMargins(0, 1, 4, 1);
  cornerLayout->setSpacing(0);
  cornerLayout->addStretch();
  cornerLayout->addWidget(snipBtn,  0, Qt::AlignHCenter);
  cornerLayout->addWidget(docsLink, 0, Qt::AlignHCenter);
  cornerLayout->addStretch();
  tabs->setCornerWidget(cornerBox, Qt::TopRightCorner);

  QObject::connect(snipBtn, &QToolButton::clicked, &window,
                    [&, versionStr = QString(CARLA_STUDIO_VERSION_STRING),
                      cameraIcon]() {
    snipBtn->setEnabled(false);
    snipBtn->setIcon(QIcon());
    snipBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
    snipBtn->setText("3");
    snipBtn->setToolTip("Capturing in 3…");
    auto remaining = std::make_shared<int>(3);
    auto *countdownTimer = new QTimer(&window);
    countdownTimer->setInterval(1000);
    QObject::connect(countdownTimer, &QTimer::timeout, &window,
                      [remaining, snipBtn, countdownTimer, cameraIcon]() {
      *remaining -= 1;
      if (*remaining > 0) {
        snipBtn->setText(QString::number(*remaining));
        snipBtn->setToolTip(QString("Capturing in %1…").arg(*remaining));
      } else {
        countdownTimer->stop();
        countdownTimer->deleteLater();
        snipBtn->setText(QString());
        snipBtn->setToolButtonStyle(Qt::ToolButtonIconOnly);
        snipBtn->setIcon(cameraIcon);
        snipBtn->setEnabled(true);
        snipBtn->setToolTip("Snip a screen region - drag to select, the "
                            "result is saved + copied to the clipboard.");
      }
    });
    countdownTimer->start();
    QTimer::singleShot(3000, &window, [&, versionStr]() {
    const QRect virt = QApplication::primaryScreen()->virtualGeometry();
    QPixmap fullShot = QApplication::primaryScreen()->grabWindow(
        0, virt.x(), virt.y(), virt.width(), virt.height());

    auto *ov = new SnippingOverlay();
    ov->capturedDesktop = fullShot;
    ov->setGeometry(virt);
    ov->onSelected = [&, versionStr, fullShot, virt](const QRect &globalRect) {
      const QRect localInShot = globalRect.translated(-virt.topLeft());
      QPixmap shot = fullShot.copy(localInShot);
      if (shot.isNull()) {
        QMessageBox::warning(&window, "Snip failed",
                              "Could not capture the selected region.");
        return;
      }

      const QString dirSuffix = QString(versionStr).replace('.', '-');
      const QString date = QDate::currentDate().toString("yyyy-MM-dd");
      const QString out_dir = QString("/tmp/carla_studio_v%1/%2/snippets")
                               .arg(dirSuffix, date);
      QDir().mkpath(out_dir);
      const QString stamp = QDateTime::currentDateTime().toString("HH-mm-ss");
      const QString outPath = out_dir + "/snippet-" + stamp + ".png";
      const bool savedOk = shot.save(outPath, "PNG");
      if (savedOk) {
        QApplication::clipboard()->setPixmap(shot);
      }

      QMessageBox box(&window);
      box.setIcon(QMessageBox::Information);
      box.setWindowTitle("Snippet captured");
      box.setText(savedOk
        ? QString("Saved to:\n%1\n\n(also copied to clipboard)").arg(outPath)
        : QString("Captured to clipboard, but couldn't write %1").arg(outPath));
      box.setStandardButtons(QMessageBox::Ok);
      box.exec();
    };
    ov->show();
    ov->raise();
    ov->activateWindow();
    });
  });

  {
#ifndef CARLA_STUDIO_VERSION_STRING
#define CARLA_STUDIO_VERSION_STRING "0.0.0-untagged"
#endif
    QLabel *versionLabel = new QLabel(
      QStringLiteral("v") + QStringLiteral(CARLA_STUDIO_VERSION_STRING));
    versionLabel->setAlignment(Qt::AlignVCenter | Qt::AlignRight);
    versionLabel->setContextMenuPolicy(Qt::PreventContextMenu);
    versionLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    versionLabel->setStyleSheet(
      "QLabel { color: #888; padding: 4px 10px 4px 10px; font-size: 11px; }"
      "QLabel:hover { color: #444; }");
    QString changelog;
    {
      QFile cf(":/meta/CHANGELOG.md");
      if (cf.open(QIODevice::ReadOnly)) {
        changelog = QString::fromUtf8(cf.readAll());
      }
    }
    if (changelog.isEmpty()) {
      changelog = QStringLiteral(
        "CARLA Studio v") + QStringLiteral(CARLA_STUDIO_VERSION_STRING)
        + QStringLiteral("\n\n(changelog resource missing)");
    }
    if (changelog.size() > 6000) {
      changelog = changelog.left(5950)
                + QStringLiteral("\n\n…(see Apps/CarlaStudio/CHANGELOG.md for full history)");
    }
    versionLabel->setToolTip(
      "<pre>" + changelog.toHtmlEscaped() + "</pre>"
      "<br><i>Left-click: capture debug bundle (logs + screenshots) to "
      "/tmp/carla_studio_v…/&lt;date&gt;/<br>"
      "Right-click: open pre-filled GitHub issue on carla-simulator/carla</i>");
    versionLabel->setCursor(Qt::PointingHandCursor);
    window.menuBar()->setCornerWidget(versionLabel, Qt::TopRightCorner);

    class VersionLabelClickFilter : public QObject {
     public:
      std::function<void()> onLeftClick;
      std::function<void()> onRightClick;
      bool eventFilter(QObject *, QEvent *e) override {
        if (e->type() == QEvent::MouseButtonPress) {
          auto *me = static_cast<QMouseEvent *>(e);
          if (me->button() == Qt::LeftButton || me->button() == Qt::RightButton) {
            return true;
          }
        }
        if (e->type() == QEvent::MouseButtonRelease) {
          auto *me = static_cast<QMouseEvent *>(e);
          if (me->button() == Qt::LeftButton  && onLeftClick)  onLeftClick();
          else if (me->button() == Qt::RightButton && onRightClick) onRightClick();
          return true;
        }
        if (e->type() == QEvent::ContextMenu) {
          if (onRightClick) onRightClick();
          return true;
        }
        return false;
      }
    };

    auto captureDebugBundle = [&, versionStr = QString(CARLA_STUDIO_VERSION_STRING)]() {
      const QString dirSuffix = QString(versionStr).replace('.', '-');
      const QString date = QDate::currentDate().toString("yyyy-MM-dd");
      const QString out_dir = QString("/tmp/carla_studio_v%1/%2").arg(dirSuffix, date);
      if (!QDir().mkpath(out_dir)) {
        QMessageBox::warning(&window, "Capture failed",
                             "Couldn't create " + out_dir);
        return;
      }
      const int prevTab = tabs->currentIndex();
      QStringList captured;
      for (int i = 0; i < tabs->count(); ++i) {
        tabs->setCurrentIndex(i);
        QApplication::processEvents();
        QString name = tabs->tabToolTip(i).isEmpty() ? tabs->tabText(i)
                                                      : tabs->tabToolTip(i);
        name.replace(QRegularExpression("[^A-Za-z0-9_]+"), "_");
        if (name.isEmpty()) name = QString("tab_%1").arg(i);
        const QString shotPath = QString("%1/tab-%2-%3.png").arg(out_dir, QString::number(i), name);
        if (window.grab().save(shotPath, "PNG")) captured.append(shotPath);
      }
      tabs->setCurrentIndex(prevTab);
      QApplication::processEvents();
      const QString fullPath = out_dir + "/window-full.png";
      if (window.grab().save(fullPath, "PNG")) captured.append(fullPath);

      QFile hi(out_dir + "/host_info.txt");
      if (hi.open(QIODevice::WriteOnly)) {
        QTextStream s(&hi);
        s << "CARLA Studio v" << versionStr << "\n";
        s << "Captured: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n\n";
        s << "[Qt]\n";
        s << "kernel: " << QSysInfo::kernelType() << " " << QSysInfo::kernelVersion() << "\n";
        s << "product: " << QSysInfo::prettyProductName() << "\n";
        s << "arch: " << QSysInfo::currentCpuArchitecture() << "\n\n";
        s << "[CARLA]\n";
        s << "CARLA_ROOT: " << carla_root_path->text().trimmed() << "\n";
        s << "rootConfiguredOk: " << (rootConfiguredOk ? "yes" : "no") << "\n";
        s << "detectedEngineLabel: " << detectedEngineLabel << "\n";
        s << "g_reportedSimVersion: "
          << (g_reportedSimVersion.isEmpty() ? "(unknown)" : g_reportedSimVersion) << "\n";
        s << "g_sdkVersionMismatch: " << (g_sdkVersionMismatch ? "yes" : "no") << "\n\n";
        auto runOne = [&](const QString &heading, const QString &cmd) {
          QProcess p;
          p.start("/bin/bash", QStringList() << "-lc" << cmd);
          p.waitForFinished(2500);
          s << "[" << heading << "]\n"
            << QString::fromLocal8Bit(p.readAllStandardOutput()) << "\n";
        };
        runOne("uname",       "uname -a");
        runOne("os-release",  "cat /etc/os-release 2>/dev/null | head -8");
        runOne("nvidia-smi",  "nvidia-smi --query-gpu=name,driver_version,memory.total --format=csv 2>/dev/null");
        runOne("docker",      "docker --version 2>/dev/null; docker info 2>&1 | head -10");
        runOne("python3",     "python3 -V 2>&1; python3 -c 'import carla; print(\"carla\", carla.__version__)' 2>&1");
        runOne("ros",         "ros2 --version 2>&1; echo ROS_DISTRO=${ROS_DISTRO}");
      }
      if (libcarlaLogLinesPtr && !libcarlaLogLinesPtr->isEmpty()) {
        QFile rl(out_dir + "/runtime.log");
        if (rl.open(QIODevice::WriteOnly)) {
          QTextStream(&rl) << libcarlaLogLinesPtr->join("\n");
        }
      }
      QMessageBox::information(&window, "Debug bundle captured",
        QString("Saved %1 file%2 to:\n%3")
          .arg(captured.size() + 1)
          .arg(captured.size() + 1 == 1 ? "" : "s")
          .arg(out_dir));
    };

    auto openGitHubIssue = [&, versionStr = QString(CARLA_STUDIO_VERSION_STRING)]() {
      const QString dirSuffix = QString(versionStr).replace('.', '-');
      const QString today = QDate::currentDate().toString("yyyy-MM-dd");
      const QString carla_root = carla_root_path->text().trimmed();
      const QString simVer = g_reportedSimVersion.isEmpty()
                               ? QStringLiteral("unknown")
                               : g_reportedSimVersion;
      const QString body = QString(
        "## CARLA Studio version\n"
        "v%1\n\n"
        "## Host\n"
        "- OS: %2\n"
        "- Arch: %3\n"
        "- Kernel: %4 %5\n\n"
        "## CARLA install\n"
        "- CARLA_ROOT: `%6`\n"
        "- Configured: %7\n"
        "- Engine: %8\n"
        "- Detected sim version: %9\n\n"
        "## Steps to reproduce\n"
        "1. \n2. \n3. \n\n"
        "## Expected behavior\n\n"
        "## Actual behavior\n\n"
        "## Logs / screenshots\n"
        "Attach files from `/tmp/carla_studio_v%10/%11/` "
        "(captured by **left-clicking the version label** in the menu bar).\n")
        .arg(versionStr,
             QSysInfo::prettyProductName(),
             QSysInfo::currentCpuArchitecture(),
             QSysInfo::kernelType(), QSysInfo::kernelVersion(),
             carla_root.isEmpty() ? QStringLiteral("(not set)") : carla_root,
             rootConfiguredOk ? QStringLiteral("yes") : QStringLiteral("no"),
             detectedEngineLabel,
             simVer,
             dirSuffix, today);

      QUrl url(QStringLiteral("https://github.com/carla-simulator/carla/issues/new"));
      QUrlQuery q;
      q.addQueryItem("title", QString("[Studio v%1] ").arg(versionStr));
      q.addQueryItem("body", body);
      q.addQueryItem("labels", "studio");
      url.setQuery(q);
      QDesktopServices::openUrl(url);
    };

    auto *clickFilter = new VersionLabelClickFilter();
    clickFilter->setParent(versionLabel);
    clickFilter->onLeftClick  = captureDebugBundle;
    clickFilter->onRightClick = openGitHubIssue;
    versionLabel->installEventFilter(clickFilter);
  }

  QAction *toggleHealthCheckAction = nullptr;
  QAction *toggleScenarioBuilderAction = nullptr;
  QAction *toggleLoggingAction = nullptr;

  QMenu *toolsMenu = window.menuBar()->addMenu("Menu");
  toggleScenarioBuilderAction = toolsMenu->addAction("Scenario Builder");
  toggleScenarioBuilderAction->setCheckable(true);
  toggleScenarioBuilderAction->setChecked(false);
  QAction *toggleScenarioReconstructionAction = toolsMenu->addAction("Scenario Re-Construction");
  toggleScenarioReconstructionAction->setCheckable(true);
  toggleScenarioReconstructionAction->setChecked(false);
  QAction *toggleLeaderboardAction = toolsMenu->addAction("Leaderboard");
  toggleLeaderboardAction->setCheckable(true);
  toggleLeaderboardAction->setChecked(false);
  QAction *toggleTestingAction = new QAction("Testing", &window);
  toggleTestingAction->setCheckable(true);
  toggleTestingAction->setChecked(false);
  toggleLoggingAction = new QAction("Logging", &window);
  toggleLoggingAction->setCheckable(true);
  toggleLoggingAction->setChecked(false);
  QMenu *cfgMenu = window.menuBar()->addMenu("Cfg");
  QMenu *previewsMenu = cfgMenu->addMenu("Previews");
  QAction *previewApplyDefaultPresetAct = previewsMenu->addAction("Default");
  previewsMenu->addSeparator();
  QAction *previewAddEmptySlotAct = previewsMenu->addAction("Add Empty Slot");
  QAction *previewApplyCrossPresetAct = previewsMenu->addAction("BEV + Fisheye Cross (5x4)");
  QAction *previewApplyCabinPresetAct = previewsMenu->addAction("Apply BEV + Cabin 6-Cam (5x4)");
  QAction *previewClearLayoutAct = previewsMenu->addAction("Clear Preview Layout");
  QObject::connect(previewApplyDefaultPresetAct, &QAction::triggered, &window, [&]() {
    applyBevFisheyeCrossPreset();
  });
  QObject::connect(previewAddEmptySlotAct, &QAction::triggered, &window, [&]() {
    addEmptyPreviewSlot();
  });
  QObject::connect(previewApplyCrossPresetAct, &QAction::triggered, &window, [&]() {
    applyBevFisheyeCrossPreset();
  });
  QObject::connect(previewApplyCabinPresetAct, &QAction::triggered, &window, [&]() {
    applyBevCabinSixCamPreset();
  });
  QObject::connect(previewClearLayoutAct, &QAction::triggered, &window, [&]() {
    clearPreviewLayout(true);
  });
  // Sensor presets live with the sensors (Sense › Cfg); the Previews window shows what they add.
  QMenu *sensorPresetsMenu = senseCfgMenu->addMenu(QStringLiteral("Sensor presets"));
  sensorPresetsMenu->addAction(QStringLiteral("BEV + Fisheye Cross"), &window, [&]() { applyBevFisheyeCrossPreset(); });
  sensorPresetsMenu->addAction(QStringLiteral("BEV + Cabin 6-Cam"), &window, [&]() { applyBevCabinSixCamPreset(); });
  // Sensor sets modelled on the rigs self-driving and ADAS cars carry, built from the sensors Sense
  // offers. Choosing one replaces the Sense selection with that set (counts included); directional
  // sensors get one mount per direction. Previews stay the user's choice.
  auto applySensorSet = [&](const QList<QPair<QString, int>> &set) {
    struct Category {
      std::vector<QCheckBox *> *checks;
      std::vector<QLabel *> *countLabels;
      std::vector<int> *counts;
      QLabel *total;
    };
    const Category categories[] = {
      {&cameraChecks, &cameraSensorCountLabels, &cameraSensorCounts, cameraCountLabel},
      {&radarChecks,  &radarSensorCountLabels,  &radarSensorCounts,  radarCountLabel},
      {&lidarChecks,  &lidarSensorCountLabels,  &lidarSensorCounts,  lidarCountLabel},
      {&navChecks,    &navSensorCountLabels,    &navSensorCounts,    navCountLabel},
      {&gtChecks,     &gtSensorCountLabels,     &gtSensorCounts,     gtCountLabel},
      {&sonarChecks,  &sonarSensorCountLabels,  &sonarSensorCounts,  sonarCountLabel},
    };
    QMap<QString, int> wanted;
    for (const auto &entry : set) wanted.insert(entry.first, entry.second);
    for (const Category &c : categories) {
      int total = 0;
      for (size_t i = 0; i < c.checks->size(); ++i) {
        QCheckBox *check = (*c.checks)[i];
        if (!check) continue;
        const QString sn = check->property("sensor_name").toString();
        const int n = wanted.value(sn, 0);
        if (n > 0) {
          (*c.counts)[i] = n;
          const QStringList directions = kDirectionalSensors.value(sn);
          for (int inst = 1; inst <= std::min<int>(n, int(directions.size())); ++inst)
            sensor_mount_configs[sensor_mount_key(sn, inst)] = directionalMountFor(directions[inst - 1]);
          if (sn == QLatin1String("Sonar") && n > int(directions.size())) {
            // More sonars than sides: the 12-sensor bumper ring, one mount per position.
            for (int inst = 1; inst <= std::min(n, 12); ++inst) {
              const UltrasonicSpot &u = kUltrasonic12[inst - 1];
              SensorMountConfig m;
              m.framePreset = "Vehicle Center";
              m.tx = u.x; m.ty = u.y; m.tz = 0.5; m.rx = 0.0; m.ry = 0.0; m.rz = u.yaw;
              sensor_mount_configs[sensor_mount_key(sn, inst)] = m;
            }
          }
        }
        check->setChecked(n > 0);   // its toggle handler enables the configure button and counts
        sensor_instance_count[sn] = n;
        (*c.countLabels)[i]->setText(QString("x%1").arg(n));
        total += n;
      }
      c.total->setText(QString("×%1").arg(total));
    }
  };
  // Opens a preset's previews in the Previews window at the given grid cells, as the layout presets
  // above do. Replaces the previews already open.
  struct PresetTile { const char *name; int row; int col; };
  auto openPresetPreviews = [&](const QList<PresetTile> &tiles) {
    clearPreviewLayout(true);
    previewAutoLayout = false;
    QStringList names;
    for (const PresetTile &t : tiles) {
      const QString name = QString::fromUtf8(t.name);
      names << name;
      previewTileOrder << name;
      placePreviewTileAt(name, t.row, t.col);
    }
    previewDock->show();
    previewDock->raise();
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    tryConnectForPreviews(-1);
    int spawnIdx = 0;
    for (const QString &name : names) {
      QTimer::singleShot(spawnIdx * 350, &window, [&, name]() { startSensorPreview(name); });
      ++spawnIdx;
    }
#else
    for (const QString &name : names)
      if (QLabel *sink = previewImageSinks.value(name, nullptr)) sink->setText("LibCarla unavailable\nin this build");
#endif
  };
  sensorPresetsMenu->addSeparator();
  const struct {
    const char *name; const char *tip; QList<QPair<QString, int>> set; QList<PresetTile> tiles;
  } sensorSets[] = {
    {"ADAS L2 (camera + front radar)",
     "Lane keeping and adaptive cruise: one forward camera, front and long-range radar, GNSS and IMU.",
     {{"RGB", 1}, {"Front", 1}, {"Long-Range", 1}, {"GNSS", 1}, {"IMU", 1}},
     {{"Camera Front", 0, 0}, {"Long-Range", 0, 1}, {"Front", 1, 0}, {"Ego Bird Eye", 1, 1}}},
    {"Camera-only surround (vision-only cars)",
     "Eight cameras around the car and no radar or lidar: four directional cameras and four fisheyes.",
     {{"RGB", 4}, {"Fisheye", 4}, {"GNSS", 1}, {"IMU", 1}},
     {{"Camera Left", 0, 0}, {"Camera Front", 0, 1}, {"Camera Right", 0, 2},
      {"Fisheye Left", 1, 0}, {"Fisheye Front", 1, 1}, {"Fisheye Right", 1, 2},
      {"Fisheye Rear", 2, 0}, {"Camera Rear", 2, 1}, {"Ego Bird Eye", 2, 2}}},
    {"Highway pilot L3",
     "Forward lidar, long-range and front radar, a forward camera, GNSS and IMU.",
     {{"Ray Cast", 1}, {"Long-Range", 1}, {"Front", 1}, {"RGB", 1}, {"GNSS", 1}, {"IMU", 1}},
     {{"Camera Front", 0, 0}, {"Ray Cast", 0, 1}, {"Long-Range", 1, 0}, {"Front", 1, 1}}},
    {"Robotaxi L4 (360° lidar + cameras + radar)",
     "A roof 360° lidar, cameras on every side, front, rear and long-range radar, GNSS and IMU.",
     {{"Roof 360", 1}, {"RGB", 4}, {"Front", 1}, {"Rear", 1}, {"Long-Range", 1}, {"GNSS", 1}, {"IMU", 1}},
     {{"Roof 360", 0, 0}, {"Camera Front", 0, 1}, {"Long-Range", 0, 2},
      {"Camera Left", 1, 0}, {"Ego Bird Eye", 1, 1}, {"Camera Right", 1, 2},
      {"Front", 2, 0}, {"Camera Rear", 2, 1}, {"Rear", 2, 2}}},
    {"Surround parking (fisheyes + 12 ultrasonics)",
     "Automated parking: four fisheyes for the surround view and the 12-sensor ultrasonic ring.",
     {{"Fisheye", 4}, {"Sonar", 12}},
     {{"Ultrasonic Ring", 0, 0}, {"Fisheye Front", 0, 1}, {"Fisheye Left", 1, 0}, {"Ego Bird Eye", 1, 1},
      {"Fisheye Right", 1, 2}, {"Fisheye Rear", 2, 1}}},
    {"Park assist (12 ultrasonics)",
     "The park-distance ring production cars carry: six ultrasonic sensors in each bumper, 4.5 m range.",
     {{"Sonar", 12}},
     {{"Ultrasonic Ring", 0, 0}, {"Ego Bird Eye", 0, 1}}},
    {"Driver monitoring",
     "A forward camera, and a cabin camera on the driver (shown in the Previews window).",
     {{"RGB", 1}},
     {{"Camera Cabin", 0, 0}, {"Camera Front", 0, 1}}},
    {"Perception ground truth (training data)",
     "Labels for training: depth, semantic and instance segmentation, a forward camera, and the "
     "collision, lane-invasion and obstacle events.",
     {{"RGB", 1}, {"Depth", 1}, {"Semantic Seg", 1}, {"Instance Seg", 1},
      {"Collision", 1}, {"Lane Invasion", 1}, {"Obstacle", 1}},
     {{"RGB", 0, 0}, {"Depth", 0, 1}, {"Semantic Seg", 1, 0}, {"Instance Seg", 1, 1}}},
  };
  for (const auto &s : sensorSets) {
    const QList<QPair<QString, int>> set = s.set;
    const QList<PresetTile> tiles = s.tiles;
    QAction *act = sensorPresetsMenu->addAction(QString::fromUtf8(s.name), &window, [&, set, tiles]() {
      applySensorSet(set);
      openPresetPreviews(tiles);
    });
    act->setToolTip(QString::fromUtf8(s.tip));
  }
  sensorPresetsMenu->setToolTipsVisible(true);
  // Sense › Cfg › Generate code: the rig set up here, or a DBC file, as source code from editable
  // templates (src/codegen/templates). "Copy the templates to edit" puts them in a folder; from then
  // on Studio uses that folder's files wherever they exist.
  QMenu *codegenMenu = senseCfgMenu->addMenu(QStringLiteral("Generate code"));
  auto codegenTemplateDir = []() { return QSettings().value("codegen/templates_dir").toString(); };
  auto showGenerated = [&window](const QString &title, const QString &outDir, const QStringList &written) {
    QMessageBox box(&window);
    box.setWindowTitle(title);
    box.setText(QString("%1 files written to\n%2").arg(written.size()).arg(QDir::toNativeSeparators(outDir)));
    QStringList names;
    for (const QString &f : written) names << QDir(outDir).relativeFilePath(f);
    box.setDetailedText(names.join('\n'));
    QPushButton *open = box.addButton(QStringLiteral("Open folder"), QMessageBox::ActionRole);
    box.addButton(QMessageBox::Close);
    box.exec();
    if (box.clickedButton() == open) QDesktopServices::openUrl(QUrl::fromLocalFile(outDir));
  };
  // The rig as Sense and Assembly have it: every ticked sensor and instance, its mount in CARLA's
  // actor frame, and its Sensor Characteristics.
  auto buildRig = [&]() {
    studio::codegen::Rig rig;
    rig.vehicle = QSettings().value("vehicle/blueprint", rig.vehicle).toString().trimmed();
    const struct { std::vector<QCheckBox *> *checks; std::vector<int> *counts; } categories[] = {
      {&cameraChecks, &cameraSensorCounts}, {&radarChecks, &radarSensorCounts}, {&lidarChecks, &lidarSensorCounts},
      {&navChecks, &navSensorCounts}, {&gtChecks, &gtSensorCounts}, {&sonarChecks, &sonarSensorCounts},
    };
    QSet<QString> ids;
    QSettings attrStore;
    for (const auto &c : categories) {
      for (size_t i = 0; i < c.checks->size(); ++i) {
        QCheckBox *check = (*c.checks)[i];
        if (!check || !check->isChecked()) continue;
        const QString sn = check->property("sensor_name").toString();
        const int count = std::max(1, (*c.counts)[i]);
        const QStringList directions = kDirectionalSensors.value(sn);
        // Fisheye is a 120° RGB camera in CARLA (Studio applies the fisheye look in software).
        QString blueprint = kSensorCatalog.value(sn).blueprintId;
        if (blueprint.isEmpty() || blueprint == QLatin1String("sensor.camera.rgb_fisheye")) blueprint = QStringLiteral("sensor.camera.rgb");
        QList<QPair<QString, QString>> attrs;
        for (const SensorAttrSpec &a : sensorAttributeSpecs(sn)) {
          const double v = attrStore.value(QString("sensorAttrs/%1/%2").arg(sn, QLatin1String(a.name)), a.def).toDouble();
          attrs.append({QString::fromLatin1(a.name),
                        a.type == 'b' ? QString(v != 0.0 ? "true" : "false")
                        : a.type == 'i' ? QString::number(qint64(v)) : QString::number(v, 'g', 10)});
        }
        for (int inst = 1; inst <= count; ++inst) {
          const QString key = sensor_mount_key(sn, inst);
          const SensorMountConfig m = sensor_mount_configs.contains(key) ? sensor_mount_configs.value(key)
                                                                         : getOrCreateSensorMount(sn);
          const auto origin = frameOriginRearBaselink(m.framePreset);
          const auto centre = frameOriginRearBaselink(QStringLiteral("Vehicle Center"));
          studio::codegen::RigSensor s;
          const QString label = inst <= directions.size() ? directions[inst - 1]
                              : (count > 1 ? QString("%1 %2").arg(sn).arg(inst) : sn);
          s.id = studio::codegen::identifier(label);
          for (int n = 2; ids.contains(s.id); ++n) s.id = studio::codegen::identifier(label) + QString("_%1").arg(n);
          ids.insert(s.id);
          s.sense = sn;
          s.blueprint = blueprint;
          s.x = origin.first + m.tx - centre.first;
          s.y = m.ty;
          s.z = origin.second + m.tz - centre.second;
          s.roll = m.rx; s.pitch = m.ry; s.yaw = m.rz;
          s.attributes = attrs;
          rig.sensors.append(s);
        }
      }
    }
    return rig;
  };
  codegenMenu->addAction(QStringLiteral("Sensor rig: Python, C++ and ROS 2…"), &window, [&, buildRig, codegenTemplateDir, showGenerated]() {
    const studio::codegen::Rig rig = buildRig();
    if (rig.sensors.isEmpty()) {
      QMessageBox::information(&window, QStringLiteral("Generate code"), QStringLiteral("Tick at least one sensor in Sense first."));
      return;
    }
    const QString outDir = QFileDialog::getExistingDirectory(&window, QStringLiteral("Folder for the generated sensor-rig code"),
        QSettings().value("codegen/last_out", QDir::homePath()).toString());
    if (outDir.isEmpty()) return;
    QSettings().setValue("codegen/last_out", outDir);
    QString error;
    QStringList written;
    const auto files = studio::codegen::generate("sensor_rig", studio::codegen::rigContext(rig), codegenTemplateDir(), &error);
    QFile rigFile(QDir(outDir).filePath("rig.json"));   // read back by `carla-studio codegen sensor-rig --rig`
    if (files.isEmpty() || !studio::codegen::writeFiles(files, outDir, &written, &error)
        || !rigFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      QMessageBox::warning(&window, QStringLiteral("Generate code"), error.isEmpty() ? QStringLiteral("Cannot write rig.json") : error);
      return;
    }
    rigFile.write(QJsonDocument(studio::codegen::rigToJson(rig)).toJson(QJsonDocument::Indented));
    written << rigFile.fileName();
    showGenerated(QStringLiteral("Sensor rig code"), outDir, written);
  });
  codegenMenu->addAction(QStringLiteral("CAN codec from a DBC file…"), &window, [&, codegenTemplateDir, showGenerated]() {
    const QString dbcPath = QFileDialog::getOpenFileName(&window, QStringLiteral("DBC file"),
        QSettings().value("codegen/last_dbc", QDir::homePath()).toString(), QStringLiteral("DBC (*.dbc);;All files (*)"));
    if (dbcPath.isEmpty()) return;
    QSettings().setValue("codegen/last_dbc", QFileInfo(dbcPath).absolutePath());
    QFile in(dbcPath);
    studio::codegen::Dbc dbc;
    QString error;
    if (!in.open(QIODevice::ReadOnly) || !studio::codegen::parseDbc(QString::fromLatin1(in.readAll()), &dbc, &error)) {
      QMessageBox::warning(&window, QStringLiteral("Generate code"), QString("%1: %2").arg(QFileInfo(dbcPath).fileName(), error.isEmpty() ? QStringLiteral("cannot read") : error));
      return;
    }
    const QString outDir = QFileDialog::getExistingDirectory(&window, QStringLiteral("Folder for the generated codec"),
        QSettings().value("codegen/last_out", QFileInfo(dbcPath).absolutePath()).toString());
    if (outDir.isEmpty()) return;
    QSettings().setValue("codegen/last_out", outDir);
    QStringList written;
    const auto files = studio::codegen::generate("dbc_codec",
        studio::codegen::dbcContext(dbc, QFileInfo(dbcPath).completeBaseName(), QFileInfo(dbcPath).fileName()), codegenTemplateDir(), &error);
    if (files.isEmpty() || !studio::codegen::writeFiles(files, outDir, &written, &error)) {
      QMessageBox::warning(&window, QStringLiteral("Generate code"), error);
      return;
    }
    showGenerated(QStringLiteral("CAN codec"), outDir, written);
  });
  codegenMenu->addSeparator();
  QAction *useBuiltInTemplates = new QAction(QStringLiteral("Use the built-in templates"), codegenMenu);
  codegenMenu->addAction(QStringLiteral("Copy the templates to edit…"), &window, [&, showGenerated, useBuiltInTemplates]() {
    const QString dir = QFileDialog::getExistingDirectory(&window, QStringLiteral("Folder for your copy of the templates"),
        QSettings().value("codegen/templates_dir", QDir::homePath()).toString());
    if (dir.isEmpty()) return;
    QStringList written;
    QString error;
    if (!studio::codegen::exportTemplates(dir, &written, &error)) {
      QMessageBox::warning(&window, QStringLiteral("Generate code"), error);
      return;
    }
    QSettings().setValue("codegen/templates_dir", dir);   // generation now prefers these files
    useBuiltInTemplates->setEnabled(true);
    showGenerated(QStringLiteral("Templates to edit (Studio now uses this folder)"), dir, written);
  });
  codegenMenu->addAction(useBuiltInTemplates);
  useBuiltInTemplates->setEnabled(!codegenTemplateDir().isEmpty());
  QObject::connect(useBuiltInTemplates, &QAction::triggered, &window, [useBuiltInTemplates]() {
    QSettings().remove("codegen/templates_dir");
    useBuiltInTemplates->setEnabled(false);
  });
  if (previewWindowFileMenu) {
    previewWindowFileMenu->addAction(previewAddEmptySlotAct);
    previewWindowFileMenu->addAction(previewClearLayoutAct);
    previewWindowFileMenu->addSeparator();
    QAction *previewAtPresetAct = previewWindowFileMenu->addAction("Preview at preset resolution (heavy)");
    previewAtPresetAct->setCheckable(true);
    previewAtPresetAct->setChecked(previewAtPresetResolution);
    previewAtPresetAct->setToolTip("Spawn preview cameras at the sensor preset's resolution and frame rate so the "
                                   "bandwidth bar shows the preset's real bandwidth. Applies to previews started afterwards.");
    QObject::connect(previewAtPresetAct, &QAction::toggled, &window, [&](bool on) {
      previewAtPresetResolution = on;
      QSettings().setValue("preview/at_preset_resolution", on);
    });
    QAction *previewBwCapAct = previewWindowFileMenu->addAction("Bandwidth bar link capacity...");
    QObject::connect(previewBwCapAct, &QAction::triggered, &window, [&]() {
      bool ok = false;
      const double v = QInputDialog::getDouble(&window, "Bandwidth bar", "Link capacity (Mbps):",
                                               previewBandwidthBar->capacityMbps(), 10.0, 400000.0, 0, &ok);
      if (!ok) return;
      previewBandwidthBar->setCapacityMbps(v);
      QSettings().setValue("preview/bandwidth_capacity_mbps", v);
      updatePreviewLinkCapacity();
    });
    QAction *previewBwAutoAct = previewWindowFileMenu->addAction("Bandwidth bar link capacity: measure the link");
    previewBwAutoAct->setToolTip("Forget a capacity set by hand: use the interface's speed, or the measured loopback for localhost.");
    QObject::connect(previewBwAutoAct, &QAction::triggered, &window, [&]() {
      QSettings().remove("preview/bandwidth_capacity_mbps");
      updatePreviewLinkCapacity();
    });
  }
  toolsMenu->addSeparator();
  QAction *quitAction = toolsMenu->addAction("Quit");
  quitAction->setShortcut(QKeySequence::Quit);
  quitAction->setMenuRole(QAction::QuitRole);
  QObject::connect(quitAction, &QAction::triggered, &window, [&]() {
    window.close();
    QCoreApplication::quit();
  });

  QMenu *themeMenu = cfgMenu->addMenu("Theme");
  auto *themeGroup = new QActionGroup(&window);
  themeGroup->setExclusive(true);
  for (const ThemeDef &t : kThemeCatalog) {
    QAction *a = themeMenu->addAction(QString::fromUtf8(t.label));
    a->setCheckable(true);
    a->setData(QString::fromLatin1(t.key));
    a->setChecked(t.id == currentTheme);
    themeGroup->addAction(a);
    QObject::connect(a, &QAction::triggered, &window, [&, a]() {
      const QString key = a->data().toString();
      const ThemeDef &def = themeByKey(key);
      currentTheme = def.id;
      applyStudioTheme(app, currentTheme);
      darkMode = lastAppliedIsDark();
      QSettings().setValue(QStringLiteral("view/theme"), QString::fromLatin1(def.key));
    });
  }
  cfgMenu->addSeparator();

  QMenu *toolsTopMenu = window.menuBar()->addMenu("Tools");
  QMenu *rosToolsMenu = toolsTopMenu->addMenu("ROS Tools");
  rosToolsMenu->menuAction()->setVisible(false);
  auto launchRosTool = [&](const QString &cmd, const QString &friendlyName) {
    const QString sourced =
      "{ "
        "if [ -n \"$CARLA_STUDIO_ROS_PATH\" ] && "
              "[ -f \"$CARLA_STUDIO_ROS_PATH/setup.bash\" ]; then "
          "source \"$CARLA_STUDIO_ROS_PATH/setup.bash\" 2>/dev/null && "
            "echo \"[carla-studio] sourced $CARLA_STUDIO_ROS_PATH/setup.bash\"; "
        "elif [ -n \"$ROS_DISTRO\" ] && "
              "[ -f \"/opt/ros/$ROS_DISTRO/setup.bash\" ]; then "
          "source \"/opt/ros/$ROS_DISTRO/setup.bash\" 2>/dev/null && "
            "echo \"[carla-studio] sourced /opt/ros/$ROS_DISTRO/setup.bash\"; "
        "else "
          "for f in /opt/ros/*/setup.bash; do "
            "[ -f \"$f\" ] && source \"$f\" 2>/dev/null && "
              "echo \"[carla-studio] sourced $f\" && break; "
          "done; "
        "fi; "
      "} >>/tmp/carla_studio_ros.log 2>&1; "
      "exec " + cmd + " >>/tmp/carla_studio_ros.log 2>&1";
    if (!QProcess::startDetached("/bin/bash", QStringList() << "-lc" << sourced)) {
      QMessageBox::warning(&window, "Launch failed",
        QString("Couldn't start %1. See /tmp/carla_studio_ros.log").arg(friendlyName));
    }
  };
  QAction *rosRvizAct       = rosToolsMenu->addAction("RViz (3D visualisation)");
  QAction *rosRqtAct        = rosToolsMenu->addAction("rqt (plugin host)");
  QAction *rosRqtGraphAct   = rosToolsMenu->addAction("rqt_graph (node graph)");
  QAction *rosRqtConsoleAct = rosToolsMenu->addAction("rqt_console (log viewer)");
  QAction *rosRqtPlotAct    = rosToolsMenu->addAction("rqt_plot (real-time plot)");
  QAction *rosRqtTopicAct   = rosToolsMenu->addAction("rqt_topic (topic monitor)");
  rosToolsMenu->addSeparator();
  QAction *rosTopicListAct  = rosToolsMenu->addAction("List active topics…");
  QObject::connect(rosRvizAct,       &QAction::triggered, &window,
    [launchRosTool]() { launchRosTool("rviz2 || rviz", "RViz"); });
  QObject::connect(rosRqtAct,        &QAction::triggered, &window,
    [launchRosTool]() { launchRosTool("rqt", "rqt"); });
  QObject::connect(rosRqtGraphAct,   &QAction::triggered, &window,
    [launchRosTool]() { launchRosTool("rqt_graph || rqt --standalone rqt_graph",
                                        "rqt_graph"); });
  QObject::connect(rosRqtConsoleAct, &QAction::triggered, &window,
    [launchRosTool]() { launchRosTool("rqt_console || rqt --standalone rqt_console",
                                        "rqt_console"); });
  QObject::connect(rosRqtPlotAct,    &QAction::triggered, &window,
    [launchRosTool]() { launchRosTool("rqt_plot || rqt --standalone rqt_plot",
                                        "rqt_plot"); });
  QObject::connect(rosRqtTopicAct,   &QAction::triggered, &window,
    [launchRosTool]() { launchRosTool("rqt_topic || rqt --standalone rqt_topic",
                                        "rqt_topic"); });
  QObject::connect(rosTopicListAct,  &QAction::triggered, &window, [&]() {
    QProcess p;
    p.start("/bin/bash", QStringList() << "-lc"
      << "if [ -n \"$CARLA_STUDIO_ROS_PATH\" ] && [ -f \"$CARLA_STUDIO_ROS_PATH/setup.bash\" ]; then "
           "source \"$CARLA_STUDIO_ROS_PATH/setup.bash\" 2>/dev/null; fi; "
         "timeout 3s ros2 topic list 2>&1");
    p.waitForFinished(4000);
    const QString out = QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    QMessageBox box(&window);
    box.setWindowTitle("ROS · active topics");
    box.setIcon(QMessageBox::Information);
    box.setText(out.isEmpty() ? QStringLiteral("(no output - daemon not running?)")
                              : out);
    box.exec();
  });
  g_setRosToolsMenuVisible = [rosToolsMenu, toolsTopMenu](bool v) {
    rosToolsMenu->menuAction()->setVisible(v);
    bool anyVisible = false;
    for (QAction *a : toolsTopMenu->actions()) {
      if (a->isVisible() && !a->isSeparator()) { anyVisible = true; break; }
    }
    toolsTopMenu->menuAction()->setVisible(anyVisible);
  };

  toolsTopMenu->addSeparator();
  QAction *gazeboAct = toolsTopMenu->addAction("Gazebo");
  gazeboAct->setToolTip(
    "Open-source robotics simulator (gazebosim.org). Launches the "
    "<code>gz sim</code> harmonic command, falling back to "
    "<code>gazebo</code> for the legacy series.");
  {
    const bool gzNew = !QStandardPaths::findExecutable("gz").isEmpty();
    const bool gzOld = !QStandardPaths::findExecutable("gazebo").isEmpty();
    gazeboAct->setVisible(gzNew || gzOld);
  }
  QObject::connect(gazeboAct, &QAction::triggered, &window,
    [launchRosTool]() {
      launchRosTool("gz sim || gazebo", "Gazebo");
    });

  QAction *foxgloveAct = toolsTopMenu->addAction("Foxglove Studio");
  foxgloveAct->setToolTip(
    "Foxglove Studio (foxglove.dev) - visualise robotics data, MCAP / "
    "ROS bag playback, live topic plots. Pairs well with the ros-bridge "
    "or the CARLA Native --ros2 publishers.");
  {
    const bool fgKebab = !QStandardPaths::findExecutable("foxglove-studio").isEmpty();
    const bool fgUnder = !QStandardPaths::findExecutable("foxglove_studio").isEmpty();
    const bool fgFlatpak = !QStandardPaths::findExecutable("flatpak").isEmpty();
    foxgloveAct->setVisible(fgKebab || fgUnder || fgFlatpak);
  }
  QObject::connect(foxgloveAct, &QAction::triggered, &window,
    [launchRosTool]() {
      launchRosTool(
        "foxglove-studio || foxglove_studio || "
        "flatpak run dev.foxglove.studio",
        "Foxglove Studio");
    });

  auto makeMenuIcon = [](std::function<void(QPainter &)> draw) -> QIcon {
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(60, 60, 64), 1.2));
    p.setBrush(Qt::NoBrush);
    draw(p);
    return QIcon(pm);
  };

  toolsTopMenu->addSeparator();
  QAction *vehicleImportAct = toolsTopMenu->addAction("Vehicle Import");
  vehicleImportAct->setCheckable(true);
  vehicleImportAct->setChecked(false);
  vehicleImportAct->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawRect(2, 8, 12, 4);
    p.drawLine(4, 8, 5, 5);
    p.drawLine(5, 5, 10, 5);
    p.drawLine(10, 5, 12, 8);
    p.drawEllipse(4, 11, 3, 3);
    p.drawEllipse(10, 11, 3, 3);
  }));
  vehicleImportAct->setToolTip(
    "Import a 3D model (OBJ, glTF, GLB, DAE) as a driveable CARLA vehicle.\n"
    "Toggle to add/remove the Vehicle Import tab.");
  QObject::connect(vehicleImportAct, &QAction::toggled, &window,
    [setVehicleImportTabVisible](bool checked) {
      setVehicleImportTabVisible(checked);
    });

  QAction *toolsInstallSdk = toolsTopMenu->addAction("Install / Update CARLA…");
  toolsInstallSdk->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawEllipse(2, 2, 12, 12);
    for (int i = 0; i < 8; ++i) {
      const double a = i * 3.14159 / 4.0;
      p.drawLine(QPointF(8 + 5 * std::cos(a), 8 + 5 * std::sin(a)),
                 QPointF(8 + 7 * std::cos(a), 8 + 7 * std::sin(a)));
    }
  }));
  QObject::connect(toolsInstallSdk, &QAction::triggered, &window,
    [&]() { openInstallerDialog(InstallerMode::InstallSdk); });

  QAction *toolsBuildSrc = toolsTopMenu->addAction("Build CARLA from Source…");
  toolsBuildSrc->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawLine(3, 13, 7, 5);
    p.drawLine(13, 13, 9, 5);
    p.drawText(QRect(0,0,16,16), Qt::AlignCenter, "/");
  }));
  QObject::connect(toolsBuildSrc, &QAction::triggered, &window, [&]() {
    auto setRoot = [&](const QString &path) {
      if (carla_root_path) carla_root_path->setText(path);
    };
    auto *dlg = new carla_studio::setup_wizard::SetupWizardDialog(setRoot, 1, &window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->show();
    dlg->raise();
  });

  QAction *toolsLoadMaps = toolsTopMenu->addAction("Load Additional Maps…");
  toolsLoadMaps->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawRect(2, 2, 5, 5);
    p.drawRect(9, 2, 5, 5);
    p.drawRect(2, 9, 5, 5);
    p.drawRect(9, 9, 5, 5);
  }));
  QObject::connect(toolsLoadMaps, &QAction::triggered, &window,
    [&]() { openInstallerDialog(InstallerMode::InstallAdditionalMaps); });

  QAction *toolsCommunityMaps = toolsTopMenu->addAction("Community Maps…");
  toolsCommunityMaps->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawEllipse(2, 2, 12, 12);
    p.drawLine(2, 8, 14, 8);
    p.drawLine(8, 2, 8, 14);
    p.drawArc(4, 2, 8, 12, 0, 5760);
  }));
  QObject::connect(toolsCommunityMaps, &QAction::triggered, &window,
    [&]() { openCommunityMapsDialog(); });

  QAction *toolsCleanup = toolsTopMenu->addAction("Cleanup / Uninstall…");
  toolsCleanup->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawLine(3, 4, 13, 4);
    p.drawRect(4, 4, 8, 10);
    p.drawLine(6, 2, 10, 2);
    p.drawLine(6, 2, 6, 4);
    p.drawLine(10, 2, 10, 4);
  }));
  QObject::connect(toolsCleanup, &QAction::triggered, &window,
    [&]() { openCleanupDialog(); });

  QAction *toolsDocker = toolsTopMenu->addAction("Docker Settings…");
  toolsDocker->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawRect(2, 8, 3, 3);
    p.drawRect(6, 8, 3, 3);
    p.drawRect(10, 8, 3, 3);
    p.drawRect(2, 4, 3, 3);
    p.drawRect(6, 4, 3, 3);
    p.drawArc(2, 11, 12, 4, 180 * 16, 180 * 16);
  }));
  QObject::connect(toolsDocker, &QAction::triggered, &window,
    [&]() { openDockerSettingsDialog(); });

  QAction *toolsThirdParty = toolsTopMenu->addAction("Third-Party Tools…");
  toolsThirdParty->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawLine(3, 13, 9, 7);
    p.drawEllipse(8, 2, 6, 6);
    p.drawLine(2, 14, 4, 12);
  }));
  if (openThirdParty) {
    QObject::connect(toolsThirdParty, &QAction::triggered, &window,
      [&]() { if (openThirdParty) openThirdParty->trigger(); });
  }

  {
    bool anyVisible = false;
    for (QAction *a : toolsTopMenu->actions()) {
      if (a->isVisible() && !a->isSeparator()) { anyVisible = true; break; }
    }
    toolsTopMenu->menuAction()->setVisible(anyVisible);
  }

  QMenu *helpMenu = window.menuBar()->addMenu("Help");
  QAction *helpDocs = helpMenu->addAction("CARLA Documentation");
  helpDocs->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawLine(8, 4, 8, 13);
    p.drawLine(2, 4, 8, 4);   p.drawLine(8, 4, 14, 4);
    p.drawLine(2, 13, 8, 13); p.drawLine(8, 13, 14, 13);
    p.drawLine(2, 4, 2, 13);  p.drawLine(14, 4, 14, 13);
    p.drawLine(3, 7, 7, 7);  p.drawLine(9, 7, 13, 7);
    p.drawLine(3, 10, 7, 10); p.drawLine(9, 10, 13, 10);
  }));
  QObject::connect(helpDocs, &QAction::triggered, &window, []() {
    QDesktopServices::openUrl(
      QUrl(QStringLiteral("https://carla.readthedocs.io/en/latest/")));
  });
  toggleHealthCheckAction = helpMenu->addAction(healthCheckIcon, "Health Check");
  toggleHealthCheckAction->setCheckable(true);
  toggleHealthCheckAction->setChecked(false);

  helpMenu->setToolTipsVisible(true);

  struct SysInfo {
    QString distro, kernel, host, user, cpu, gpu, ram;
  };
  auto gatherSystemInfo = []() -> SysInfo {
    auto run_cmd = [](const QString &cmd) -> QString {
      QProcess p;
      p.start("/bin/bash", QStringList() << "-lc" << cmd);
      p.waitForFinished(1500);
      return QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
    };
    auto readKv = [](const QString &path, const QString &key) -> QString {
      QFile f(path);
      if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
      while (!f.atEnd()) {
        const QString line = QString::fromLocal8Bit(f.readLine()).trimmed();
        const qsizetype eq = line.indexOf(QLatin1Char('='));
        if (eq < 0) continue;
        if (line.left(static_cast<int>(eq)) == key) {
          QString v = line.mid(static_cast<int>(eq + 1));
          if (v.startsWith('"') && v.endsWith('"')) v = v.mid(1, v.size() - 2);
          return v;
        }
      }
      return QString();
    };

    SysInfo s;
    s.distro = readKv("/etc/os-release", "PRETTY_NAME");
    if (s.distro.isEmpty()) s.distro = "Unknown distro";
    s.kernel = run_cmd("uname -srm");
    s.host   = QSysInfo::machineHostName();
    s.user   = QString::fromLocal8Bit(qgetenv("USER"));

    const QString cpu_model = carla_studio_proc::cpu_model_string();
    QString clockGhz;
    const double ghz = carla_studio_proc::cpu_clock_ghz();
    if (ghz > 0.0) clockGhz = QString::number(ghz, 'f', 2) + " GHz";
    const int logicalCount = carla_studio_proc::cpu_logical_count();
    QStringList tags;
    if (logicalCount > 0) tags << QString::number(logicalCount) + " cores";
    if (!clockGhz.isEmpty()) tags << clockGhz;
    s.cpu = cpu_model.isEmpty() ? QString() : cpu_model;
    if (!tags.isEmpty()) {
      s.cpu = s.cpu.isEmpty() ? tags.join(", ")
                              : s.cpu + " (" + tags.join(", ") + ")";
    }
    if (s.cpu.isEmpty()) s.cpu = "n/a";

#if defined(Q_OS_MACOS) || defined(__APPLE__)
    s.gpu = run_cmd(
      "system_profiler SPDisplaysDataType 2>/dev/null "
      "| awk -F': *' '/Chipset Model:/ { name=$2 } "
      "                /VRAM \\(Total\\):/ { vram=$2 } "
      "                /Vendor:/ { vendor=$2 } "
      "                END { if (name) printf \"%s\", name; "
      "                      if (vendor) printf \" \\xc2\\xb7 %s\", vendor; "
      "                      if (vram) printf \" \\xc2\\xb7 %s\", vram }'");
#else
    const QString smi = run_cmd(
      "nvidia-smi --query-gpu=name,driver_version,memory.total "
      "--format=csv,noheader,nounits 2>/dev/null | head -1");
    if (!smi.isEmpty()) {
      const QStringList parts = smi.split(',', Qt::SkipEmptyParts);
      if (parts.size() >= 3) {
        const QString name = parts[0].trimmed();
        const QString drv  = parts[1].trimmed();
        bool gok = false;
        const qint64 mib = parts[2].trimmed().toLongLong(&gok);
        s.gpu = name + " · driver " + drv;
        if (gok) s.gpu += " · " + QString::number(static_cast<double>(mib) / 1024.0, 'f', 1) + " GB VRAM";
      } else {
        s.gpu = smi;
      }
    } else {
      s.gpu = run_cmd("lspci 2>/dev/null | grep -E 'VGA|3D' | head -1 "
                     "| sed 's/^[^:]*: //'");
    }
#endif
    if (s.gpu.isEmpty()) s.gpu = "n/a";

    const qint64 mib = carla_studio_proc::system_total_ram_mib();
    s.ram = (mib > 0)
              ? QString::number(static_cast<double>(mib) / 1024.0, 'f', 1) + " GiB"
              : QStringLiteral("n/a");
    return s;
  };

  auto sysInfoToTooltip = [](const SysInfo &s) -> QString {
    return QStringLiteral(
      "Distro:  %1\n"
      "Kernel:  %2\n"
      "Host:    %3\n"
      "User:    %4\n"
      "CPU:     %5\n"
      "GPU:     %6\n"
      "RAM:     %7"
    ).arg(s.distro, s.kernel, s.host, s.user, s.cpu, s.gpu, s.ram);
  };

  QAction *helpSysInfo = helpMenu->addAction("System Info");
  helpSysInfo->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawEllipse(2, 2, 12, 12);
    p.drawLine(8, 6, 8, 12);
    p.drawPoint(8, 4);
  }));
  helpSysInfo->setToolTip(sysInfoToTooltip(gatherSystemInfo()));
  QObject::connect(helpMenu, &QMenu::aboutToShow, &window,
    [helpSysInfo, gatherSystemInfo, sysInfoToTooltip]() {
      helpSysInfo->setToolTip(sysInfoToTooltip(gatherSystemInfo()));
    });
  QObject::connect(helpSysInfo, &QAction::triggered, &window,
    [&window, gatherSystemInfo]() {
      const SysInfo s = gatherSystemInfo();
      QDialog *dlg = new QDialog(&window);
      dlg->setAttribute(Qt::WA_DeleteOnClose);
      dlg->setWindowTitle("CARLA Studio - System Info");
      dlg->resize(560, 320);
      QVBoxLayout *outer = new QVBoxLayout(dlg);
      outer->setContentsMargins(16, 14, 16, 12);
      outer->setSpacing(10);

      QLabel *title = new QLabel("<h2 style='margin:0'>System Info</h2>");
      title->setTextFormat(Qt::RichText);
      outer->addWidget(title);

      auto *frame = new QFrame();
      frame->setFrameShape(QFrame::StyledPanel);
      frame->setStyleSheet("QFrame { background: palette(base); border-radius: 6px; }");
      auto *grid = new QGridLayout(frame);
      grid->setContentsMargins(14, 12, 14, 12);
      grid->setHorizontalSpacing(18);
      grid->setVerticalSpacing(8);
      grid->setColumnStretch(1, 1);

      const QFont monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
      const QList<QPair<QString, QString>> rows = {
        {"Distro",  s.distro}, {"Kernel",  s.kernel},
        {"Host",    s.host},   {"User",    s.user},
        {"CPU",     s.cpu},    {"GPU",     s.gpu},
        {"RAM",     s.ram},
      };
      int r = 0;
      for (const auto &kv : rows) {
        auto *k = new QLabel("<b>" + kv.first + "</b>");
        k->setTextFormat(Qt::RichText);
        k->setStyleSheet("color: palette(text);");
        auto *v = new QLabel(kv.second);
        v->setFont(monoFont);
        v->setTextInteractionFlags(Qt::TextSelectableByMouse);
        v->setWordWrap(true);
        grid->addWidget(k, r, 0, Qt::AlignTop | Qt::AlignLeft);
        grid->addWidget(v, r, 1, Qt::AlignTop | Qt::AlignLeft);
        ++r;
      }
      outer->addWidget(frame, 1);

      auto *btn_row = new QHBoxLayout();
      btn_row->addStretch(1);
      auto *closeBtn = new QPushButton("Close");
      QObject::connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::accept);
      btn_row->addWidget(closeBtn);
      outer->addLayout(btn_row);
      dlg->show();
    });

  helpMenu->addSeparator();
  QAction *helpLicense = helpMenu->addAction("License");
  helpLicense->setIcon(makeMenuIcon([](QPainter &p) {
    p.drawRect(3, 2, 10, 12);
    p.drawLine(5, 5, 11, 5);
    p.drawLine(5, 8, 11, 8);
    p.drawLine(5, 11, 9, 11);
  }));
  QObject::connect(helpLicense, &QAction::triggered, &window, [&]() {
    auto loadResource = [](const char *path) -> QString {
      QFile f(QString::fromLatin1(path));
      if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
      return QString::fromUtf8(f.readAll());
    };
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle("CARLA Studio - License");
    dlg->resize(760, 580);
    QVBoxLayout *lay = new QVBoxLayout(dlg);
    lay->setContentsMargins(10, 10, 10, 10);

    QLabel *legalNotice = new QLabel(QString(
      "<small>Copyright © 2026 Abdul, Hashim · "
      "Distributed under the GNU Affero General Public License v3 or later · "
      "<b>This program comes with ABSOLUTELY NO WARRANTY.</b> · "
      "<a href=\"https://github.com/im-hashim\">Source</a> · "
      "<a href=\"https://www.gnu.org/licenses/agpl-3.0.html\">License full text</a>"
      "</small>"));
    legalNotice->setTextFormat(Qt::RichText);
    legalNotice->setOpenExternalLinks(true);
    legalNotice->setWordWrap(true);
    legalNotice->setStyleSheet("padding: 4px 6px; color: #444;");
    lay->addWidget(legalNotice);

    QTabWidget *licTabs = new QTabWidget();

    QPlainTextEdit *studioLic = new QPlainTextEdit();
    studioLic->setReadOnly(true);
    studioLic->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    const QString licText = loadResource(":/meta/LICENSE");
    studioLic->setPlainText(licText.isEmpty()
                              ? "LICENSE resource not found."
                              : licText);
    licTabs->addTab(studioLic, "CARLA Studio (AGPL-3.0)");

    QTextBrowser *third = new QTextBrowser();
    third->setReadOnly(true);
    third->setOpenExternalLinks(true);
    third->setSearchPaths(QStringList() << ":/meta");
    const QString tpText = loadResource(":/meta/THIRD_PARTY.md");
    if (tpText.isEmpty()) {
      third->setPlainText("THIRD_PARTY.md resource not found.");
    } else {
      third->setMarkdown(tpText);
    }
    QObject::connect(third, &QTextBrowser::sourceChanged, third,
      [third](const QUrl &) {
        Q_UNUSED(third);
      });
    licTabs->addTab(third, "Third-Party Notices");

    QPlainTextEdit *cite = new QPlainTextEdit();
    cite->setReadOnly(true);
    cite->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    const QString cffText = loadResource(":/meta/CITATION.cff");
    cite->setPlainText(cffText.isEmpty()
                         ? "CITATION.cff resource not found."
                         : cffText);
    licTabs->addTab(cite, "Citation");

    lay->addWidget(licTabs, 1);
    QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(bb, &QDialogButtonBox::rejected, dlg, &QDialog::close);
    lay->addWidget(bb);
    dlg->show();
    dlg->raise();
  });

  cfgMenu->addAction(optRenderOffscreen);
  cfgMenu->addAction(optWindowSmall);
  cfgMenu->addAction(optQualityEpic);
  cfgMenu->addAction(optQualityLow);
  cfgMenu->addSeparator();
  cfgMenu->addAction(optPreferNvidia);
  cfgMenu->addAction(optNoSound);
  cfgMenu->addAction(optRos2);
  cfgMenu->addAction(optRosCyclone);
  cfgMenu->addMenu(viewportProfileMenu);
  cfgMenu->addSeparator();
  cfgMenu->addAction(optDriverInApp);
  cfgMenu->addAction(optDriverPython);

  cfgMenu->addSeparator();
  QAction *openInstallerSdk   = cfgMenu->addAction("Install / Update CARLA…");
  openInstallerSdk->setToolTip(
    "Browse CARLA releases on GitHub and install the chosen tarball "
    "to a target directory; sets CARLA_ROOT to the result.");
  QAction *openInstallerMaps  = cfgMenu->addAction("Load Additional Maps…");
  openInstallerMaps->setToolTip(
    "Download the AdditionalMaps_X.Y.Z.tar.gz pack matching your "
    "installed CARLA and extract it over CARLA_ROOT.");
  QAction *openCommunityMaps  = cfgMenu->addAction("Community Maps…");
  openCommunityMaps->setToolTip(
    "Browse community-contributed map packs and pull the ones you want.");
  QAction *openCleanup        = cfgMenu->addAction("Cleanup / Uninstall…");
  openCleanup->setToolTip(
    "Detect installed CARLA bits + caches; preview before deleting. "
    "Two-step (Detect → Confirm).");
  QAction *openDockerSettings = cfgMenu->addAction("Docker Settings…");
  openDockerSettings->setToolTip(
    "Choose carlasim/carla image tag, GPU flags, and bind mounts for "
    "Docker mode launches.");

  QAction *openRosBridge = cfgMenu->addAction("ros-bridge Pseudo-Sensors…");
  openRosBridge->setToolTip(
    "Toggle which ros-bridge pseudo-sensors (odometry, speedometer, map, "
    "object list, markers, traffic lights, actor list) get emitted at "
    "launch. Persists to QSettings(\"ros/pseudo/<id>\").");
  QObject::connect(openRosBridge, &QAction::triggered, &window,
    [&, rosPseudoCategory]() {
      QDialog *dlg = new QDialog(&window);
      dlg->setAttribute(Qt::WA_DeleteOnClose);
      dlg->setModal(false);
      dlg->setWindowTitle("CARLA Studio - ros-bridge Pseudo-Sensors");
      dlg->resize(440, 280);
      QVBoxLayout *l = new QVBoxLayout(dlg);
      l->setContentsMargins(12, 12, 12, 12);
      QLabel *intro = new QLabel(
        "<small>Synthesised by the <a "
        "href=\"https://github.com/carla-simulator/ros-bridge\">ros-bridge</a> "
        "package - not CARLA blueprints. Toggles persist regardless of "
        "whether the bridge is currently running.</small>");
      intro->setTextFormat(Qt::RichText);
      intro->setOpenExternalLinks(true);
      intro->setWordWrap(true);
      l->addWidget(intro);
      rosPseudoCategory->setParent(dlg);
      rosPseudoCategory->setVisible(true);
      l->addWidget(rosPseudoCategory, 1);
      QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Close);
      QObject::connect(bb, &QDialogButtonBox::rejected, dlg, &QDialog::close);
      l->addWidget(bb);
      QObject::connect(dlg, &QDialog::destroyed, rosPseudoCategory, [rosPseudoCategory]() {
        if (rosPseudoCategory) rosPseudoCategory->setVisible(false);
      });
      dlg->show();
      dlg->raise();
    });
  QObject::connect(openDockerSettings, &QAction::triggered, &window,
    [&]() { openDockerSettingsDialog(); });
  QObject::connect(openInstallerSdk, &QAction::triggered, &window,
    [&]() { openInstallerDialog(InstallerMode::InstallSdk); });
  QObject::connect(openInstallerMaps, &QAction::triggered, &window,
    [&]() { openInstallerDialog(InstallerMode::InstallAdditionalMaps); });
  QObject::connect(openCommunityMaps, &QAction::triggered, &window,
    [&]() { openCommunityMapsDialog(); });
  QObject::connect(openCleanup, &QAction::triggered, &window,
    [&]() { openCleanupDialog(); });

  cfgMenu->addSeparator();
  QAction *openHfAuth     = cfgMenu->addAction("Hugging Face Account…");
  QAction *openHfDatasets = cfgMenu->addAction("HF Datasets…");
  QAction *openHfModels   = cfgMenu->addAction("HF Models…");
  cfgMenu->addSeparator();
  openThirdParty          = cfgMenu->addAction("Third-Party Tools…");
  openComputeHpc          = cfgMenu->addAction("Compute (HPC) Settings…");
  QAction *openUvEnvs     = cfgMenu->addAction("Python Environments (uv)…");

  auto openHfAuthDialog = [&]() {
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle("CARLA Studio - Hugging Face Account");
    dlg->resize(540, 360);
    QVBoxLayout *lay = new QVBoxLayout(dlg);
    lay->setContentsMargins(14, 14, 14, 14);

    QLabel *intro = new QLabel(
      "Studio reads HF_TOKEN from one place: this field. The value is "
      "persisted (obfuscated) in CARLA Studio's settings and exported as "
      "<code>HF_TOKEN</code> when launching downstream tools "
      "(<code>huggingface-cli</code>, <code>git-lfs</code>, NVIDIA "
      "containers).");
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::RichText);
    lay->addWidget(intro);

    QHBoxLayout *getRow = new QHBoxLayout();
    QLabel *getLbl = new QLabel(
      "<a href=\"https://huggingface.co/settings/tokens\">Get a token on "
      "huggingface.co/settings/tokens →</a>");
    getLbl->setTextFormat(Qt::RichText);
    getLbl->setOpenExternalLinks(true);
    getRow->addWidget(getLbl);
    getRow->addStretch();
    lay->addLayout(getRow);

    QFormLayout *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);
    QLineEdit *tokenEdit = new QLineEdit();
    tokenEdit->setEchoMode(QLineEdit::Password);
    tokenEdit->setPlaceholderText("hf_… (paste your token)");
    tokenEdit->setText(carla_studio::integrations::hf::load_token());

    QToolButton *eye = new QToolButton();
    eye->setText("👁");
    eye->setCheckable(true);
    eye->setToolTip("Show / hide token");
    QObject::connect(eye, &QToolButton::toggled, tokenEdit, [tokenEdit](bool on) {
      tokenEdit->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });
    QHBoxLayout *tokenRow = new QHBoxLayout();
    tokenRow->setContentsMargins(0, 0, 0, 0);
    tokenRow->addWidget(tokenEdit, 1);
    tokenRow->addWidget(eye);
    QWidget *tokenHost = new QWidget();
    tokenHost->setLayout(tokenRow);
    form->addRow("Token:", tokenHost);
    lay->addLayout(form);

    QLabel *statusLbl = new QLabel();
    statusLbl->setTextFormat(Qt::RichText);
    statusLbl->setWordWrap(true);
    if (carla_studio::integrations::hf::has_token()) {
      statusLbl->setText("<i>Token is saved. Click <b>Verify</b> to confirm "
                         "it still works.</i>");
    } else {
      statusLbl->setText("<i>No token set yet.</i>");
    }
    lay->addWidget(statusLbl);
    lay->addStretch();

    QHBoxLayout *btn_row = new QHBoxLayout();
    QPushButton *verifyBtn = new QPushButton("Verify");
    QPushButton *saveBtn   = new QPushButton("Save");
    QPushButton *clearBtn  = new QPushButton("Sign out");
    QPushButton *closeBtn  = new QPushButton("Close");
    btn_row->addWidget(verifyBtn);
    btn_row->addWidget(saveBtn);
    btn_row->addWidget(clearBtn);
    btn_row->addStretch();
    btn_row->addWidget(closeBtn);
    lay->addLayout(btn_row);

    QObject::connect(verifyBtn, &QPushButton::clicked, dlg,
      [tokenEdit, statusLbl, verifyBtn, dlg]() {
        const QString token = tokenEdit->text().trimmed();
        if (token.isEmpty()) {
          statusLbl->setText("<span style='color:#b71c1c'>"
                             "Enter a token first.</span>");
          return;
        }
        verifyBtn->setEnabled(false);
        statusLbl->setText("<i>Contacting huggingface.co/api/whoami-v2…</i>");
        carla_studio::integrations::hf::verify_async(dlg, token,
          [statusLbl, verifyBtn](carla_studio::integrations::hf::AccountInfo info) {
            verifyBtn->setEnabled(true);
            if (info.ok) {
              QString orgList = info.orgs.isEmpty()
                  ? QStringLiteral("-")
                  : info.orgs.join(", ");
              statusLbl->setText(QString(
                "<span style='color:#1b5e20'>"
                "✅ Authenticated as <b>%1</b>%2"
                "</span><br>"
                "<small>Plan: %3 · Orgs: %4</small>")
                  .arg(info.user.toHtmlEscaped())
                  .arg(info.fullname.isEmpty()
                       ? QString()
                       : QStringLiteral(" (%1)").arg(info.fullname.toHtmlEscaped()))
                  .arg(info.plan.isEmpty() ? "-" : info.plan.toHtmlEscaped())
                  .arg(orgList.toHtmlEscaped()));
            } else if (info.http_status == 401) {
              statusLbl->setText(
                "<span style='color:#b71c1c'>"
                "✗ HTTP 401 - token rejected. Check that you copied the full "
                "token and that it has Read access.</span>");
            } else if (info.http_status == 0) {
              statusLbl->setText(QString(
                "<span style='color:#b71c1c'>✗ Network error. %1</span>")
                  .arg(info.raw_error.toHtmlEscaped()));
            } else {
              statusLbl->setText(QString(
                "<span style='color:#b71c1c'>✗ HTTP %1 - %2</span>")
                  .arg(info.http_status)
                  .arg(info.raw_error.left(240).toHtmlEscaped()));
            }
          });
      });

    QObject::connect(saveBtn, &QPushButton::clicked, dlg,
      [tokenEdit, statusLbl]() {
        const QString token = tokenEdit->text().trimmed();
        carla_studio::integrations::hf::save_token(token);
        if (token.isEmpty()) {
          statusLbl->setText("<i>Token cleared.</i>");
        } else {
          statusLbl->setText("<i>Saved. Studio will now export "
                             "<code>HF_TOKEN</code> to downstream tools.</i>");
        }
      });

    QObject::connect(clearBtn, &QPushButton::clicked, dlg,
      [tokenEdit, statusLbl]() {
        carla_studio::integrations::hf::clear_token();
        tokenEdit->clear();
        statusLbl->setText("<i>Signed out. Token removed from Studio.</i>");
      });

    QObject::connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::close);

    dlg->show();
    dlg->raise();
  };

  auto openStubDialog = [&](const QString &title, const QString &intent) {
    QDialog *dlg = new QDialog(&window);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setModal(false);
    dlg->setWindowTitle(QString("CARLA Studio - %1").arg(title));
    dlg->resize(440, 220);
    QVBoxLayout *l = new QVBoxLayout(dlg);
    l->setContentsMargins(14, 14, 14, 14);
    QLabel *t = new QLabel(QString("<h3>%1</h3>").arg(title));
    t->setTextFormat(Qt::RichText);
    l->addWidget(t);
    QLabel *body = new QLabel(intent);
    body->setWordWrap(true);
    body->setTextFormat(Qt::RichText);
    l->addWidget(body);
    l->addStretch();
    QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(bb, &QDialogButtonBox::rejected, dlg, &QDialog::close);
    l->addWidget(bb);
    dlg->show();
    dlg->raise();
  };

  QObject::connect(openHfAuth,     &QAction::triggered, &window, openHfAuthDialog);
  QObject::connect(openHfDatasets, &QAction::triggered, &window, [openStubDialog]() {
    openStubDialog("HF Datasets",
      "Browse and download Hugging Face datasets curated for the NVIDIA AV "
      "stack (Physical AI Autonomous Vehicles, NCore variant, NuRec variant) "
      "plus any free-form <code>org/dataset</code> slug. Includes a volume "
      "picker so large pulls land on the right SSD/HDD/NW share.");
  });
  QObject::connect(openHfModels,   &QAction::triggered, &window, [openStubDialog]() {
    openStubDialog("HF Models",
      "Curated NVIDIA model tiles (Alpamayo R1 10B, Lyra 2.0, Asset-Harvester) "
      "with revision pickers, hourly update checks, and gated-repo handling. "
      "Greyed out where local VRAM is insufficient - switch Compute → Cloud "
      "(Brev) to unlock.");
  });
  QObject::connect(openThirdParty, &QAction::triggered, &window,
    [&, refreshIntegrationsVisibility]() {
      QDialog *dlg = new QDialog(&window);
      dlg->setAttribute(Qt::WA_DeleteOnClose);
      dlg->setModal(false);
      dlg->setWindowTitle("CARLA Studio - Third-Party Tools");
      dlg->resize(540, 420);
      QVBoxLayout *l = new QVBoxLayout(dlg);
      l->setContentsMargins(12, 12, 12, 12);
      QLabel *intro = new QLabel(
        "Install / uninstall third-party integrations. Toggling here "
        "shows the matching row on the Home tab → <i>Integrations</i>.");
      intro->setWordWrap(true);
      intro->setTextFormat(Qt::RichText);
      l->addWidget(intro);

      auto addToolRow = [&](const QString &key, const QString &label,
                             const QString &blurb, const QString &repoUrl) {
        QGroupBox *card = new QGroupBox(label);
        QHBoxLayout *cardLay = new QHBoxLayout(card);
        QLabel *desc = new QLabel(QString(
          "<small>%1<br><a href=\"%2\">%2</a></small>").arg(blurb, repoUrl));
        desc->setWordWrap(true);
        desc->setTextFormat(Qt::RichText);
        desc->setOpenExternalLinks(true);
        cardLay->addWidget(desc, 1);
        QPushButton *toggleBtn = new QPushButton();
        toggleBtn->setFixedWidth(96);
        auto applyState = [toggleBtn, key]() {
          const bool on = QSettings().value(
            QString("addon/%1_installed").arg(key), false).toBool();
          toggleBtn->setText(on ? "Uninstall" : "Install");
        };
        applyState();
        QObject::connect(toggleBtn, &QPushButton::clicked, dlg,
          [key, applyState, refreshIntegrationsVisibility]() {
            const QString flag = QString("addon/%1_installed").arg(key);
            QSettings s;
            s.setValue(flag, !s.value(flag, false).toBool());
            applyState();
            refreshIntegrationsVisibility();
          });
        cardLay->addWidget(toggleBtn);
        l->addWidget(card);
      };
      addToolRow("terasim", "TeraSim",
        "Co-simulation traffic + scenario library. Bridges SUMO + CARLA.",
        "https://github.com/michigan-traffic-lab/TeraSim-Mcity-2.0");
      addToolRow("autoware", "Autoware",
        "End-to-end open-source autonomous driving stack.",
        "https://github.com/michigan-traffic-lab/autoware");
      addToolRow("alpasim", "AlpaSim",
        "NVIDIA's open-source AV simulation framework (Alpamayo stack).",
        "https://github.com/NVlabs/alpasim");
      addToolRow("nurec", "NuRec runtime image",
        "NVIDIA Neural Reconstruction renderer container (NGC).",
        "https://docs.nvidia.com/nurec/basics/hardware.html");
      addToolRow("ncore", "NCore",
        "Canonical multi-sensor data format for AV + robotics.",
        "https://github.com/NVIDIA/ncore");
      addToolRow("lyra2", "Lyra 2.0",
        "Generative 3D world models - explorable scenes from prompts.",
        "https://github.com/nv-tlabs/lyra");
      addToolRow("asset_harvester", "Asset-Harvester",
        "Lift sim-ready 3D assets out of real driving logs.",
        "https://github.com/NVIDIA/asset-harvester");

      l->addStretch();
      QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Close);
      QObject::connect(bb, &QDialogButtonBox::rejected, dlg, &QDialog::close);
      l->addWidget(bb);
      dlg->show();
      dlg->raise();
    });
  QObject::connect(openComputeHpc, &QAction::triggered, &window, [openStubDialog]() {
    openStubDialog("Compute (HPC) Settings",
      "Choose where workloads run: Local / Remote LAN host / Cloud (Brev). "
      "Detected local resources surfaced inline; tools that don't fit the "
      "local box show their deficit and route the user to a viable backend.");
  });
  QObject::connect(openUvEnvs,     &QAction::triggered, &window, [openStubDialog]() {
    openStubDialog("Python Environments (uv)",
      "Per-repo isolated Python envs from each tool's <code>uv.lock</code>. "
      "Default is to match your local Python when the lock allows it; "
      "otherwise Studio creates a dedicated env under "
      "<code>~/.cache/carla_studio/uv-envs/&lt;tool&gt;</code>. Includes "
      "a Purge action to reclaim disk.");
  });

  cfgMenu->addSeparator();
  QAction *openSettingsDialog = cfgMenu->addAction("Remote / SSH Settings…");
  QDialog *settingsDialog = new QDialog(&window);
  settingsDialog->setWindowTitle("CARLA Studio - Remote / SSH Settings");
  settingsDialog->setModal(false);
  settingsDialog->resize(420, 540);
  {
    QVBoxLayout *dlgLayout = new QVBoxLayout(settingsDialog);
    dlgLayout->setContentsMargins(8, 8, 8, 8);
    dlgLayout->addWidget(w5, 1);
    QDialogButtonBox *bb = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(bb, &QDialogButtonBox::rejected, settingsDialog, &QDialog::hide);
    dlgLayout->addWidget(bb);
  }
  QObject::connect(openSettingsDialog, &QAction::triggered, &window, [settingsDialog]() {
    settingsDialog->show();
    settingsDialog->raise();
    settingsDialog->activateWindow();
  });

  QObject::connect(optDriverInApp, &QAction::toggled, &window, [&](bool checked) {
    if (checked && optDriverPython->isChecked()) {
      optDriverPython->setChecked(false);
    }
  });
  QObject::connect(optDriverPython, &QAction::toggled, &window, [&](bool checked) {
    if (checked && optDriverInApp->isChecked()) {
      optDriverInApp->setChecked(false);
    }
  });

  Q_UNUSED(healthCheckTabIndex);
  Q_UNUSED(scenarioBuilderTabIndex);
  Q_UNUSED(loggingTabIndex);
  Q_UNUSED(homeTabIndex);

  bool healthCheckTabVisible = false;
  bool scenarioBuilderTabVisible = false;
  bool scenarioReconstructionTabVisible = false;
  bool leaderboardTabVisible = false;
  bool testingTabVisible = false;
  bool loggingTabVisible = false;

  const QIcon scenarioReconstructionIcon = makeTabIcon([](QPainter &p) {
    p.setRenderHint(QPainter::Antialiasing);
    QPen wirePen(QColor(80, 80, 80), 1.2);
    p.setPen(wirePen);
    QRectF front(3.5, 6.5, 8.0, 8.0);
    QPointF d(2.5, -2.5);
    p.drawRect(front);
    QRectF back = front.translated(d);
    p.drawRect(back);
    p.drawLine(front.topLeft(),     back.topLeft());
    p.drawLine(front.topRight(),    back.topRight());
    p.drawLine(front.bottomRight(), back.bottomRight());
    QPen arrPen(QColor(225, 110, 30), 1.3);
    p.setPen(arrPen);
    QRectF arc(0.5, 0.5, 5.0, 5.0);
    p.drawArc(arc, 30 * 16, 270 * 16);
    p.drawLine(QPointF(4.6, 0.6), QPointF(5.4, 1.6));
    p.drawLine(QPointF(4.6, 0.6), QPointF(3.5, 1.0));
  });

  auto rebuildTabs = [&]() {
    QWidget *currentWidget = tabs->currentWidget();
    tabs->clear();

    const int hi = tabs->addTab(homeHost, QStringLiteral("⌂"));
    tabs->setTabToolTip(hi, "Home");
    if (healthCheckTabVisible) {
      const int hci = tabs->addTab(healthCheckPage, healthCheckIcon, QString());
      tabs->setTabToolTip(hci, "Health Check");
    }
    if (scenarioBuilderTabVisible) {
      const int sbi = tabs->addTab(w3, scenarioBuilderIcon, QString());
      tabs->setTabToolTip(sbi, "Scenario Builder");
    }
    if (scenarioReconstructionTabVisible) {
      const int sri = tabs->addTab(w6, scenarioReconstructionIcon, QString());
      tabs->setTabToolTip(sri, "Scenario Re-Construction");
    }
    if (leaderboardTabVisible) {
      const int lbi = tabs->addTab(w7, QStringLiteral("🏆"));
      tabs->setTabToolTip(lbi, "Leaderboard (roadmap)");
    }

    int restoreIndex = tabs->indexOf(currentWidget);
    if (restoreIndex < 0) {
      restoreIndex = 0;
    }
    tabs->setCurrentIndex(restoreIndex);
  };

  rebuildTabs();

  QObject::connect(toggleHealthCheckAction, &QAction::toggled, &window, [&](bool checked) {
    healthCheckTabVisible = checked;
    rebuildTabs();
  });
  QObject::connect(toggleScenarioBuilderAction, &QAction::toggled, &window, [&](bool checked) {
    scenarioBuilderTabVisible = checked;
    rebuildTabs();
  });
  QObject::connect(toggleScenarioReconstructionAction, &QAction::toggled, &window, [&](bool checked) {
    scenarioReconstructionTabVisible = checked;
    rebuildTabs();
  });
  QObject::connect(toggleLeaderboardAction, &QAction::toggled, &window, [&](bool checked) {
    leaderboardTabVisible = checked;
    rebuildTabs();
  });
  QObject::connect(toggleTestingAction, &QAction::toggled, &window, [&](bool checked) {
    testingTabVisible = checked;
    rebuildTabs();
  });
  QObject::connect(toggleLoggingAction, &QAction::toggled, &window, [&](bool checked) {
    loggingTabVisible = checked;
    rebuildTabs();
  });

  switchToScenarioBuilderTab = [&]() {
    if (!toggleScenarioBuilderAction->isChecked()) {
      toggleScenarioBuilderAction->setChecked(true);
    }
    const int idx = tabs->indexOf(w3);
    if (idx >= 0) tabs->setCurrentIndex(idx);
  };

  auto persistBuiltinSshData = [&]() {
    appSettings.setValue("remote/hosts", configuredRemoteHosts);
    appSettings.setValue("ssh/keys", managedSshKeys);
    appSettings.sync();
  };

  auto refreshBuiltinLists = [&]() {
    remoteHostsList->clear();
    if (configuredRemoteHosts.isEmpty()) {
      remoteHostsList->addItem("No remote hosts configured.");
    } else {
      for (const QString &host : configuredRemoteHosts) {
        remoteHostsList->addItem(host);
      }
    }

    sshKeysList->clear();
    if (managedSshKeys.isEmpty()) {
      sshKeysList->addItem("No SSH keys added.");
    } else {
      for (const QString &keyPath : managedSshKeys) {
        sshKeysList->addItem(keyPath);
      }
    }

    refreshRuntimeOptions();
  };

  QObject::connect(reloadSavedBtn, &QPushButton::clicked, &window, [&]() {
    configuredRemoteHosts = appSettings.value("remote/hosts").toStringList();
    managedSshKeys = appSettings.value("ssh/keys").toStringList();
    refreshBuiltinLists();
  });
  QObject::connect(addHostBtn, &QPushButton::clicked, &window, [&]() {
    const QString host = remoteHostInput->text().trimmed();
    if (host.isEmpty()) {
      return;
    }
    if (!configuredRemoteHosts.contains(host)) {
      configuredRemoteHosts.append(host);
      configuredRemoteHosts.sort(Qt::CaseInsensitive);
      persistBuiltinSshData();
      refreshBuiltinLists();
    }
    remoteHostInput->clear();
  });
  QObject::connect(removeHostBtn, &QPushButton::clicked, &window, [&]() {
    QListWidgetItem *item = remoteHostsList->currentItem();
    if (!item) {
      return;
    }
    const QString host = item->text().trimmed();
    if (configuredRemoteHosts.contains(host)) {
      configuredRemoteHosts.removeAll(host);
      persistBuiltinSshData();
      refreshBuiltinLists();
    }
  });

  // Populate credential fields when user selects a host in the list.
  QObject::connect(remoteHostsList, &QListWidget::currentItemChanged, &window,
    [&, credGroup, credUserEdit, credPassEdit](QListWidgetItem *cur, QListWidgetItem *) {
      if (!cur) { credGroup->setEnabled(false); return; }
      const QString host = cur->text().trimmed();
      credGroup->setEnabled(!host.isEmpty() && host != "No remote hosts configured.");
      credGroup->setTitle(QString("Credentials for: %1").arg(host));
      credUserEdit->setText(QSettings().value(QString("remote/cred/%1/user").arg(host)).toString());
      credPassEdit->setText(QSettings().value(QString("remote/cred/%1/pass").arg(host)).toString());
    });

  QObject::connect(saveCredBtn, &QPushButton::clicked, &window, [&, credUserEdit, credPassEdit]() {
    QListWidgetItem *item = remoteHostsList->currentItem();
    if (!item) return;
    const QString host = item->text().trimmed();
    if (host.isEmpty() || host == "No remote hosts configured.") return;
    QSettings().setValue(QString("remote/cred/%1/user").arg(host), credUserEdit->text().trimmed());
    QSettings().setValue(QString("remote/cred/%1/pass").arg(host), credPassEdit->text());
    QSettings().sync();
    // Apply immediately to the live session if this is the active host.
    if (targetHost->text().trimmed() == host) {
      if (guiOverrides.remoteUser.isEmpty())
        remoteRuntimeUser = credUserEdit->text().trimmed();
      if (guiOverrides.remotePass.isEmpty())
        remoteRuntimePass = credPassEdit->text();
    }
  });

  QObject::connect(clearCredBtn, &QPushButton::clicked, &window, [&, credUserEdit, credPassEdit]() {
    QListWidgetItem *item = remoteHostsList->currentItem();
    if (!item) return;
    const QString host = item->text().trimmed();
    if (host.isEmpty() || host == "No remote hosts configured.") return;
    QSettings().remove(QString("remote/cred/%1/user").arg(host));
    QSettings().remove(QString("remote/cred/%1/pass").arg(host));
    QSettings().sync();
    credUserEdit->clear();
    credPassEdit->clear();
  });
  QObject::connect(addKeyBtn, &QPushButton::clicked, &window, [&]() {
    const QString keyPath = sshKeyPath->text().trimmed();
    if (keyPath.isEmpty()) {
      return;
    }
    if (!managedSshKeys.contains(keyPath)) {
      if (!QFileInfo(keyPath).isFile()) {
        QMessageBox::warning(&window, "Key file not found",
          QString("The file does not exist:\n  %1\n\nThe path has been saved anyway.").arg(keyPath));
      }
      managedSshKeys.append(keyPath);
      persistBuiltinSshData();
      refreshBuiltinLists();
    }
    sshKeyPath->clear();
  });
  QObject::connect(removeKeyBtn, &QPushButton::clicked, &window, [&]() {
    QListWidgetItem *item = sshKeysList->currentItem();
    if (!item) {
      return;
    }
    const QString keyPath = item->text().trimmed();
    if (managedSshKeys.contains(keyPath)) {
      managedSshKeys.removeAll(keyPath);
      persistBuiltinSshData();
      refreshBuiltinLists();
    }
  });

  refreshBuiltinLists();

  // Restore last session settings (runtime, host, root) before applying
  // CLI overrides so CLI args always win over saved state.
  {
    const QString savedRuntime = QSettings().value("carla/last_runtime").toString().trimmed();
    if (!savedRuntime.isEmpty() && savedRuntime != "remotehost - Please configure in settings") {
      int idx = runtimeTarget->findText(savedRuntime);
      if (idx < 0 && savedRuntime.endsWith(" (remote)")) {
        runtimeTarget->addItem(savedRuntime);
        idx = runtimeTarget->findText(savedRuntime);
      }
      if (idx >= 0) runtimeTarget->setCurrentIndex(idx);
    }
    const QString savedHost = QSettings().value("carla/last_host").toString().trimmed();
    if (!savedHost.isEmpty()) targetHost->setText(savedHost);
    const QString savedRoot = QSettings().value("carla/last_root").toString().trimmed();
    if (!savedRoot.isEmpty() && carla_root_path->text().trimmed().isEmpty())
      carla_root_path->setText(savedRoot);
  }

  if (!guiOverrides.carlaRoot.isEmpty()) {
    carla_root_path->setText(guiOverrides.carlaRoot);
    QSettings().setValue("carla/last_root", guiOverrides.carlaRoot);
  }
  if (guiOverrides.port > 0) {
    portSpin->setValue(guiOverrides.port);
  }
  if (!guiOverrides.runtime.isEmpty()) {
    if (guiOverrides.runtime == "local" || guiOverrides.runtime == "localhost") {
      runtimeTarget->setCurrentText("localhost");
    } else if (guiOverrides.runtime == "container" || guiOverrides.runtime == "docker") {
      int idx = runtimeTarget->findText("container");
      if (idx < 0) idx = runtimeTarget->findText("container (Docker not configured)");
      if (idx >= 0) runtimeTarget->setCurrentIndex(idx);
    } else if (guiOverrides.runtime == "remote") {
      const QString remoteHost = guiOverrides.host.trimmed();
      if (!remoteHost.isEmpty()) {
        const QString remoteLabel = QString("%1 (remote)").arg(remoteHost);
        int idx = runtimeTarget->findText(remoteLabel);
        if (idx < 0) {
          runtimeTarget->addItem(remoteLabel);
          idx = runtimeTarget->findText(remoteLabel);
        }
        if (idx >= 0) runtimeTarget->setCurrentIndex(idx);
        QSettings().setValue("carla/last_runtime", remoteLabel);
        QSettings().setValue("carla/last_host", remoteHost);
      }
    }
  }
  if (!guiOverrides.host.isEmpty()) {
    targetHost->setText(guiOverrides.host);
  }
  if (!guiOverrides.map.trimmed().isEmpty()) {
    const QString requestedMap = guiOverrides.map.trimmed();
    if (scenarioSelect->findText(requestedMap) < 0) {
      scenarioSelect->insertItem(0, requestedMap);
    }
    scenarioSelect->setCurrentText(requestedMap);
  }
  if (guiOverrides.launchMcityMkz) {
    const QString kMcityMap = QStringLiteral("McityMap_Main");
    const QString kMkzBlueprint = QStringLiteral("vehicle.lincoln.mkz_2017");

    if (scenarioSelect->findText(kMcityMap) < 0) {
      scenarioSelect->insertItem(0, kMcityMap);
    }
    scenarioSelect->setCurrentText(kMcityMap);

    bool selected = false;
    for (int i = 0; i < egoVehicleCombo->count(); ++i) {
      if (egoVehicleCombo->itemData(i).toString() == kMkzBlueprint) {
        egoVehicleCombo->setCurrentIndex(i);
        selected = true;
        break;
      }
    }
    if (!selected) {
      egoVehicleCombo->insertItem(0, QStringLiteral("Lincoln MKZ 2017"), kMkzBlueprint);
      egoVehicleCombo->setCurrentIndex(0);
    }
    QSettings().setValue(QStringLiteral("vehicle/blueprint"), kMkzBlueprint);
  }
  updateEndpoint();
  validateCarlaRoot();

  // Lock the main panel to its natural minimum so dock attachment never squishes it.
  tabs->setMinimumWidth(265);
  window.setCentralWidget(tabs);
  window.setDockOptions(QMainWindow::AllowTabbedDocks |
                        QMainWindow::AllowNestedDocks |
                        QMainWindow::AnimatedDocks);

  using PluginFactory = QDockWidget *(*)(QWidget *);

  const QDir exeDir(QCoreApplication::applicationDirPath());
  pluginSearchDirs << exeDir.filePath("plugins")
                   << exeDir.filePath("../lib/carla-studio/plugins");

  const QByteArray envPath = qgetenv("CARLA_STUDIO_PLUGIN_PATH");
  if (!envPath.isEmpty()) {
#if defined(Q_OS_WIN)
    const QChar sep = QLatin1Char(';');
#else
    const QChar sep = QLatin1Char(':');
#endif
    for (const QString &p : QString::fromLocal8Bit(envPath).split(sep, Qt::SkipEmptyParts)) {
      pluginSearchDirs << p;
    }
  }

  QMenu *pluginsMenu = cfgMenu->addMenu("Plugins");
  QAction *rescanAction = pluginsMenu->addAction("Rescan plugin directories");
  pluginsMenu->addSeparator();

  auto loadPluginsFrom = [&](const QString &dirPath) {
    QDir dir(dirPath);
    if (!dir.exists()) {
      return;
    }
    const QStringList filters = {"qt-*.so", "qt-*.dylib", "qt-*.dll"};
    for (const QFileInfo &entry : dir.entryInfoList(filters, QDir::Files)) {
      QLibrary lib(entry.absoluteFilePath());
      if (!lib.load()) {
        qWarning("carla-studio: skipping plugin %s (%s)",
                 qPrintable(entry.absoluteFilePath()),
                 qPrintable(lib.errorString()));
        continue;
      }
      auto factory = reinterpret_cast<PluginFactory>(
        lib.resolve("carla_studio_plugin_create"));
      if (!factory) {
        lib.unload();
        continue;
      }
      QDockWidget *dock = factory(&window);
      if (!dock) {
        continue;
      }
      dock->setParent(&window);
      window.addDockWidget(Qt::RightDockWidgetArea, dock);
      QAction *toggle = pluginsMenu->addAction(dock->windowTitle().isEmpty()
                                                 ? entry.baseName()
                                                 : dock->windowTitle());
      toggle->setCheckable(true);
      toggle->setChecked(true);
      QObject::connect(toggle, &QAction::toggled, dock, &QDockWidget::setVisible);
      QObject::connect(dock, &QDockWidget::visibilityChanged, toggle, &QAction::setChecked);
      pluginsLoadedCount += 1;
    }
  };

  auto scanAll = [&]() {
    pluginsLoadedCount = 0;
    for (const QString &d : pluginSearchDirs) {
      loadPluginsFrom(d);
    }
  };
  scanAll();

  QObject::connect(rescanAction, &QAction::triggered, &window, [&]() {
    scanAll();
  });

  setSimReachable(launchRequestedOrRunning);

  // Let Qt compute the natural window width from the main panel's content.
  window.adjustSize();
  window.show();

  {
    const QStringList args = QApplication::arguments();
    const QSettings startupSettings;
    const bool sensorPreviewArgProvided = (args.indexOf("--sensor-preview") >= 0);
    const bool previewLive  = args.contains("--preview-live");
    const bool autoLaunchMcityMkz = args.contains("--launch-mcity-mkz")
      || args.contains("--mcity-mkz");
    const bool autoFisheye4OnStart = args.contains("--auto-fisheye-4")
      || startupSettings.value("preview/auto_fisheye4_on_start", false).toBool();
    const bool legacyAutoFisheye4 = autoFisheye4OnStart && !sensorPreviewArgProvided;
    const bool autoFullPreview   = args.contains("--auto-full-preview");

    auto parsePreviewModeArg = [&](QString *warnOut) -> QString {
      const qsizetype idx = args.indexOf("--preview");
      if (idx < 0) return {};
      if (idx + 1 >= args.size()) {
        if (warnOut) *warnOut = QStringLiteral("--preview requires one of: driver, chase, cockpit, bev");
        return {};
      }
      const QString mode = args.at(static_cast<int>(idx + 1)).trimmed().toLower();
      if (mode == "driver" || mode == "fpv") return QStringLiteral("driver");
      if (mode == "chase" || mode == "tpv") return QStringLiteral("chase");
      if (mode == "cockpit" || mode == "cpv") return QStringLiteral("cockpit");
      if (mode == "bev" || mode == "bird-eye" || mode == "bird_eye" || mode == "birdeye")
        return QStringLiteral("bev");
      if (warnOut) *warnOut = QString("Unsupported --preview value '%1' (use driver|chase|cockpit|bev)").arg(mode);
      return {};
    };

    auto parseSensorPreviewSpec = [&](QString *warnOut) -> QStringList {
      const qsizetype idx = args.indexOf("--sensor-preview");
      if (idx >= 0) {
        if (idx + 1 >= args.size()) {
          if (warnOut) *warnOut = QStringLiteral("--sensor-preview requires value like fisheye-x4 or rgb-x4");
          return {};
        }

        const QString spec = args.at(static_cast<int>(idx + 1)).trimmed().toLower();
        const QRegularExpression re("^([a-z0-9_-]+)-x([0-9]+)$");
        const auto m = re.match(spec);
        if (!m.hasMatch()) {
          if (warnOut) *warnOut = QString("Unsupported --sensor-preview '%1' (expected <type>-x<count>)").arg(spec);
          return {};
        }

        const QString type = m.captured(1);
        bool okCount = false;
        const int count = m.captured(2).toInt(&okCount);
        if (!okCount || count <= 0) {
          if (warnOut) *warnOut = QString("Invalid --sensor-preview count in '%1'").arg(spec);
          return {};
        }

        const QMap<QString, QStringList> supported = {
          {QStringLiteral("fisheye"), {QStringLiteral("Fisheye Front"), QStringLiteral("Fisheye Rear"), QStringLiteral("Fisheye Left"), QStringLiteral("Fisheye Right")}},
          {QStringLiteral("rgb"),     {QStringLiteral("Camera Front"),  QStringLiteral("Camera Rear"),  QStringLiteral("Camera Left"),  QStringLiteral("Camera Right")}},
          {QStringLiteral("cabin"),   {QStringLiteral("Camera Cabin")}},
          {QStringLiteral("radar"),   {QStringLiteral("Radar Front"),   QStringLiteral("Radar Rear"),   QStringLiteral("Radar Left"),   QStringLiteral("Radar Right")}},
          {QStringLiteral("sonar"),   {QStringLiteral("Sonar Front"),   QStringLiteral("Sonar Rear"),   QStringLiteral("Sonar Left"),   QStringLiteral("Sonar Right")}}
        };

        if (!supported.contains(type)) {
          if (warnOut) {
            *warnOut = QString("Sensor preview '%1' is not configured for CLI automation. Use GUI Sensor menu.").arg(type);
          }
          return {};
        }

        const QStringList dirs = supported.value(type);
        if (count > dirs.size()) {
          if (warnOut) {
            *warnOut = QString("Requested %1-x%2 but only x%3 is configured for CLI automation.")
                         .arg(type).arg(count).arg(dirs.size());
          }
          return {};
        }

        QStringList out;
        for (int i = 0; i < count; ++i) out << dirs[i];
        return out;
      }

      // Legacy compatibility: --auto-fisheye-4 means fisheye-x4.
      if (legacyAutoFisheye4) {
        return {
          QStringLiteral("Fisheye Front"),
          QStringLiteral("Fisheye Rear"),
          QStringLiteral("Fisheye Left"),
          QStringLiteral("Fisheye Right")
        };
      }

      return {};
    };

    QString cliWarn;
    const QString requestedPreviewMode = parsePreviewModeArg(&cliWarn);
    const QStringList requestedSensorTiles = parseSensorPreviewSpec(&cliWarn);

    // --preview-at-preset            spawn preview cameras at the preset's resolution / fps
    // --preview-preset <preset-id>   apply a sensor preset (see `carla-studio camera-test --list`)
    //                                to every tile named by --sensor-preview
    // --preview-report <seconds>     print each tile's live Mbps, then exit
    if (args.contains("--preview-at-preset")) previewAtPresetResolution = true;
    if (const qsizetype pi = args.indexOf("--preview-preset");
        pi >= 0 && pi + 1 < args.size() && !requestedSensorTiles.isEmpty()) {
      const QString presetId = args.at(static_cast<int>(pi + 1)).trimmed();
      QFile cf(QStringLiteral(":/sensors/camera_presets.json"));
      bool found = false;
      if (cf.open(QIODevice::ReadOnly)) {
        const auto presets = studio::sensors::parseCatalog(cf.readAll());
        for (const auto &pr : presets) {
          if (pr.id != presetId) continue;
          const auto a = studio::sensors::toCarlaAttrs(pr, 0, 0);
          for (const QString &tile : requestedSensorTiles) {
            CameraOptics o = cameraOpticsByName.value(tile);
            o.imgW = a.imageSizeX;
            o.imgH = a.imageSizeY;
            o.fov = a.fov;
            o.sensorTick = a.sensorTick;
            o.sensorPresetId = pr.id;
            cameraOpticsByName[tile] = o;
          }
          fprintf(stderr, "[cli] preview preset %s -> %dx%d, tick %.4f s%s\n", qPrintable(pr.id),
                  a.imageSizeX, a.imageSizeY, a.sensorTick,
                  previewAtPresetResolution ? "" : " (ignored by previews unless --preview-at-preset)");
          found = true;
          break;
        }
      }
      if (!found) fprintf(stderr, "[cli] WARNING: unknown --preview-preset '%s'\n", qPrintable(presetId));
    }
#ifdef CARLA_STUDIO_WITH_LIBCARLA
    if (const qsizetype ri = args.indexOf("--preview-report");
        ri >= 0 && ri + 1 < args.size() && !requestedSensorTiles.isEmpty()) {
      const int reportSecs = std::max(6, args.at(static_cast<int>(ri + 1)).toInt());
      // --preview-click-disable <seconds>: press the bar's first Disable button at that time.
      int clickDisableAt = -1;
      if (const qsizetype ci = args.indexOf("--preview-click-disable"); ci >= 0 && ci + 1 < args.size())
        clickDisableAt = args.at(static_cast<int>(ci + 1)).toInt();
      auto *reportTimer = new QTimer(&window);
      reportTimer->setInterval(2000);
      auto elapsedSecs = std::make_shared<int>(0);
      auto clickedDisable = std::make_shared<bool>(false);
      QObject::connect(reportTimer, &QTimer::timeout, &window,
                       [&, reportTimer, elapsedSecs, requestedSensorTiles, reportSecs, clickDisableAt, clickedDisable]() {
        *elapsedSecs += 2;
        if (clickDisableAt > 0 && *elapsedSecs >= clickDisableAt && !*clickedDisable) {
          *clickedDisable = true;
          for (QPushButton *b : previewBandwidthBar->findChildren<QPushButton *>()) {
            if (b->text() == QStringLiteral("Disable")) {
              std::printf("[preview] clicking the bar's Disable button\n");
              b->click();
              break;
            }
          }
        }
        for (const QLabel *bl : previewBandwidthBar->findChildren<QLabel *>()) {
          const QString t = bl->text();
          if (t.isEmpty() || bl->width() <= 14) continue;   // skip the colour swatches
          QString plain = t;
          plain.remove(QRegularExpression("<[^>]*>")).replace("&mdash;", "-");
          std::printf("[bar]     %s\n", qPrintable(plain));
        }
        for (const QString &n : requestedSensorTiles) {
          const QLabel *lbl = previewBandwidthLabels.value(n, nullptr);
          std::printf("[preview] t=%ds %s: %.1f Mbps  (tile label \"%s\", active=%d)\n", *elapsedSecs,
                      qPrintable(n), previewBandwidthMbps.value(n, 0.0),
                      lbl ? qPrintable(lbl->text()) : "n/a", activePreviewSensors.contains(n) ? 1 : 0);
        }
        std::fflush(stdout);
        if (*elapsedSecs >= reportSecs) {
          reportTimer->stop();
          QApplication::exit(0);
        }
      });
      reportTimer->start();
    }
#endif
    bool cliStartRequested = false;
    auto requestCliStartOnce = [&]() {
      if (cliStartRequested || launchRequestedOrRunning) {
        cliStartRequested = true;
        return;
      }
      if (startBtn && startBtn->isEnabled()) {
        cliStartRequested = true;
        startBtn->click();
      }
    };
    if (!cliWarn.isEmpty()) {
      fprintf(stderr, "[cli] WARNING: %s\n", cliWarn.toUtf8().constData());
    }

#ifdef CARLA_STUDIO_WITH_LIBCARLA
    // --autotest-l5 [seconds]: press the real START and L5 buttons, then check that the
    // ego vehicle really self-drives through libCARLA. Prints [autotest] lines, exits 0 on
    // PASS, 1 on FAIL, 3 if START never produced an in-app vehicle.
    if (const qsizetype autoL5Idx = args.indexOf("--autotest-l5"); autoL5Idx >= 0) {
      struct AutoL5 { int phase = 0; int tick = 0; int driveTicks = 0; double path = 0.0;
                      double maxSpeed = 0.0; bool havePrev = false; float px = 0, py = 0; };
      int driveSecs = 40;
      if (autoL5Idx + 1 < args.size()) {
        bool ok = false;
        const int v = args.at(static_cast<int>(autoL5Idx + 1)).toInt(&ok);
        if (ok && v > 0) driveSecs = v;
      }
      // --autotest-host <ip>: attach to a simulator already running on another machine
      // (no START press: START would launch a local simulator).
      QString autoHost;
      if (const qsizetype hi = args.indexOf("--autotest-host"); hi >= 0 && hi + 1 < args.size())
        autoHost = args.at(static_cast<int>(hi + 1)).trimmed();
      auto st = std::make_shared<AutoL5>();
      auto *autoTimer = new QTimer(&window);
      autoTimer->setInterval(1000);
      auto say = [](const QString &m) { fprintf(stdout, "[autotest] %s\n", m.toUtf8().constData()); fflush(stdout); };
      QObject::connect(autoTimer, &QTimer::timeout, &window, [&, autoTimer, st, driveSecs, say, autoHost]() {
        ++st->tick;
        if (st->phase == 0 && st->tick == 1 && !optDriverInApp->isChecked()) {
          // A user picks the driver backend in the Actuate tab; do the same here.
          say("driver backend is Python - selecting the libCARLA backend (Actuate tab)");
          applyActuateBackend(QStringLiteral("libcarla"));  // same call the Actuate tab makes
        }
        if (st->phase == 0 && !autoHost.isEmpty() && !in_app_drive_vehicle && st->tick == 1) {
          say(QString("attaching the in-app libCARLA driver to %1:2000 (remote simulator)").arg(autoHost));
          targetHost->setText(autoHost);
          setSimulationStatus("Running");
          launchSelectedDriverMode(QString(), autoHost, 2000, QStringLiteral("Town01"));
          return;
        }
        if (st->phase == 0) {
          if (autoHost.isEmpty()) requestCliStartOnce();
          if (st->tick == 1 || st->tick % 10 == 0)
            say(QString("t=%1 s %2 | startBtn=%3 rootOk=%4 | port2000=%5 | driver in-app=%6 python=%7")
                  .arg(st->tick).arg(statusLabel->text())
                  .arg(startBtn->isEnabled() ? "enabled" : "disabled")
                  .arg(rootConfiguredOk ? "yes" : "no")
                  .arg(isCarlaPortReachable(2000) ? "open" : "closed")
                  .arg(optDriverInApp->isChecked() ? "checked" : "unchecked")
                  .arg(optDriverPython->isChecked() ? "checked" : "unchecked"));
          if (in_app_drive_vehicle) {
            const auto t = in_app_drive_vehicle->GetTransform();
            say(QString("START done after %1 s: in-app vehicle id=%2 at (%3, %4)")
                  .arg(st->tick).arg(in_app_drive_vehicle->GetId())
                  .arg(static_cast<double>(t.location.x), 0, 'f', 1)
                  .arg(static_cast<double>(t.location.y), 0, 'f', 1));
            QAbstractButton *l5 = saeBtnGroup->button(5);
            if (!l5) { say("FAIL: no L5 button"); autoTimer->stop(); QApplication::exit(1); return; }
            l5->click();
            say("L5 button pressed");
            st->phase = 1;
          } else if (st->tick >= 420) {
            say("FAIL: START did not produce an in-app vehicle within 420 s");
            autoTimer->stop(); QApplication::exit(3);
          }
          return;
        }
        if (!in_app_drive_vehicle) { say("FAIL: vehicle disappeared"); autoTimer->stop(); QApplication::exit(1); return; }
        const auto loc = in_app_drive_vehicle->GetLocation();
        const auto vel = in_app_drive_vehicle->GetVelocity();
        const double sp = std::sqrt(static_cast<double>(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z));
        st->maxSpeed = std::max(st->maxSpeed, sp);
        if (st->havePrev) st->path += std::hypot(static_cast<double>(loc.x - st->px), static_cast<double>(loc.y - st->py));
        st->px = loc.x; st->py = loc.y; st->havePrev = true;
        ++st->driveTicks;
        if (st->driveTicks % 5 == 0) {
          say(QString("t=%1 s speed=%2 km/h path=%3 m").arg(st->driveTicks).arg(sp * 3.6, 0, 'f', 1).arg(st->path, 0, 'f', 1));
          QString ctl = QStringLiteral("control n/a");
          try {
            const auto c = in_app_drive_vehicle->GetControl();
            ctl = QString("thr=%1 brk=%2 steer=%3 hand=%4 rev=%5")
                    .arg(static_cast<double>(c.throttle), 0, 'f', 2).arg(static_cast<double>(c.brake), 0, 'f', 2)
                    .arg(static_cast<double>(c.steer), 0, 'f', 2).arg(c.hand_brake ? 1 : 0).arg(c.reverse ? 1 : 0);
          } catch (...) {}
          say(QString("  %1 | mode=%2 agent=%3 done=%4 driveTick=%5 | %6")
                .arg(statusLabel->text()).arg(static_cast<int>(selfDriveMode))
                .arg(selfDriveAgent ? "yes" : "NO").arg(selfDriveAgent && selfDriveAgent->Done() ? "yes" : "no")
                .arg(inAppDriveTick->isActive() ? "running" : "STOPPED").arg(ctl));
        }
        if (st->driveTicks >= driveSecs) {
          const bool pass = st->path > 20.0 && st->maxSpeed > 1.0;
          say(QString("%1: path=%2 m, max speed=%3 km/h over %4 s")
                .arg(pass ? "RESULT PASS (L5 self-drove)" : "RESULT FAIL (vehicle did not self-drive)")
                .arg(st->path, 0, 'f', 1).arg(st->maxSpeed * 3.6, 0, 'f', 1).arg(driveSecs));
          autoTimer->stop();
          QApplication::exit(pass ? 0 : 1);
        }
      });
      QTimer::singleShot(1500, &window, [autoTimer]() { autoTimer->start(); });
    }
#endif

    if (!requestedPreviewMode.isEmpty()) {
      auto *viewTimer = new QTimer(&window);
      viewTimer->setInterval(1500);
      auto tries = std::make_shared<int>(0);
      QObject::connect(viewTimer, &QTimer::timeout, &window, [&, viewTimer, tries, requestedPreviewMode]() {
        ++(*tries);
        requestCliStartOnce();
        bool clicked = false;
        if (requestedPreviewMode == "driver" && fpvBtn && fpvBtn->isEnabled()) { fpvBtn->click(); clicked = true; }
        else if (requestedPreviewMode == "chase" && tpvBtn && tpvBtn->isEnabled()) { tpvBtn->click(); clicked = true; }
        else if (requestedPreviewMode == "cockpit" && cpvBtn && cpvBtn->isEnabled()) { cpvBtn->click(); clicked = true; }
        else if (requestedPreviewMode == "bev" && bevBtn && bevBtn->isEnabled()) { bevBtn->click(); clicked = true; }
        if (clicked || *tries >= 80) {
          viewTimer->stop();
          viewTimer->deleteLater();
        }
      });
      QTimer::singleShot(800, &window, [viewTimer]() { viewTimer->start(); });
    }

    if (autoLaunchMcityMkz) {
      auto *startTimer = new QTimer(&window);
      startTimer->setInterval(1500);
      auto tries = std::make_shared<int>(0);
      QObject::connect(startTimer, &QTimer::timeout, &window, [&, startTimer, tries]() {
        ++(*tries);
        if ((startBtn && startBtn->isEnabled()) || launchRequestedOrRunning) {
          requestCliStartOnce();
          startTimer->stop();
          startTimer->deleteLater();
          return;
        }
        if (*tries >= 80) {
          startTimer->stop();
          startTimer->deleteLater();
        }
      });
      QTimer::singleShot(900, &window, [startTimer]() { startTimer->start(); });
    }

    if (!requestedSensorTiles.isEmpty()) {
      auto *sensorTimer = new QTimer(&window);
      sensorTimer->setInterval(2500);
      auto tries = std::make_shared<int>(0);
      auto requested = std::make_shared<bool>(false);
      QObject::connect(sensorTimer, &QTimer::timeout, &window, [&, sensorTimer, tries, requested, requestedSensorTiles]() {
        ++(*tries);
        requestCliStartOnce();

        bool triggerReady = true;
        if (!*requested) {
          for (const QString &name : requestedSensorTiles) {
            addPreviewTileByName(name);
          }
          if (previewDock) { previewDock->show(); previewDock->raise(); }
#ifdef CARLA_STUDIO_WITH_LIBCARLA
          tryConnectForPreviews(-1);
          for (int i = 0; i < requestedSensorTiles.size(); ++i) {
            const QString name = requestedSensorTiles[i];
            if (activePreviewSensors.contains(name)) continue;
            QTimer::singleShot(i * 350, &window, [&, name]() { startSensorPreview(name); });
            triggerReady = false;
          }
#endif
          *requested = true;
        } else {
#ifdef CARLA_STUDIO_WITH_LIBCARLA
          for (const QString &name : requestedSensorTiles) {
            if (!activePreviewSensors.contains(name)) {
              triggerReady = false;
              break;
            }
          }
#endif
        }

        bool allTilesPresent = true;
        for (const QString &name : requestedSensorTiles) {
          if (!previewTiles.contains(name)) {
            allTilesPresent = false;
            break;
          }
        }

        if ((*requested && allTilesPresent && triggerReady) || *tries >= 120) {
          sensorTimer->stop();
          sensorTimer->deleteLater();
        }
      });
      QTimer::singleShot(1000, &window, [sensorTimer]() { sensorTimer->start(); });
    }

    if (legacyAutoFisheye4 && requestedSensorTiles.isEmpty()) {
      // One-line automation path: launch (if needed), then wait until all
      // 4 fisheye preview tiles are attached.
      auto *onceTimer = new QTimer(&window);
      onceTimer->setInterval(3000);
      auto tries = std::make_shared<int>(0);
      auto previewRequested = std::make_shared<bool>(false);
      QObject::connect(onceTimer, &QTimer::timeout, &window, [&, onceTimer, tries, previewRequested]() {
        ++(*tries);
        requestCliStartOnce();
        if (applySensorsBtn && applySensorsBtn->isEnabled()) {
          openFisheyePreviews();
          *previewRequested = true;
        }

        const QStringList fisheyeTiles = {
          QStringLiteral("Fisheye Front"),
          QStringLiteral("Fisheye Rear"),
          QStringLiteral("Fisheye Left"),
          QStringLiteral("Fisheye Right")
        };
        bool haveAllTiles = true;
        for (const QString &name : fisheyeTiles) {
          if (!previewTiles.contains(name)) {
            haveAllTiles = false;
            break;
          }
        }

        if (*previewRequested && haveAllTiles) {
          onceTimer->stop();
          onceTimer->deleteLater();
          return;
        }
        if (*tries >= 120) {
          onceTimer->stop();
          onceTimer->deleteLater();
        }
      });
      QTimer::singleShot(1500, &window, [onceTimer]() { onceTimer->start(); });
    }

    if (previewLive) {
      // Live mode for terminal-driven demos: keep nudging START + fisheye preview
      // until the sim is fully ready and previews are attached, then stop.
      auto *autoTimer = new QTimer(&window);
      autoTimer->setInterval(4000);
      auto autoTicks = std::make_shared<int>(0);
      QObject::connect(autoTimer, &QTimer::timeout, &window, [&, autoTimer, autoTicks]() {
        ++(*autoTicks);
        requestCliStartOnce();
        if (applySensorsBtn && applySensorsBtn->isEnabled()) {
          openFisheyePreviews();
        }
        if (previewDock) {
          previewDock->show();
          previewDock->raise();
        }
        bool allReady = previewTiles.contains("Fisheye Front")
          && previewTiles.contains("Fisheye Rear")
          && previewTiles.contains("Fisheye Left")
          && previewTiles.contains("Fisheye Right");
#ifdef CARLA_STUDIO_WITH_LIBCARLA
        allReady = allReady
          && activePreviewSensors.contains("Fisheye Front")
          && activePreviewSensors.contains("Fisheye Rear")
          && activePreviewSensors.contains("Fisheye Left")
          && activePreviewSensors.contains("Fisheye Right");
#endif
        if (allReady || *autoTicks >= 25) {
          autoTimer->stop();
          autoTimer->deleteLater();
        }
      });
      QTimer::singleShot(1500, &window, [autoTimer]() { autoTimer->start(); });
    }

    if (autoFullPreview) {
      // Populate the full 5×4 grid: 4 ego tiles in hero row + 16 sensor tiles.
      // Tile layout:
      //   row 0 (hero): Ego Driver, Ego Chase, Ego Cockpit, Ego Bird Eye
      //   col 0 rows 1-4: Fisheye Front/Rear/Left/Right
      //   col 1 rows 1-4: Camera Front/Rear/Left/Right
      //   col 2 rows 1-4: Radar Front/Rear/Left/Right
      //   col 3 rows 1-4: GNSS, IMU, Collision, Lane Invasion
      //
      // NOTE: Do NOT call openFisheyePreviews() here — it would trigger fisheye
      // checkboxes via doCheckSync and then previewSensorsBtn->click() would see
      // them as selected and attempt to re-spawn them, causing a double-spawn
      // before activePreviewSensors is populated.  Instead check the fisheye
      // checkboxes directly in the `want` list below and let previewSensorsBtn
      // handle the full 16-sensor batch in one shot.
      //
      // sensor.other.obstacle (Sonar) is excluded: in CARLA 0.10.0 the obstacle
      // detector's LibCarla background-thread deserialiser can throw an uncaught
      // exception, which triggers std::terminate and aborts the process.
      auto *fullTimer = new QTimer(&window);
      // 8 s between retries: with 16 sensors × 350 ms stagger = 5.6 s total
      // spawn time, 8 s ensures all staggered timers from the previous batch
      // have fired before we attempt to start the next retry batch.
      fullTimer->setInterval(8000);
      auto fullTicks = std::make_shared<int>(0);
      QObject::connect(fullTimer, &QTimer::timeout, &window,
          [&, fullTimer, fullTicks]() {
        ++(*fullTicks);
        requestCliStartOnce();
        // Hero row — 4 ego camera tiles.
        if (applySensorsBtn && applySensorsBtn->isEnabled())
          openEgoPreviews();
        // 16 sensor tiles via checkbox selection + previewSensorsBtn.
        if (previewSensorsBtn && previewSensorsBtn->isEnabled()) {
          const QStringList want = {
            QStringLiteral("Fisheye Front"), QStringLiteral("Fisheye Rear"),
            QStringLiteral("Fisheye Left"),  QStringLiteral("Fisheye Right"),
            QStringLiteral("Camera Front"),  QStringLiteral("Camera Rear"),
            QStringLiteral("Camera Left"),   QStringLiteral("Camera Right"),
            QStringLiteral("Radar Front"),   QStringLiteral("Radar Rear"),
            QStringLiteral("Radar Left"),    QStringLiteral("Radar Right"),
            QStringLiteral("GNSS"),          QStringLiteral("IMU"),
            QStringLiteral("Collision"),     QStringLiteral("Lane Invasion")
          };
          for (auto *vec : {&cameraChecks, &radarChecks, &lidarChecks,
                             &navChecks, &gtChecks, &sonarChecks}) {
            for (QCheckBox *cb : *vec) {
              if (cb && want.contains(cb->property("sensor_name").toString()))
                cb->setChecked(true);
            }
          }
          previewSensorsBtn->click();
        }
        if (previewDock) { previewDock->show(); previewDock->raise(); }
        if (*fullTicks >= 12) { fullTimer->stop(); fullTimer->deleteLater(); }
      });
      QTimer::singleShot(1500, &window, [fullTimer]() { fullTimer->start(); });
    }

    const qsizetype csIdx = args.indexOf("--capture-screenshots");
    if (csIdx != -1 && csIdx + 1 < args.size()) {
      const QString captureOutDir = args.at(static_cast<int>(csIdx + 1));
      // Parse optional --capture-delay <ms> (default 1800 for dialogs, 8000 for live stats)
      const qsizetype cdIdx = args.indexOf("--capture-delay");
      const int captureStatsDelayMs = (cdIdx != -1 && cdIdx + 1 < args.size())
          ? args.at(static_cast<int>(cdIdx + 1)).toInt() : 8000;
      // This block ends before app.exec() runs the timer below, so nothing declared in it
      // (args, cdIdx, ...) may be touched from the lambda: evaluate the flags now, capture by value.
      const bool captureStartFlag   = args.contains("--capture-start");
      // --capture-host <ip|name>: grab against a simulator running on another machine.
      QString captureHostArg;
      if (const qsizetype chIdx = args.indexOf("--capture-host"); chIdx != -1 && chIdx + 1 < args.size())
        captureHostArg = args.at(static_cast<int>(chIdx + 1)).trimmed();
      const bool captureDelayGiven  = (cdIdx != -1);
      const bool previewCaptureFlag = (args.indexOf("--capture-preview-images") >= 0);
      const bool previewLiveFlag    = previewLive;
      const bool sensorPreviewGiven = sensorPreviewArgProvided;
      QTimer::singleShot(1800, &window, [&, captureOutDir, captureStatsDelayMs, captureStartFlag,
                                         captureDelayGiven, previewCaptureFlag, previewLiveFlag,
                                         sensorPreviewGiven, captureHostArg]() {
        toggleHealthCheckAction->setChecked(true);
        toggleScenarioBuilderAction->setChecked(true);
        toggleLeaderboardAction->setChecked(true);
        if (auto *euro = window.findChild<QListWidget *>("regList_euro-ncap")) euro->setCurrentRow(0);   // shows its runs
        setVehicleImportTabVisible(true);
        QApplication::processEvents();
        QDir().mkpath(captureOutDir);
        const int prevTab = tabs->currentIndex();
        for (int i = 0; i < tabs->count(); ++i) {
          tabs->setCurrentIndex(i);
          QApplication::processEvents();
          QString name = tabs->tabToolTip(i).isEmpty() ? tabs->tabText(i)
                                                        : tabs->tabToolTip(i);
          name.replace(QRegularExpression("[^A-Za-z0-9_]+"), "_");
          if (name.isEmpty()) name = QString("tab_%1").arg(i);
          window.grab().save(captureOutDir + "/tab-" + QString::number(i) + "-" + name + ".png", "PNG");
        }
        tabs->setCurrentIndex(prevTab);
        QApplication::processEvents();

        auto *setupDlg = new carla_studio::setup_wizard::SetupWizardDialog(
            [](const QString &){}, 1, &window);
        setupDlg->show();
        QApplication::processEvents();
        setupDlg->grab().save(captureOutDir + "/wizard-setup.png", "PNG");
        setupDlg->hide();
        setupDlg->deleteLater();
        QApplication::processEvents();

        auto *importDlg = new carla_studio::setup_wizard::SetupWizardDialog(
            [](const QString &){}, 0, &window);
        importDlg->show();
        QApplication::processEvents();
        importDlg->grab().save(captureOutDir + "/wizard-vehicle-import.png", "PNG");
        importDlg->hide();
        importDlg->deleteLater();
        QApplication::processEvents();

        QTimer::singleShot(600, &window, [captureOutDir, w = &window]() {
          // Assembly is not modal, so look it up as a child of the window; openSensorConfigDialog
          // does not return until it is closed.
          const QList<QDialog *> dialogs = w->findChildren<QDialog *>();
          for (QDialog *d : dialogs) {
            if (!d->isVisible() || !d->windowTitle().startsWith("Calibration View")) continue;
            d->grab().save(captureOutDir + "/dialog-sensor-assembly.png", "PNG");
            d->close();
          }
        });
        openSensorConfigDialog("Fisheye");

        // What is the target (localhost / container / remotehost) and is a simulator already
        // answering there? A running simulator is attached to, never started a second time; on a
        // remote or container target with nothing running there is nothing to START from here.
        if (!captureHostArg.isEmpty() && targetHost) targetHost->setText(captureHostArg);
        const QString runtimeText = !captureHostArg.isEmpty() ? QStringLiteral("remotehost")
            : (runtimeTarget ? runtimeTarget->currentText() : QString());
        const bool localRuntime = runtimeText.isEmpty() || runtimeText.startsWith("localhost");
        // localhost and container publish the RPC port on this machine; a remote host is dialled directly.
        const bool remoteRuntime = runtimeText.startsWith("remotehost") || runtimeText.endsWith("(remote)");
        const QString probeHost = (remoteRuntime && targetHost && !targetHost->text().trimmed().isEmpty())
            ? targetHost->text().trimmed() : QStringLiteral("127.0.0.1");
        const bool simUp = tcpPortOpen(probeHost, 2000, 1500);
        fprintf(stderr, "[capture] probe %s:2000 -> %s\n", probeHost.toUtf8().constData(),
                simUp ? "connected" : "no answer");
        // Attach-only by default: a capture never launches a simulator (energy, GPU) unless asked to
        // with --capture-start; Studio stops what it started when it exits.
        const bool wantStart = !simUp && localRuntime && captureStartFlag;
        // Long timers only when a simulator is being started or previewed live; otherwise grab what
        // is there and finish, so a headless box / container / SSH run takes seconds.
        const bool longRun = previewLiveFlag || wantStart;
        const int statsDelay = (captureDelayGiven || longRun) ? captureStatsDelayMs : 4000;   // after the sensor dialog has closed
        fprintf(stderr, "[capture] runtime=%s simulator=%s platform=%s\n",
                runtimeText.toUtf8().constData(), simUp ? "reachable" : "not reachable",
                QGuiApplication::platformName().toUtf8().constData());

        // In capture mode, first request START so a hero vehicle can be present.
        if (wantStart) {
          QTimer::singleShot(2200, &window, [&]() {
            if (startBtn && startBtn->isEnabled()) {
              startBtn->click();
            }
          });
        }

        // Re-grab Home tab after stats have had time to populate from
        // SSH ps + nvidia-smi + /proc — typically 3-4 refresh cycles.
        QTimer::singleShot(statsDelay, &window, [&, captureOutDir]() {
          const int prev = tabs->currentIndex();
          tabs->setCurrentIndex(0);
          QApplication::processEvents();
          window.grab().save(captureOutDir + "/tab-0-Home-stats.png", "PNG");
          tabs->setCurrentIndex(prev);
          fprintf(stderr, "[capture] stats screenshot saved to %s/tab-0-Home-stats.png\n",
                  captureOutDir.toUtf8().constData());
        });

        // Legacy-only: nudge fisheye preview capture path when no explicit CLI
        // sensor-preview/capture-preview-images automation is active.
        if (!sensorPreviewGiven && !previewCaptureFlag) {
          QTimer::singleShot(12000, &window, [&, captureOutDir]() {
            const int prev = tabs->currentIndex();
            for (int i = 0; i < tabs->count(); ++i) {
              const QString t = tabs->tabText(i);
              const QString tip = tabs->tabToolTip(i);
              if (t.contains("Sim", Qt::CaseInsensitive)
                  || tip.contains("Sim", Qt::CaseInsensitive)
                  || t.contains("Launch", Qt::CaseInsensitive)
                  || tip.contains("Launch", Qt::CaseInsensitive)) {
                tabs->setCurrentIndex(i);
                break;
              }
            }
            QApplication::processEvents();
            if (applySensorsBtn && applySensorsBtn->isEnabled()) {
              openFisheyePreviews();
            }
            tabs->setCurrentIndex(prev);
          });
        }

        const int captureDelayMs = previewLiveFlag ? 70000 : (longRun ? 32000 : (simUp ? 8000 : 5500));
        const int quitDelayMs = previewLiveFlag ? 73000 : (longRun ? 34000 : (simUp ? 10000 : 7000));

        QTimer::singleShot(captureDelayMs, &window, [&, captureOutDir]() {
          QApplication::processEvents();
          window.grab().save(captureOutDir + "/fisheye-preview-window.png", "PNG");
          if (previewDock && previewDock->isVisible()) {
            previewDock->grab().save(captureOutDir + "/fisheye-preview-dock.png", "PNG");
          }
        });

        QTimer::singleShot(quitDelayMs, &window, [&, captureOutDir, runtimeText, simUp]() {
          // manifest.json: what was grabbed, from which target, in which environment.
          QJsonArray files;
          for (const QString &f : QDir(captureOutDir).entryList({"*.png"}, QDir::Files, QDir::Name))
            files.append(f);
          const QJsonObject manifest{
            {"runtime", runtimeText}, {"simulator_reachable", simUp},
            {"qt_platform", QGuiApplication::platformName()},
            {"host", targetHost ? targetHost->text().trimmed() : QString()},
            {"count", static_cast<int>(files.size())}, {"files", files}};
          QFile mf(captureOutDir + "/manifest.json");
          if (mf.open(QIODevice::WriteOnly | QIODevice::Truncate))
            mf.write(QJsonDocument(manifest).toJson(QJsonDocument::Indented));
          app.quit();
        });
      });
    }
  }

  return app.exec();
}
