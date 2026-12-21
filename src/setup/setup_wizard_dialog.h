// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>
#include <functional>

#include "utils/system_stats.h"

class QComboBox;
class QSlider;
class QTimer;
class QLabel;
class QLineEdit;
class QListWidget;
class QNetworkAccessManager;
class QPlainTextEdit;
class QProgressBar;
class QProcess;
class QPushButton;
class QTabWidget;

namespace carla_studio::setup_wizard {

class SetupWizardDialog : public QDialog {
  Q_OBJECT
 public:
  using SetCarlaRoot = std::function<void(const QString &)>;

  explicit SetupWizardDialog(SetCarlaRoot set_carla_root,
                             int initial_tab = 1,
                             QWidget *parent = nullptr);

 private slots:
  void on_build_line(const QString &line);   // a slot so tests can feed it build output

 private:
  QWidget *build_binary_tab();
  QWidget *build_source_tab();
  QWidget *build_maps_tab();

  void refresh_prereqs();
  void fetch_releases();
  void browse_clone_path();
  void browse_ue_path();
  void run_logged(const QString &shellCmd, std::function<void(bool)> onDone);
  void on_clone_carla();
  void refresh_clone_buttons();
  void on_clone_unreal();
  QComboBox *m_speed_combo = nullptr;
  QSlider   *m_jobs_slider = nullptr;
  QLabel    *m_jobs_label = nullptr;
  void on_sign_in_github();
  void on_sign_in_huggingface();
  void run_in_terminal(const QString &shellCmd, std::function<void(bool)> onDone);
  // Build monitor: progress read off the build output, and the machine's load, so no other tool is needed.
  void refresh_resources();
  QProgressBar *m_progress = nullptr;
  QLabel       *m_progress_detail = nullptr;
  QProgressBar *m_cpu_bar = nullptr;
  QProgressBar *m_mem_bar = nullptr;
  QProgressBar *m_gpu_bar = nullptr;
  QTimer       *m_stats_timer = nullptr;
  carla_studio_stats::ProcessSampler m_sampler;
  bool    m_build_monitor = false;
  qint64  m_build_started_ms = 0;
  qint64  m_stage_started_ms = 0;
  qint64  m_last_unreal_ms = 0;
  int     m_stage_total = 0;
  int     m_stage_done = 0;
  QString m_stage_name;
  void on_build();
  void run_studio_in_terminal(const QStringList &args, const QString &dest = QString());
  void on_set_as_root();
  void append_log(const QString &line);

  SetCarlaRoot m_set_carla_root;

  QTabWidget    *m_tabs            = nullptr;

  QLineEdit     *m_clone_path       = nullptr;
  QComboBox     *m_branch_combo     = nullptr;
  QLabel        *m_git_dot          = nullptr;
  QLabel        *m_git_detail       = nullptr;
  QLabel        *m_lfs_dot          = nullptr;
  QLabel        *m_lfs_detail       = nullptr;
  QLabel        *m_ninja_dot        = nullptr;
  QLabel        *m_ninja_detail     = nullptr;
  QLabel        *m_cmake_dot        = nullptr;
  QLabel        *m_cmake_detail     = nullptr;
  QLineEdit     *m_ue_path          = nullptr;
  QLabel        *m_ue_ready_label    = nullptr;
  QPushButton   *m_install_prereq_btn = nullptr;
  QPushButton   *m_clone_carla_btn   = nullptr;
  QTimer        *m_clone_timer       = nullptr;
  QProcess      *m_clone_proc        = nullptr;
  QLabel        *m_checkout_status   = nullptr;
  bool           m_last_progress     = false;
  int            m_carla_changes     = 0;
  QStringList    m_carla_changed_files;
  QPushButton   *m_clone_unreal_btn  = nullptr;
  QPushButton   *m_build_btn        = nullptr;
  QPushButton   *m_set_as_root_btn    = nullptr;
  QPlainTextEdit *m_log            = nullptr;

  QListWidget          *m_maps_list        = nullptr;
  QPushButton          *m_maps_refresh_btn  = nullptr;
  QPushButton          *m_maps_install_btn  = nullptr;
  QLineEdit            *m_maps_target_root  = nullptr;
  QPlainTextEdit       *m_maps_log        = nullptr;
  QNetworkAccessManager *m_nam            = nullptr;
};

}
