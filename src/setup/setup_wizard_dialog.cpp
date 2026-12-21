// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "setup/setup_wizard_dialog.h"
#include "setup/carla_branches.h"

#include "setup/build_progress.h"
#include "setup/prereq_probe.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <algorithm>
#include <QProcess>
#include <QDateTime>
#include <QProgressBar>
#include <QSet>
#include <QMessageBox>
#include <memory>
#include <QTextDocument>
#include <QTextBlock>
#include <QTextCursor>
#include <QProcessEnvironment>
#include "integrations/hf/hugging_face.h"
#include "integrations/auth/github_auth.h"
#include <functional>
#include <QInputDialog>
#include <QDesktopServices>
#include <QSignalBlocker>
#include <QThread>
#include <QSlider>
#include <QCoreApplication>
#include <QFile>
#include <QTimer>
#include <QDirIterator>
#include <QPushButton>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTime>
#include <QUrl>
#include <QVBoxLayout>

namespace carla_studio::setup_wizard {

namespace {

QString stamp() { return QTime::currentTime().toString("hh:mm:ss"); }

QString defaultClonePath() {
  const QString envSrc  = QString::fromLocal8Bit(qgetenv("CARLA_SRC_ROOT")).trimmed();
  if (!envSrc.isEmpty()) return envSrc;
  const QString envRoot = QString::fromLocal8Bit(qgetenv("CARLA_ROOT")).trimmed();
  if (!envRoot.isEmpty()) return envRoot;
  return QDir::homePath() + "/carla/CARLA_src";
}

// The packaged simulator a finished build leaves under <clone>/Build/Package: the .app on macOS, the
// folder holding CarlaUnreal.sh / CarlaUnreal.exe elsewhere. Empty while there is none.
QString findPackagedRoot(const QString &dest) {
  QDirIterator it(dest + "/Build/Package", QStringList() << "*.app" << "CarlaUnreal.sh" << "CarlaUnreal.exe",
                  QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    it.next();
    if (it.fileName().endsWith(".app")) return it.filePath();
    if (!it.filePath().contains(".app/")) return QFileInfo(it.filePath()).absolutePath();
  }
  return QString();
}

// Paths Studio's embedded macOS patch for CARLA touches. A clone that differs only there counts as clean.
QSet<QString> studioPatchPaths() {
  QSet<QString> paths;
  QFile f(":/patches/macos/carla-1.0.patch");
  if (!f.open(QIODevice::ReadOnly)) return paths;
  for (const QByteArray &line : f.readAll().split('\n'))
    if (line.startsWith("+++ b/")) paths.insert(QString::fromUtf8(line.mid(6)).section('\t', 0, 0).trimmed());
  return paths;
}

QString defaultUePath() {
  const QString env = QString::fromLocal8Bit(qgetenv("CARLA_UNREAL_ENGINE_PATH")).trimmed();
  if (!env.isEmpty()) return env;
  return QDir::homePath() + "/carla/Unreal5";
}

constexpr const char *kCommunityMaps[][2] = {
  { "Mcity Digital Twin",          "https://mcity.umich.edu/" },
  { "Apollo HD Maps (Town01-05)",  "https://github.com/MaisJamal/Carla_apollo_maps" },
};

void styleDot(QLabel *dot, bool ok) {
  dot->setText(ok ? "✓" : "·");
  dot->setStyleSheet(ok ? "color:#33AA55; font-weight:600;"
                        : "color:#888;");
}

}

SetupWizardDialog::SetupWizardDialog(SetCarlaRoot set_carla_root,
                                     int initial_tab,
                                     QWidget *parent)
    : QDialog(parent),
      m_set_carla_root(std::move(set_carla_root)) {
  setWindowTitle("CARLA · Setup Wizard - CARLA Studio");
  resize(720, 640);

  m_nam = new QNetworkAccessManager(this);

  auto *root = new QVBoxLayout(this);
  root->setContentsMargins(10, 10, 10, 10);
  root->setSpacing(8);

  m_tabs = new QTabWidget(this);
  m_tabs->addTab(build_binary_tab(), "Binary Package");
  m_tabs->addTab(build_source_tab(), "Build from Source");
  m_tabs->addTab(build_maps_tab(),   "Maps");
  root->addWidget(m_tabs, 1);

  m_tabs->setCurrentIndex(std::clamp(initial_tab, 0, 2));

  connect(m_tabs, &QTabWidget::currentChanged, this, [this](int idx) {
    if (idx == 2 && m_maps_list && m_maps_list->count() <= 2)
      fetch_releases();
  });

  refresh_prereqs();
  if (std::clamp(initial_tab, 0, 2) == 2)
    fetch_releases();
}

QWidget *SetupWizardDialog::build_binary_tab() {
  auto *w = new QWidget();
  auto *l = new QVBoxLayout(w);
  l->setContentsMargins(10, 10, 10, 10);
  l->setSpacing(8);
  auto *intro = new QLabel(
    "Download a pre-built CARLA release tarball and extract it to a target "
    "directory. Studio sets <code>CARLA_ROOT</code> automatically.");
  intro->setWordWrap(true);
  l->addWidget(intro);

  auto *useExisting = new QLabel(
    "<small>For now, use <b>Tools → Install / Update CARLA…</b> to manage "
    "binary releases. The full release picker will land here in a follow-up.</small>");
  useExisting->setWordWrap(true);
  l->addWidget(useExisting);
  l->addStretch();
  return w;
}

QWidget *SetupWizardDialog::build_source_tab() {
  auto *w = new QWidget();
  auto *l = new QVBoxLayout(w);
  l->setContentsMargins(10, 10, 10, 10);
  l->setSpacing(8);

  auto *cloneRow = new QHBoxLayout();
  cloneRow->addWidget(new QLabel("Clone to:"));
  m_clone_path = new QLineEdit(defaultClonePath());
  cloneRow->addWidget(m_clone_path, 1);
  auto *browseClone = new QPushButton("Browse…");
  cloneRow->addWidget(browseClone);
  l->addLayout(cloneRow);
  connect(browseClone, &QPushButton::clicked, this, &SetupWizardDialog::browse_clone_path);

  auto *introBox = new QLabel(
    "<b>Build CARLA from Source</b> - clones the CARLA GitHub repo and "
    "compiles the Unreal Engine plugin. Required for Vehicle Model Import.");
  introBox->setWordWrap(true);
  introBox->setStyleSheet(
    "background:#FFF8E1; color:#5C4400; padding:6px; border:1px solid #E5C070;");
  l->addWidget(introBox);

#ifdef Q_OS_MACOS
  auto *fullBuild = new QLabel(
    "<small><b>On a Mac, <i>Build</i> does all of this in a terminal window, asking before each step:</b><br>"
    "1. Xcode (the full app) and Homebrew, then git, git-lfs, cmake, ninja, Python 3.10 and Rosetta.<br>"
    "2. Unreal Engine: clones CARLA's fork (<code>ue58-dev-carla</code>; a GitHub account linked to Epic Games "
    "is needed, use <i>Sign in to GitHub</i>), runs its Setup and GenerateProjectFiles.<br>"
    "3. CARLA <code>1.0</code>: clones it and applies Studio's macOS patches.<br>"
    "4. Compiles CARLA and packages the app. The first time takes many hours and a few hundred GB.<br>"
    "5. Sets <code>CARLA_ROOT</code> to the finished <code>.app</code>.<br>"
    "Use <i>Build settings</i> to choose how many cores it uses.</small>");
#else
  auto *fullBuild = new QLabel(
    "<small><b>Build does all of this in a terminal window, asking before each step:</b> installs the missing "
    "tools, clones CARLA's Unreal Engine fork (a GitHub account linked to Epic Games is needed, use "
    "<i>Sign in to GitHub</i>), clones and compiles CARLA, and sets <code>CARLA_ROOT</code>. "
    "The first time takes hours and a few hundred GB. "
    "<a href='https://carla-ue5.readthedocs.io/en/latest/build_linux_ue5/'>UE5 build docs ↗</a></small>");
#endif
  fullBuild->setOpenExternalLinks(true);
  fullBuild->setWordWrap(true);
  l->addWidget(fullBuild);

  auto *branchRow = new QHBoxLayout();
  branchRow->addWidget(new QLabel("Branch:"));
  m_branch_combo = new QComboBox();
  // The list is per platform (setup/carla_branches.h): the organisation's CI branches on Linux and
  // Windows, which also take a typed branch or tag (e.g. a future UE 5.9 one); on macOS exactly one
  // branch, the one that compiles completely from source there, and the box is not editable.
  m_branch_combo->setEditable(studio::setup::carlaBranchEditable());
  m_branch_combo->addItems(studio::setup::supportedCarlaBranches());
  branchRow->addWidget(m_branch_combo);
#if defined(Q_OS_MACOS)
  const QString platformName = "macOS";
#elif defined(Q_OS_WIN)
  const QString platformName = "Windows";
#else
  const QString platformName = "Linux";
#endif
  auto *platformNote = new QLabel(QString("<small>Detected: <b>%1</b>. %2</small>").arg(platformName,
      studio::setup::supportedCarlaBranches().size() == 1
          ? "This is the branch that builds completely from source here."
          : "These are the branches that build here; another can be typed in."));
  m_branch_combo->setEnabled(studio::setup::supportedCarlaBranches().size() > 1 || studio::setup::carlaBranchEditable());
  branchRow->addWidget(platformNote);
  branchRow->addStretch();
  l->addLayout(branchRow);

  auto *prereqGroup = new QGroupBox("Prerequisites");
  auto *prereqLayout = new QVBoxLayout(prereqGroup);
  auto *prereqHeader = new QHBoxLayout();
  prereqHeader->addStretch();
  m_install_prereq_btn = new QPushButton("Install Prerequisites…");
  auto *ghBtn = new QPushButton("Sign in to GitHub…");
  auto *hfBtn = new QPushButton("Sign in to Hugging Face…");
  prereqHeader->addWidget(ghBtn);
  prereqHeader->addWidget(hfBtn);
  connect(ghBtn, &QPushButton::clicked, this, &SetupWizardDialog::on_sign_in_github);
  connect(hfBtn, &QPushButton::clicked, this, &SetupWizardDialog::on_sign_in_huggingface);
  prereqHeader->addWidget(m_install_prereq_btn);
  prereqLayout->addLayout(prereqHeader);

  auto addRow = [&](QLabel *&dot, QLabel *&detail, const QString &name) {
    auto *row = new QHBoxLayout();
    dot = new QLabel("·");
    dot->setFixedWidth(16);
    auto *toolLabel = new QLabel(name);
    toolLabel->setStyleSheet("font-family: monospace;");
    detail = new QLabel("checking…");
    detail->setStyleSheet("color:#666;");
    row->addWidget(dot);
    row->addWidget(toolLabel);
    row->addWidget(detail, 1);
    prereqLayout->addLayout(row);
  };
  addRow(m_git_dot,   m_git_detail,   "git - version control");
  addRow(m_lfs_dot,   m_lfs_detail,   "git-lfs - large-file content submodule");
  addRow(m_ninja_dot, m_ninja_detail, "ninja - build executor");
  addRow(m_cmake_dot, m_cmake_detail, "cmake");
  l->addWidget(prereqGroup);

  auto *ueRow = new QHBoxLayout();
  ueRow->addWidget(new QLabel("UE5 path:"));
  m_ue_path = new QLineEdit(defaultUePath());
  ueRow->addWidget(m_ue_path, 1);
  auto *browseUe = new QPushButton("Browse…");
  ueRow->addWidget(browseUe);
  m_ue_ready_label = new QLabel("·");
  m_ue_ready_label->setFixedWidth(56);
  ueRow->addWidget(m_ue_ready_label);
  l->addLayout(ueRow);
  connect(browseUe, &QPushButton::clicked, this, &SetupWizardDialog::browse_ue_path);
  connect(m_ue_path, &QLineEdit::textChanged, this, [this](const QString &) { refresh_prereqs(); });

  // Build settings: how many compile jobs run in parallel. Low, Balanced (halfway) and Max are presets;
  // the slider is always free, and "User" shows in the box while it sits somewhere else.
  const int cores = qMax(1, QThread::idealThreadCount());
  const qint64 ramGb = QString(run_shell(
#ifdef Q_OS_MACOS
      "sysctl -n hw.memsize"
#else
      "awk '/MemTotal/{print $2*1024}' /proc/meminfo"
#endif
      , 3000)).trimmed().toLongLong() / 1073741824LL;
  const int lowJobs = qMax(1, cores / 4), maxJobs = cores, midJobs = (lowJobs + maxJobs) / 2;
  auto *speedRow = new QHBoxLayout();
  speedRow->addWidget(new QLabel("Build settings:"));
  m_speed_combo = new QComboBox();
  m_speed_combo->addItems({"Low", "Balanced", "Max"});
  m_speed_combo->setCurrentText("Balanced");
  speedRow->addWidget(m_speed_combo);
  m_jobs_slider = new QSlider(Qt::Horizontal);
  m_jobs_slider->setRange(1, cores);
  m_jobs_slider->setValue(midJobs);
  speedRow->addWidget(m_jobs_slider, 1);
  m_jobs_label = new QLabel();
  m_jobs_label->setMinimumWidth(230);
  speedRow->addWidget(m_jobs_label);
  l->addLayout(speedRow);
  auto showJobs = [this, cores, ramGb]() {
    m_jobs_label->setText(QString("%1 parallel jobs  (%2 cores, %3 GB RAM)")
                              .arg(m_jobs_slider->value()).arg(cores).arg(ramGb));
  };
  auto dropUser = [this]() {
    const int u = m_speed_combo->findText("User");
    if (u >= 0) m_speed_combo->removeItem(u);
  };
  connect(m_speed_combo, &QComboBox::currentTextChanged, this,
          [=, this](const QString &m) {
    if (m == "User") return;
    dropUser();
    QSignalBlocker b(m_jobs_slider);
    m_jobs_slider->setValue(m == "Low" ? lowJobs : m == "Max" ? maxJobs : midJobs);
    showJobs();
  });
  connect(m_jobs_slider, &QSlider::valueChanged, this, [=, this](int v) {
    QSignalBlocker b(m_speed_combo);
    const QString preset = v == lowJobs ? "Low" : v == maxJobs ? "Max" : v == midJobs ? "Balanced" : QString();
    if (!preset.isEmpty()) { dropUser(); m_speed_combo->setCurrentText(preset); }
    else {
      if (m_speed_combo->findText("User") < 0) m_speed_combo->addItem("User");
      m_speed_combo->setCurrentText("User");
    }
    showJobs();
  });
  showJobs();

  // Build monitor: how far the build is and what the machine is doing, in this window.
  auto *monitor = new QGroupBox("Build monitor");
  auto *monitorLay = new QVBoxLayout(monitor);
  monitorLay->setSpacing(4);
  m_progress = new QProgressBar();
  m_progress->setRange(0, 1000);
  m_progress->setValue(0);
  m_progress->setFormat("Idle");
  m_progress_detail = new QLabel("Press Build: progress, time left and what the build itself uses show here.");
  m_progress_detail->setStyleSheet("color:#666;");
  m_progress_detail->setWordWrap(true);
  monitorLay->addWidget(m_progress);
  monitorLay->addWidget(m_progress_detail);
  auto *resRow = new QHBoxLayout();
  auto makeBar = [&](QProgressBar *&bar, const QString &text) {
    bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setValue(0);
    bar->setFormat(text);
    bar->setMinimumWidth(120);
    resRow->addWidget(bar, 1);
  };
  makeBar(m_cpu_bar, "CPU ...");
  makeBar(m_mem_bar, "Memory ...");
  makeBar(m_gpu_bar, "GPU ...");
  monitorLay->addLayout(resRow);
  l->addWidget(monitor);
  m_stats_timer = new QTimer(this);
  m_stats_timer->setInterval(1000);
  connect(m_stats_timer, &QTimer::timeout, this, &SetupWizardDialog::refresh_resources);
  m_stats_timer->start();

  m_log = new QPlainTextEdit();
  m_log->setReadOnly(true);
  m_log->setMinimumHeight(100);
  m_log->setMaximumBlockCount(20000);
  m_log->setPlaceholderText("Build log will appear here…");
  l->addWidget(m_log, 1);

  m_checkout_status = new QLabel();
  l->addWidget(m_checkout_status);

  auto *btn_row = new QHBoxLayout();
  m_clone_carla_btn   = new QPushButton("Clone CARLA");
  m_clone_unreal_btn  = new QPushButton("Clone Unreal");
  m_build_btn         = new QPushButton("Build");
  m_set_as_root_btn   = new QPushButton("Set as CARLA_ROOT");
  auto *closeBtn      = new QPushButton("Close");
  btn_row->addWidget(m_clone_carla_btn);
  btn_row->addWidget(m_clone_unreal_btn);
  btn_row->addWidget(m_build_btn);
  btn_row->addWidget(m_set_as_root_btn);
  btn_row->addStretch();
  btn_row->addWidget(closeBtn);
  l->addLayout(btn_row);
  m_build_btn->setEnabled(false);
  m_set_as_root_btn->setEnabled(false);

  connect(m_clone_carla_btn,  &QPushButton::clicked, this, &SetupWizardDialog::on_clone_carla);
  connect(m_clone_unreal_btn, &QPushButton::clicked, this, &SetupWizardDialog::on_clone_unreal);
  connect(m_build_btn,        &QPushButton::clicked, this, &SetupWizardDialog::on_build);
  connect(m_set_as_root_btn,  &QPushButton::clicked, this, &SetupWizardDialog::on_set_as_root);
  connect(closeBtn,           &QPushButton::clicked, this, &QDialog::close);
  // Keep the clone buttons in step with what is on disk (debounced: git status can take a moment).
  m_clone_timer = new QTimer(this);
  m_clone_timer->setSingleShot(true);
  m_clone_timer->setInterval(500);
  connect(m_clone_timer, &QTimer::timeout, this, &SetupWizardDialog::refresh_clone_buttons);
  connect(m_clone_path,  &QLineEdit::textChanged, this, [this]() { m_clone_timer->start(); });
  connect(m_ue_path,     &QLineEdit::textChanged, this, [this]() { m_clone_timer->start(); });
  connect(m_branch_combo, &QComboBox::currentTextChanged, this, [this]() { m_clone_timer->start(); });
  m_clone_timer->start();
  connect(m_install_prereq_btn, &QPushButton::clicked, this, [this]() {
    append_log("Installing prerequisites in a terminal window (it asks before changing anything).");
    run_studio_in_terminal(QStringList() << "build" << "--prereqs-only"
                                         << "--directory" << m_clone_path->text().trimmed());
  });

  return w;
}

QWidget *SetupWizardDialog::build_maps_tab() {
  auto *w = new QWidget();
  auto *l = new QVBoxLayout(w);
  l->setContentsMargins(10, 10, 10, 10);
  l->setSpacing(8);

  auto *targetRow = new QHBoxLayout();
  targetRow->addWidget(new QLabel("Target root:"));
  m_maps_target_root = new QLineEdit(defaultClonePath());
  targetRow->addWidget(m_maps_target_root, 1);
  l->addLayout(targetRow);

  auto *intro = new QLabel(
    "<b>Maps</b> Official additional map packs and community-contributed maps - select one to install.");
  intro->setStyleSheet("color:#444;");
  l->addWidget(intro);

  m_maps_list = new QListWidget();
  auto *headerOfficial = new QListWidgetItem("- Official Additional Maps (loading…) -");
  headerOfficial->setFlags(Qt::NoItemFlags);
  headerOfficial->setForeground(Qt::gray);
  m_maps_list->addItem(headerOfficial);
  auto *headerComm = new QListWidgetItem("- Community Maps -");
  headerComm->setFlags(Qt::NoItemFlags);
  headerComm->setForeground(Qt::gray);
  m_maps_list->addItem(headerComm);
  for (const auto &m : kCommunityMaps) {
    auto *it = new QListWidgetItem(QString::fromLatin1(m[0]));
    it->setData(Qt::UserRole, QString::fromLatin1(m[1]));
    m_maps_list->addItem(it);
  }
  l->addWidget(m_maps_list, 1);

  auto *btn_row = new QHBoxLayout();
  m_maps_refresh_btn = new QPushButton("Refresh list");
  m_maps_install_btn = new QPushButton("Install Selected Map");
  auto *closeBtn  = new QPushButton("Close");
  btn_row->addWidget(m_maps_refresh_btn);
  btn_row->addStretch();
  btn_row->addWidget(m_maps_install_btn);
  btn_row->addWidget(closeBtn);
  l->addLayout(btn_row);

  m_maps_log = new QPlainTextEdit();
  m_maps_log->setReadOnly(true);
  m_maps_log->setMaximumHeight(80);
  m_maps_log->setPlainText("Using cached release list.");
  l->addWidget(m_maps_log);

  connect(m_maps_refresh_btn, &QPushButton::clicked, this, &SetupWizardDialog::fetch_releases);
  connect(m_maps_install_btn, &QPushButton::clicked, this, [this]() {
    auto *it = m_maps_list->currentItem();
    if (!it || !(it->flags() & Qt::ItemIsSelectable)) return;
    const QString tag = it->data(Qt::UserRole).toString();
    m_maps_log->appendPlainText(QString("[%1]  Install %2 → %3 (download flow not yet wired).")
                                .arg(stamp(), tag, m_maps_target_root->text().trimmed()));
  });
  connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);

  return w;
}

void SetupWizardDialog::fetch_releases() {
  if (!m_nam || !m_maps_list || !m_maps_log) return;
  m_maps_refresh_btn->setEnabled(false);
  m_maps_log->appendPlainText(QString("[%1]  Fetching release list from GitHub…").arg(stamp()));

  QNetworkRequest req(QUrl("https://api.github.com/repos/carla-simulator/carla/releases?per_page=50"));
  req.setRawHeader("Accept", "application/vnd.github+json");
  req.setRawHeader("X-GitHub-Api-Version", "2022-11-28");

  auto *reply = m_nam->get(req);
  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    reply->deleteLater();
    m_maps_refresh_btn->setEnabled(true);

    if (reply->error() != QNetworkReply::NoError) {
      m_maps_log->appendPlainText(
        QString("[%1]  Network error: %2").arg(stamp(), reply->errorString()));
      return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (!doc.isArray()) {
      m_maps_log->appendPlainText(QString("[%1]  Unexpected response format.").arg(stamp()));
      return;
    }

    auto *header = m_maps_list->item(0);
    if (header) header->setText("- Official Additional Maps -");

    int insertPos = 1;
    for (const QJsonValue &v : doc.array()) {
      const QString tag = v.toObject().value("tag_name").toString();
      if (tag.isEmpty()) continue;
      auto *existing = m_maps_list->item(insertPos);
      if (existing && existing->data(Qt::UserRole).toString() == tag) {
        ++insertPos;
        continue;
      }
      auto *it = new QListWidgetItem(QString("%1  AdditionalMaps").arg(tag));
      it->setData(Qt::UserRole, tag);
      m_maps_list->insertItem(insertPos++, it);
    }

    m_maps_log->appendPlainText(
      QString("[%1]  Loaded %2 release(s).").arg(stamp()).arg(insertPos - 1));
  });
}

void SetupWizardDialog::refresh_prereqs() {
  const auto g = probe_git();
  styleDot(m_git_dot, g.ok); m_git_detail->setText(g.detail);
  const auto lfs = probe_git_lfs();
  styleDot(m_lfs_dot, lfs.ok); m_lfs_detail->setText(lfs.detail);
  const auto n = probe_ninja();
  styleDot(m_ninja_dot, n.ok); m_ninja_detail->setText(n.detail);
  const auto c = probe_cmake();
  styleDot(m_cmake_dot, c.ok); m_cmake_detail->setText(c.detail);

  const QString uePath = m_ue_path->text().trimmed();
  const bool ueOk = read_unreal_version(uePath).valid();
  const UnrealVersion ueVer = read_unreal_version(uePath);
  const bool verOk = !ueVer.valid() || unreal_version_supported(ueVer);
  QString ueText = ueOk ? "✓ found" : "✗ missing";
  if (ueVer.valid()) ueText += QString(" UE %1.%2").arg(ueVer.major).arg(ueVer.minor);
  if (!verOk) ueText = QString("✗ UE %1.%2 < 5.5").arg(ueVer.major).arg(ueVer.minor);
  m_ue_ready_label->setText(ueText);
  m_ue_ready_label->setFixedWidth(120);
  m_ue_ready_label->setStyleSheet((ueOk && verOk) ? "color:#33AA55;" : "color:#CC4444;");
}

void SetupWizardDialog::browse_clone_path() {
  const QString d = QFileDialog::getExistingDirectory(
      this, "Choose clone directory", m_clone_path->text());
  if (!d.isEmpty()) m_clone_path->setText(d);
}

void SetupWizardDialog::browse_ue_path() {
  const QString d = QFileDialog::getExistingDirectory(
      this, "Choose Unreal Engine (5.5 or newer) source directory", m_ue_path->text());
  if (!d.isEmpty()) m_ue_path->setText(d);
}

void SetupWizardDialog::append_log(const QString &line) {
  if (m_log) m_log->appendPlainText(QString("[%1]  %2").arg(stamp(), line));
}

// Runs a shell command and prints its output in the log, git's progress lines replacing each other in
// place. Never asks for a password (GIT_TERMINAL_PROMPT=0), so a clone that needs a sign-in fails with
// git's message instead of hanging; "Sign in to GitHub" is the fix.
void SetupWizardDialog::run_logged(const QString &shellCmd, std::function<void(bool)> onDone) {
  if (m_clone_proc) { append_log("Another clone is still running."); return; }
  m_clone_proc = new QProcess(this);
  m_clone_proc->setProcessChannelMode(QProcess::MergedChannels);
  auto env = QProcessEnvironment::systemEnvironment();
  env.insert("GIT_TERMINAL_PROMPT", "0");
  env.insert("PATH", "/opt/homebrew/bin:/usr/local/bin:" + env.value("PATH"));
  m_clone_proc->setProcessEnvironment(env);
  auto pending = std::make_shared<QByteArray>();
  connect(m_clone_proc, &QProcess::readyRead, this, [this, pending]() {
    pending->append(m_clone_proc->readAll());
    // Lines end with \n; git and ninja progress rewrite one line with \r, so the part after the last \r wins
    // and replaces the previous progress line in the log.
    while (true) {
      const qsizetype nl = pending->indexOf('\n');
      QByteArray chunk;
      bool complete = true;
      if (nl >= 0) { chunk = pending->left(nl); pending->remove(0, nl + 1); }
      else if (pending->contains('\r')) { chunk = *pending; pending->clear(); complete = false; }
      else break;
      const QString text = QString::fromUtf8(chunk.mid(chunk.lastIndexOf('\r') + 1)).trimmed();
      if (text.isEmpty()) { if (!complete) break; continue; }
      if (m_last_progress) {
        QTextCursor c(m_log->document()->lastBlock());
        c.select(QTextCursor::BlockUnderCursor);
        c.removeSelectedText();
      }
      if (m_build_monitor) on_build_line(text);
      m_log->appendPlainText(text);
      m_last_progress = !complete;
    }
  });
  connect(m_clone_proc, &QProcess::finished, this, [this, onDone](int code, QProcess::ExitStatus st) {
    const bool ok = st == QProcess::NormalExit && code == 0;
    m_clone_proc->deleteLater();
    m_clone_proc = nullptr;
    m_last_progress = false;
    onDone(ok);
    refresh_clone_buttons();
  });
  m_last_progress = false;
  m_clone_proc->start("/bin/bash", QStringList() << "-c" << shellCmd + " 2>&1");
  refresh_clone_buttons();
}

// The CARLA clone button: clones CARLA and its content, or, when the folder is already a clone, brings it
// up to date (a fast-forward pull, which stops instead of touching local changes).
void SetupWizardDialog::on_clone_carla() {
  const QString dest   = m_clone_path->text().trimmed();
  const QString branch = m_branch_combo->currentText();
  if (dest.isEmpty()) return;
  const QString content = dest + "/Unreal/CarlaUnreal/Content/Carla";
  const QString contentRef = branch == QLatin1String("1.0") ? QStringLiteral("-b ue58-dev-carla ") : QString();
  // Complete means CARLA's own check passes (Blueprints is there). A half-written clone is finished
  // in place (checkout and LFS pull) rather than cloned again over it.
  const QString cloneContent = QString(
      "[ -d '%1/Blueprints' ] || { if [ -d '%1/.git' ]; then git -C '%1' lfs install --skip-repo; "
      "git -C '%1' checkout -f HEAD && git -C '%1' lfs pull; "
      "else git lfs install --skip-repo; "
      "git clone --progress --depth 1 %2https://bitbucket.org/carla-simulator/carla-content.git '%1'; fi; }")
                                   .arg(content, contentRef);
  QString cmd;
  if (!QFileInfo(dest + "/.git").exists()) {
    append_log(QString("Cloning CARLA (%1) and its content into %2 ...").arg(branch, dest));
    cmd = QString("git clone --progress --depth 1 -b '%1' https://github.com/carla-simulator/carla.git '%2' && %3")
              .arg(branch, dest, cloneContent);
  } else if (m_carla_changes > 0) {
    QString shown = m_carla_changed_files.mid(0, 8).join("\n");
    if (m_carla_changed_files.size() > 8) shown += QString("\n... and %1 more").arg(m_carla_changed_files.size() - 8);
    const auto answer = QMessageBox::warning(this, "Discard local changes?",
        QString("%1 file(s) in this CARLA folder differ from the original:\n\n%2\n\n"
                "Discard them and match the original? This cannot be undone. Ignored files such as build output "
                "stay, and Studio's macOS patches are applied again at the next Build.").arg(m_carla_changes).arg(shown),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes) return;
    append_log(QString("Matching %1 to the original (%2) ...").arg(dest, branch));
    cmd = QString("git -C '%1' fetch --progress --depth 1 origin '%2' && git -C '%1' reset --hard FETCH_HEAD && "
                  "git -C '%1' clean -fd -e Build -e Unreal/CarlaUnreal/Content/Carla && %3")
              .arg(dest, branch, cloneContent);
  } else {
    append_log("Updating CARLA in " + dest + " ...");
    cmd = QString("git -C '%1' pull --ff-only && %2").arg(dest, cloneContent);
  }
  run_logged(cmd, [this](bool ok) {
    append_log(ok ? "CARLA is up to date." : "CARLA clone did not finish (see the lines above).");
  });
}

void SetupWizardDialog::on_clone_unreal() {
  const QString ue = m_ue_path->text().trimmed();
  if (ue.isEmpty()) { append_log("Clone Unreal: the UE5 path is empty."); return; }
  const QString ref = m_branch_combo->currentText() == QLatin1String("1.0") ? "ue58-dev-carla" : "ue5-dev-carla";
  append_log(QString("Cloning Unreal Engine (%1) into %2 ... (needs a GitHub account linked to Epic Games; "
                     "use Sign in to GitHub first. This is large and takes a while.)").arg(ref, ue));
  run_logged(QString("git clone --progress --depth 1 -b '%1' https://github.com/CarlaUnreal/UnrealEngine.git '%2'")
                 .arg(ref, ue),
             [this](bool ok) {
    append_log(ok ? "Unreal Engine cloned."
                  : "Unreal clone did not finish. A 'not found' or 'authentication' message above means the "
                    "GitHub account is not signed in or not linked to Epic Games.");
  });
}

// What is on disk decides what can be pressed. Build waits until both checkouts check out (right ref, the
// content present, an Unreal of the right version); Set as CARLA_ROOT waits for the packaged simulator a
// finished build leaves. CARLA shows a warning sign when its clone has local changes (Studio's macOS patches
// count). Unreal is never scanned for changes: it is huge.
void SetupWizardDialog::refresh_clone_buttons() {
  if (!m_clone_carla_btn) return;
  const QString dest = m_clone_path->text().trimmed();
  const QString branch = m_branch_combo->currentText();
  const bool busy = m_clone_proc != nullptr;

  QString carlaWhy;
  m_carla_changes = 0;
  const bool cloned = QFileInfo(dest + "/.git").exists();
  QString label = "Clone CARLA", tip = "Clone CARLA and its content into the folder above.";
  if (cloned) {
    const QString head = run_shell(QString("git -C '%1' describe --tags --exact-match 2>/dev/null || "
                                           "git -C '%1' rev-parse --abbrev-ref HEAD 2>/dev/null").arg(dest), 4000).trimmed();
    // Local changes other than Studio's own macOS patch (and the content and build folders) count.
    m_carla_changed_files.clear();
    const QSet<QString> mine = studioPatchPaths();
    const QString status = run_shell(QString("git -C '%1' status --porcelain 2>/dev/null").arg(dest), 4000);
    for (const QString &line : status.split('\n', Qt::SkipEmptyParts)) {
      const QString path = line.mid(3).trimmed();
      if (mine.contains(path) || path.startsWith("Build/") || path.startsWith("Unreal/CarlaUnreal/Content/Carla")) continue;
      m_carla_changed_files << path;
    }
    m_carla_changes = static_cast<int>(m_carla_changed_files.size());
    if (m_carla_changes > 0) {
      label = "⚠ Clone CARLA";
      tip = QString("%1 file(s) differ from the original. Pressing this asks, then discards them and matches the original.").arg(m_carla_changes);
    } else {
      tip = "Already cloned and unchanged. This updates it with a pull.";
    }
    if (!QFileInfo(dest + "/CMakeLists.txt").exists()) carlaWhy = "CARLA: CMakeLists.txt is missing";
    else if (!head.isEmpty() && head != branch) carlaWhy = QString("CARLA: on '%1', not '%2'").arg(head, branch);
    else {
      if (!QFileInfo(dest + "/Unreal/CarlaUnreal/Content/Carla/Blueprints").isDir())
        carlaWhy = "CARLA: the content is missing or incomplete (press Clone CARLA)";
    }
  } else {
    carlaWhy = "CARLA: not cloned yet";
  }
  m_clone_carla_btn->setText(label);
  m_clone_carla_btn->setToolTip(tip);
  m_clone_carla_btn->setEnabled(!busy && !dest.isEmpty());
  if (dest.isEmpty()) m_clone_carla_btn->setToolTip("Choose a folder first.");

  const QString uePath = m_ue_path->text().trimmed();
  const UnrealVersion v = read_unreal_version(uePath);
  QString ueWhy;
  if (!v.valid()) ueWhy = "Unreal: not found in the UE5 path";
  else if (!unreal_version_supported(v)) ueWhy = QString("Unreal: %1 is older than 5.5").arg(v.text());
  else if (branch == QLatin1String("1.0") && !(v.major > 5 || (v.major == 5 && v.minor >= 8)))
    ueWhy = QString("Unreal: %1 found, CARLA 1.0 needs 5.8 or newer").arg(v.text());
  m_clone_unreal_btn->setEnabled(!busy && !v.valid() && !uePath.isEmpty());
  m_clone_unreal_btn->setToolTip(v.valid() ? QString("Unreal Engine %1 is already there.").arg(v.text())
                                           : "Clone CARLA's Unreal Engine fork into the UE5 path.");

  const bool ready = carlaWhy.isEmpty() && ueWhy.isEmpty();
  m_build_btn->setEnabled(ready && !busy);
  m_build_btn->setToolTip(ready ? "Install what is missing, then compile CARLA (in a terminal window)."
                                : "Needs both checkouts first. " + QStringList{carlaWhy, ueWhy}.join("; "));
  if (m_checkout_status) {
    m_checkout_status->setText(QString("<small>CARLA: %1 &nbsp;&nbsp; Unreal: %2</small>")
        .arg(carlaWhy.isEmpty() ? "✓ checked" : "✗ " + carlaWhy.mid(7),
             ueWhy.isEmpty() ? QString("✓ %1").arg(v.text()) : "✗ " + ueWhy.mid(8)));
  }

  const QString packaged = dest.isEmpty() ? QString() : findPackagedRoot(dest);
  m_set_as_root_btn->setEnabled(!packaged.isEmpty());
  m_set_as_root_btn->setToolTip(packaged.isEmpty()
      ? "Available once a build has finished and produced the packaged simulator."
      : "Use " + packaged);
}

// Reads "[done/total] what" lines. The Unreal build tool's counter (the long step) wins over ninja's own while it is
// printing, and the time left is a straight-line estimate from the current step's pace.
void SetupWizardDialog::on_build_line(const QString &line) {
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  if (line.contains("Building target ")) m_stage_name = line.section("Building target ", 1).section(' ', 0, 0);
  else if (line.contains("Setting up the engine")) m_stage_name = "Setting up Unreal Engine";
  else if (line.contains("native build:")) m_stage_name = "Configuring CARLA";
  else if (line.contains("Creating a private Python environment")) m_stage_name = "Preparing Python";
  const BuildProgress p = parseBuildProgress(line);
  if (!p.valid()) {
    if (!m_stage_name.isEmpty() && m_progress->value() == 0) m_progress_detail->setText("Step: " + m_stage_name);
    return;
  }
  if (p.unreal) m_last_unreal_ms = now;
  else if (now - m_last_unreal_ms < 30000) return;     // Unreal's own counter is showing; ninja's outer one is not
  if (p.total != m_stage_total || p.done < m_stage_done) { m_stage_total = p.total; m_stage_started_ms = now; }
  m_stage_done = p.done;
  m_progress->setValue(static_cast<int>(1000LL * p.done / p.total));
  m_progress->setFormat(QString("%1 / %2   (%3%)").arg(p.done).arg(p.total).arg(100.0 * p.done / p.total, 0, 'f', 1));
  const qint64 stageSecs = (now - m_stage_started_ms) / 1000;
  QString eta = QStringLiteral("estimating ...");
  if (p.done >= std::max(10, p.total / 50) && stageSecs > 10)
    eta = QString("about %1 left").arg(formatDuration(stageSecs * (p.total - p.done) / p.done));
  m_progress_detail->setText(QString("%1%2  -  elapsed %3, %4")
      .arg(m_stage_name.isEmpty() ? QString() : m_stage_name + ":  ", p.what,
           formatDuration((now - m_build_started_ms) / 1000), eta));
}

// The bars show what the build itself uses: the build process and everything it started, not the whole machine.
void SetupWizardDialog::refresh_resources() {
  if (!isVisible()) return;
  QList<qint64> roots;
  if (m_clone_proc && m_clone_proc->state() != QProcess::NotRunning) roots << m_clone_proc->processId();
  const carla_studio_stats::Usage u = m_sampler.sample(roots);
  auto set = [](QProgressBar *bar, double pct, const QString &text) {
    bar->setValue(pct < 0 ? 0 : static_cast<int>(pct));
    bar->setFormat(text);
  };
  if (roots.isEmpty()) {
    set(m_cpu_bar, 0, "CPU: no build running");
    set(m_mem_bar, 0, "Memory: no build running");
    set(m_gpu_bar, 0, "GPU: no build running");
    return;
  }
  set(m_cpu_bar, u.cpuPct, !u.valid ? QString("CPU ...") : QString("Build CPU %1%  (%2 cores)").arg(u.cpuPct, 0, 'f', 0).arg(u.cores, 0, 'f', 1));
  set(m_mem_bar, u.memPct, QString("Build memory %1 GB").arg(u.memGb, 0, 'f', 1));
  set(m_gpu_bar, u.gpuPct, u.gpuPct < 0 ? QString("GPU n/a") : QString("Build GPU %1%").arg(u.gpuPct, 0, 'f', 0));
  m_gpu_bar->setToolTip(u.gpuName);
}

// Build runs in the log here when every prerequisite is already in place. If the quick check finds
// something missing it opens a terminal instead, because installing needs questions and a password.
void SetupWizardDialog::on_build() {
  const QString dest = m_clone_path->text().trimmed();
  if (dest.isEmpty()) { append_log("Build: target path is empty."); return; }
  QStringList args;
  args << "build" << "--directory" << dest << "--branch" << m_branch_combo->currentText();
  const QString ue = m_ue_path->text().trimmed();
  if (!ue.isEmpty()) args << "--engine" << ue;
  args << "--jobs" << QString::number(m_jobs_slider->value());

  auto q = [](QString a) { return QString("'") + a.replace("'", "'\\''") + "'"; };
  QStringList quoted;
  for (const QString &a : args) quoted << q(a);
  const QString exe = q(QCoreApplication::applicationFilePath());

  append_log("Checking prerequisites ...");
  QProcess check;
  check.start("/bin/bash", QStringList() << "-c" << QString("%1 build --prereqs-only --check --directory %2 </dev/null")
                                                       .arg(exe, q(dest)));
  check.waitForFinished(60000);
  if (check.exitCode() == 0) {
    append_log("All prerequisites are in place. Building in this log; the first time takes hours.");
    m_build_monitor = true;
    m_build_started_ms = QDateTime::currentMSecsSinceEpoch();
    m_stage_started_ms = m_build_started_ms; m_stage_total = 0; m_stage_done = 0; m_last_unreal_ms = 0; m_stage_name.clear();
    m_progress->setValue(0);
    m_progress->setFormat("Starting ...");
    run_logged(QString("%1 %2 </dev/null").arg(exe, quoted.join(' ')), [this, dest](bool ok) {
      const qint64 secs = (QDateTime::currentMSecsSinceEpoch() - m_build_started_ms) / 1000;
      m_build_monitor = false;
      m_progress->setFormat(ok ? QString("Finished in %1").arg(formatDuration(secs)) : QString("Stopped after %1").arg(formatDuration(secs)));
      if (ok) m_progress->setValue(1000);
      m_progress_detail->setText(ok ? "The build finished. Set as CARLA_ROOT is available." : "The build did not finish; the log above has the reason.");
      if (!ok) { append_log("Build did not finish (see the lines above)."); return; }
      const QString packaged = findPackagedRoot(dest);   // on macOS this is the .app bundle
      if (packaged.isEmpty()) append_log("Build finished, but no packaged simulator was found under Build/Package.");
      else append_log("Build finished. Packaged simulator: " + packaged + "\nPress \"Set as CARLA_ROOT\" to use it, or set CARLA_ROOT to that path.");
#ifndef CARLA_STUDIO_WITH_LIBCARLA
      // This Studio has no libCARLA, so it cannot drive the simulator it just built. The client
      // library came out of the same build, so relinking Studio against it is quick.
      const QString repo = QDir::cleanPath(QStringLiteral(CARLA_STUDIO_REPO_ROOT));
      if (!packaged.isEmpty() && QFileInfo::exists(repo + "/Makefile")) {
        append_log("This Studio was built without libCARLA. Rebuilding it against the new build so it can drive the simulator ...");
        m_progress->setFormat("Rebuilding Studio with libCARLA");
        run_logged(QString("make -C '%1' CARLA_DIR='%2' </dev/null").arg(repo, dest), [this](bool built) {
          m_progress->setFormat(built ? "Studio rebuilt" : "Studio rebuild failed");
          append_log(built ? "Studio now includes libCARLA. Quit and start Studio again, then pick CARLA_ROOT."
                           : "The Studio rebuild failed (see above). Run: make CARLA_DIR=<your CARLA clone>");
        });
      }
#endif
    });
  } else {
    append_log("Something is missing. Opening a terminal: it installs what is needed and asks before each step.");
    m_progress->setFormat("Running in the terminal window");
    m_progress_detail->setText("Installing what is missing. Press Build again afterwards to watch the build here.");
    run_studio_in_terminal(args, dest);
  }
}

// Runs "carla-studio <args>" in a terminal so its questions and password prompts work. When
// it succeeds and dest is given, the finished build is picked up as CARLA_ROOT.
void SetupWizardDialog::run_studio_in_terminal(const QStringList &args, const QString &dest) {
  auto q = [](QString a) { return QString("'") + a.replace("'", "'\\''") + "'"; };
  QStringList quoted;
  for (const QString &a : args) quoted << q(a);
  run_in_terminal(QString("%1 %2").arg(q(QCoreApplication::applicationFilePath()), quoted.join(' ')),
                  [this, dest](bool ok) {
    if (dest.isEmpty()) return;
    if (!ok) { append_log("The build did not finish. See the terminal window."); return; }
    QString root = findPackagedRoot(dest);
    if (root.isEmpty()) { append_log("The build finished but no packaged simulator was found under Build/Package."); refresh_clone_buttons(); return; }
    if (m_set_carla_root) m_set_carla_root(root);
    qputenv("CARLA_ROOT", root.toLocal8Bit());
    append_log("Build finished. CARLA_ROOT set to: " + root);
    refresh_clone_buttons();
  });
}

// Runs a shell command in a terminal window (questions and password prompts work there) and calls
// onDone(success) when it ends.
void SetupWizardDialog::run_in_terminal(const QString &shellCmd, std::function<void(bool)> onDone) {
  auto q = [](QString a) { return QString("'") + a.replace("'", "'\\''") + "'"; };
  static int seq = 0;
  const QString marker = QDir::tempPath() + QString("/carla-studio-%1-%2.rc").arg(QCoreApplication::applicationPid()).arg(++seq);
  QFile::remove(marker);
  const QString cmd = QString("%1; echo $? > %2").arg(shellCmd, q(marker));
#ifdef Q_OS_MACOS
  QString script = cmd;
  script.replace("\\", "\\\\").replace("\"", "\\\"");
  QProcess::startDetached("/usr/bin/osascript", QStringList()
      << "-e" << QString("tell application \"Terminal\" to do script \"%1\"").arg(script)
      << "-e" << "tell application \"Terminal\" to activate");
#else
  QProcess::startDetached("/bin/bash", QStringList() << "-lc"
      << QString("x-terminal-emulator -e bash -c %1 || gnome-terminal -- bash -c %1").arg(q(cmd + "; read")));
#endif
  auto *t = new QTimer(this);
  connect(t, &QTimer::timeout, this, [t, marker, onDone]() {
    QFile f(marker);
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return;
    const bool ok = f.readAll().trimmed() == "0";
    f.close(); QFile::remove(marker);
    t->deleteLater();
    onDone(ok);
  });
  t->start(3000);
}

// One-click web sign-in. GitHub: the GitHub CLI's browser flow (installed with brew/apt if
// missing), then its token is kept in Studio's config. Hugging Face has no device flow for
// third-party apps, so the token page opens ready to create a token and a paste box saves it.
void SetupWizardDialog::on_sign_in_github() {
  append_log("Signing in to GitHub in a terminal window: it opens your browser.");
  const QString install =
#ifdef Q_OS_MACOS
      "command -v gh >/dev/null || brew install gh";
#else
      "command -v gh >/dev/null || sudo apt-get install -y gh";
#endif
  run_in_terminal(install + " && gh auth login --web --git-protocol https && gh auth setup-git", [this](bool ok) {
    if (!ok) { append_log("GitHub sign-in did not finish."); return; }
    const QString tok = run_shell("PATH=/opt/homebrew/bin:/usr/local/bin:$PATH gh auth token", 8000).trimmed();
    if (tok.isEmpty()) { append_log("GitHub sign-in finished but no token was returned."); return; }
    carla_studio::integrations::auth::save_github_token(tok);
    append_log("Signed in to GitHub. Token saved to Studio's config.");
  });
}

void SetupWizardDialog::on_sign_in_huggingface() {
  QDesktopServices::openUrl(QUrl("https://huggingface.co/settings/tokens/new?tokenType=read"));
  bool ok = false;
  const QString tok = QInputDialog::getText(this, "Hugging Face sign-in",
      "Your browser opened the token page. Create the token, copy it, and paste it here:",
      QLineEdit::Password, QString(), &ok).trimmed();
  if (!ok || tok.isEmpty()) return;
  carla_studio::integrations::hf::save_token(tok);
  append_log("Hugging Face token saved to Studio's config.");
}

void SetupWizardDialog::on_set_as_root() {
  const QString dest = m_clone_path->text().trimmed();
  const QString root = dest.isEmpty() ? QString() : findPackagedRoot(dest);
  if (root.isEmpty()) { append_log("No packaged simulator found yet. Build first."); return; }
  if (m_set_carla_root) m_set_carla_root(root);
  append_log(QString("CARLA_ROOT set to: %1").arg(root));
  qputenv("CARLA_ROOT", root.toLocal8Bit());
}

}
